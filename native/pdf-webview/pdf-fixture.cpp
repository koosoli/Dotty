// Hidden source-only PDF stream adapter experiment. No physical printing.
#include <windows.h>
#include <wrl.h>
#include <WebView2.h>
#include <WebView2EnvironmentOptions.h>
#include <winrt/base.h>
#include <winrt/Windows.Data.Json.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
#include <functional>
#include <stdexcept>
using namespace Microsoft::WRL;
using namespace winrt;
using namespace winrt::Windows::Data::Json;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static bool wait(std::function<bool()> done,DWORD ms=20000){
 auto end=GetTickCount64()+ms;while(!done()&&GetTickCount64()<end){MSG m;while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}Sleep(10);}return done();
}
static std::string read(std::filesystem::path p,size_t cap){
 std::ifstream in(p,std::ios::binary);check(bool(in),"input");std::string s((std::istreambuf_iterator<char>(in)),{});check(s.size()<=cap,"input cap");return s;
}
static std::wstring source(ICoreWebView2* w){
 LPWSTR p=nullptr;check(SUCCEEDED(w->get_Source(&p))&&p,"source");std::wstring s(p);CoTaskMemFree(p);return s;
}
#include "pdf-stream.hpp"
int wmain(int argc,wchar_t**argv){
 HWND hwnd=nullptr;ComPtr<ICoreWebView2Environment> env;ComPtr<ICoreWebView2Controller> ctl;ComPtr<ICoreWebView2> web;
 try{
  check(argc==2,"fixture arg");auto root=std::filesystem::canonical(argv[1]);check(root.filename().wstring().starts_with(L"dotty-pdf-fixture-"),"fixture directory");
  auto profile=root/L"webview-profile";check(!std::filesystem::exists(profile),"fresh profile");
  init_apartment(apartment_type::single_threaded);
  hwnd=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,L"STATIC",L"Synthetic print fixture",WS_POPUP,0,0,800,600,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
  check(hwnd&&!IsWindowVisible(hwnd)&&GetForegroundWindow()!=hwnd,"hidden window");
  auto opts=Make<CoreWebView2EnvironmentOptions>();check(bool(opts),"opts");opts->put_AdditionalBrowserArguments(L"--disable-background-networking --disable-component-update --disable-sync --no-first-run --no-default-browser-check --host-resolver-rules=\"MAP * ~NOTFOUND\" --proxy-server=http://127.0.0.1:9 --proxy-bypass-list=<-loopback>");
  bool done=false;HRESULT hr=E_PENDING;
  auto envcb=Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>([&](HRESULT h,ICoreWebView2Environment* e)->HRESULT{hr=h;if(e)env=e;done=true;return S_OK;});
  check(SUCCEEDED(CreateCoreWebView2EnvironmentWithOptions(nullptr,profile.c_str(),opts.Get(),envcb.Get()))&&wait([&]{return done;})&&SUCCEEDED(hr)&&env,"environment");done=false;
  auto ctlcb=Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>([&](HRESULT h,ICoreWebView2Controller* c)->HRESULT{hr=h;if(c)ctl=c;done=true;return S_OK;});
  check(SUCCEEDED(env->CreateCoreWebView2Controller(hwnd,ctlcb.Get()))&&wait([&]{return done;})&&SUCCEEDED(hr)&&ctl,"controller");
  RECT bounds{0,0,800,600};check(SUCCEEDED(ctl->put_IsVisible(FALSE))&&SUCCEEDED(ctl->put_Bounds(bounds))&&SUCCEEDED(ctl->get_CoreWebView2(&web))&&web,"hidden controller");
  ComPtr<ICoreWebView2Settings> settings;check(SUCCEEDED(web->get_Settings(&settings))&&settings,"settings");settings->put_AreHostObjectsAllowed(FALSE);settings->put_IsWebMessageEnabled(FALSE);settings->put_AreDevToolsEnabled(FALSE);
  EventRegistrationToken nav{},complete{},res{},pop{},perm{};bool first=true,loaded=false;
  auto navcb=Callback<ICoreWebView2NavigationStartingEventHandler>([&](ICoreWebView2*,ICoreWebView2NavigationStartingEventArgs* a)->HRESULT{LPWSTR u=nullptr;if(SUCCEEDED(a->get_Uri(&u))&&u){std::wstring uri(u);CoTaskMemFree(u);if(first&&(uri==L"about:blank"||uri.starts_with(L"data:text/html"))){first=false;return S_OK;}}a->put_Cancel(TRUE);return S_OK;});
  auto loadedcb=Callback<ICoreWebView2NavigationCompletedEventHandler>([&](ICoreWebView2*,ICoreWebView2NavigationCompletedEventArgs* a)->HRESULT{BOOL ok=FALSE;a->get_IsSuccess(&ok);loaded=ok;return S_OK;});
  auto rescb=Callback<ICoreWebView2WebResourceRequestedEventHandler>([&](ICoreWebView2*,ICoreWebView2WebResourceRequestedEventArgs* a)->HRESULT{ComPtr<ICoreWebView2WebResourceResponse> p;if(SUCCEEDED(env->CreateWebResourceResponse(nullptr,403,L"Blocked",L"Content-Type: text/plain",p.GetAddressOf())))a->put_Response(p.Get());return S_OK;});
  auto popcb=Callback<ICoreWebView2NewWindowRequestedEventHandler>([](ICoreWebView2*,ICoreWebView2NewWindowRequestedEventArgs*a)->HRESULT{a->put_Handled(TRUE);return S_OK;});
  auto permcb=Callback<ICoreWebView2PermissionRequestedEventHandler>([](ICoreWebView2*,ICoreWebView2PermissionRequestedEventArgs*a)->HRESULT{a->put_State(COREWEBVIEW2_PERMISSION_STATE_DENY);return S_OK;});
  check(SUCCEEDED(web->add_NavigationStarting(navcb.Get(),&nav))&&SUCCEEDED(web->add_NavigationCompleted(loadedcb.Get(),&complete))&&SUCCEEDED(web->AddWebResourceRequestedFilter(L"*",COREWEBVIEW2_WEB_RESOURCE_CONTEXT_ALL))&&SUCCEEDED(web->add_WebResourceRequested(rescb.Get(),&res))&&SUCCEEDED(web->add_NewWindowRequested(popcb.Get(),&pop))&&SUCCEEDED(web->add_PermissionRequested(permcb.Get(),&perm)),"event restrictions");
  auto html=to_hstring(read(root/L"print.html",4096));check(SUCCEEDED(web->NavigateToString(html.c_str()))&&wait([&]{return loaded;})&&source(web.Get())==L"about:blank","exact print HTML");
  for(int n=0;n<3;n++){
   auto name=std::to_wstring(n);auto text=to_hstring(read(root/(L"text-"+name+L".txt"),48000));
   auto owner=[&]{return !IsWindowVisible(hwnd)&&GetForegroundWindow()!=hwnd;};
   auto bytes=dotty_pdf::render(env.Get(),web.Get(),std::wstring(text),owner,wait);check(bool(bytes),"bounded PDF stream");BOOL visible=TRUE;check(SUCCEEDED(ctl->get_IsVisible(&visible))&&!visible&&!IsWindowVisible(hwnd)&&GetForegroundWindow()!=hwnd,"fixture became visible/focused");
   auto target=root/(L"native-"+name+L".pdf");check(!std::filesystem::exists(target),"fixture overwrite");std::ofstream out(target,std::ios::binary);out.write(reinterpret_cast<char*>(bytes->data()),bytes->size());check(out.good(),"fixture output");std::cout<<"PDF "<<n<<" "<<bytes->size()<<" bytes\n";
  }
  ctl->Close();web.Reset();ctl.Reset();env.Reset();DestroyWindow(hwnd);std::cout<<"PASS bounded hidden PDF streams, no physical print\n";return 0;
 }catch(std::exception const&e){std::cerr<<e.what()<<"\n";if(ctl)ctl->Close();web.Reset();ctl.Reset();env.Reset();if(hwnd)DestroyWindow(hwnd);return 1;}
}
