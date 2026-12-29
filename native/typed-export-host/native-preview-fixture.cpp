#define NOMINMAX
#include <sstream>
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
#include "native-preview-service.hpp"
#include "bound-batch.hpp"
#include "synthetic-fixtures.hpp"
#include <cassert>
#include <iomanip>
using namespace dotty_prepare;
using namespace dotty_batch;
namespace fs=std::filesystem;
template<class F> F symbol(HMODULE m,char const* name){auto p=GetProcAddress(m,name);if(!p)throw std::runtime_error("atomic symbol");return reinterpret_cast<F>(p);}
std::string filename(Kind kind,uint32_t serial){std::ostringstream s;s<<"Dotty-2026-12-29-"<<std::hex<<std::setw(8)<<std::setfill('0')<<serial<<"."<<extension(kind);return s.str();}
Bytes read_exact(fs::path const& p){auto s=read(p,MaxOutput);return Bytes(s.begin(),s.end());}
int wmain(int argc,wchar_t**argv){
 HWND hwnd=nullptr;ComPtr<ICoreWebView2Environment> env;ComPtr<ICoreWebView2Controller> ctl;ComPtr<ICoreWebView2> web;
 try{
  check(argc==2,"fixture arg");auto root=std::filesystem::canonical(argv[1]);check(root.filename().wstring().starts_with(L"agent-native-preview-export-20261229")&&root.parent_path().filename()==L"dist","fixture directory");check(blood_thread_enter()==0,"Blood thread");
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
  Context context{100,200,1,300},live=context;Current current=[&](Context const& c){return c==live&&!IsWindowVisible(hwnd)&&GetForegroundWindow()!=hwnd;};
  auto images=imgs();std::vector<Selection> selected;size_t checks=0;
  auto test=[&](bool ok,const char* why){check(ok,why);checks++;};
  for(size_t i=0;i<images.size();i++){
   auto const& x=images[i];SelectedImage src{i+1,Kind::png,x.source};
   test(!snapshot(context,current,src,false,true,false),"selection denied");test(!snapshot(context,current,src,true,true,true),"sending denied");
   auto frozen=snapshot(context,current,src,true,true,false);test(bool(frozen),"selection snapshot");
   test(!attachment_display(*frozen,current,false),"preview permission");auto display=attachment_display(*frozen,current,true);test(bool(display)&&display->size.w<=1280&&display->size.h<=1280,"native display");
   auto url=display_url(*display,*frozen,current);test(bool(url)&&url->starts_with("data:image/png;base64,"),"canonical display URL");
   auto changed=*frozen;changed.id++;test(!display_url(*display,changed,current),"superseded id");
   live.reply_sequence++;test(!display_url(*display,*frozen,current),"stale revision");live=context;auto changed_bytes=*frozen;changed_bytes.bytes.back()^=1;test(!display_url(*display,changed_bytes,current),"source bytes changed");auto changed_preview=*display;changed_preview.display_digest.a^=1;test(!display_url(changed_preview,*frozen,current),"preview digest changed");
   test(!attachment_copy(*frozen,current,false),"copy permission");auto copy=attachment_copy(*frozen,current,true);test(bool(copy),"old attachment copy");
   selected.push_back(std::move(*frozen));
  }
  auto atomic=LoadLibraryExW((root/L"adapter.dll").c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);check(atomic,"atomic adapter");
  AtomicApi a{symbol<decltype(AtomicApi::open)>(atomic,"dotty_os_open_base"),symbol<decltype(AtomicApi::close)>(atomic,"dotty_os_close_base"),symbol<decltype(AtomicApi::identity)>(atomic,"dotty_os_base_identity"),symbol<decltype(AtomicApi::default_probe)>(atomic,"dotty_os_default_probe"),symbol<decltype(AtomicApi::default_create)>(atomic,"dotty_os_default_create"),symbol<decltype(AtomicApi::output_probe)>(atomic,"dotty_os_output_probe"),symbol<decltype(AtomicApi::output_create)>(atomic,"dotty_os_output_create"),symbol<decltype(AtomicApi::publish)>(atomic,"dotty_os_publish_bound")};
  HostApi host{{&dotty_service_init,&dotty_service_prepare,&dotty_service_approve,&dotty_service_revise,&dotty_service_tick,&dotty_service_reset_root},&dotty_service_close,&blood_last_trap_code};
  auto fixture=root/L"fixture-owned";test(fs::create_directory(fixture)&&fs::canonical(fixture).parent_path()==root,"fresh publication root");
  uint64_t clock=100;uint32_t serial=1;size_t exports=0;
  auto publish=[&](Batch const& b){auto dir=fixture/(L"batch-"+std::to_wstring(serial++));test(fs::create_directory(dir),"new batch dir");Publisher p(a,host,context,clock++,0,dir.wstring());
   auto token=p.prepare(b,clock++,1,2);test(bool(token)&&!fs::exists(dir/L"outputs"),"prepare no writes");auto review=p.review(context,*token);test(bool(review)&&review->items.size()==b.outputs.size(),"exact review");
   for(size_t i=0;i<b.outputs.size();i++)test(review->items[i].filename==b.outputs[i].filename&&review->items[i].length==b.outputs[i].bytes.size()&&same(review->items[i].digest,sha(b.outputs[i].bytes)),"review exact bytes");
   auto cancelled=p.approve(context,*token,false,b.sources,b.trusted_manifest,clock++);test(cancelled.approval_status==3&&!fs::exists(dir/L"outputs"),"cancel no writes");
   token=p.prepare(b,clock++,1,2);test(bool(token)&&bool(p.review(context,*token)),"second review");auto receipt=p.approve(context,*token,true,b.sources,b.trusted_manifest,clock++);test(receipt.approval_status==1&&!receipt.setup_failed&&receipt.items.size()==b.outputs.size(),"approved bound publication");
   for(size_t i=0;i<b.outputs.size();i++){auto const& o=b.outputs[i];test(receipt.items[i].status==ItemStatus::saved&&read_exact(dir/L"outputs"/std::wstring(o.filename.begin(),o.filename.end()))==o.bytes,"exact approved native output");exports++;}
   test(p.approve(context,*token,true,b.sources,b.trusted_manifest,clock++).approval_status==2,"replay denied");p.close(context,clock++);
  };
  for(auto mode:{Crop::full,Crop::square,Crop::wide})for(auto edge:{256u,640u,1280u})for(auto fmt:{Kind::png,Kind::jpg}){
   std::vector<std::string> names;for(size_t i=0;i<selected.size();i++)names.push_back(filename(fmt,serial++));
   test(!image_batch(context,current,selected,{mode,edge,fmt},names,false,true),"conversion permission");auto batch=image_batch(context,current,selected,{mode,edge,fmt},names,true,true);test(bool(batch),"native recipe prepare");publish(*batch);
  }
  auto documents=docs();auto text=std::find_if(documents.begin(),documents.end(),[](auto const& v){return v.kind==Kind::txt;});test(text!=documents.end(),"document fixture");auto frame=text->calls.front().input;
  test(!pdf_batch(context,current,frame,filename(Kind::pdf,serial++),false,env.Get(),web.Get(),wait),"PDF prepare denied");
  auto pdf=pdf_batch(context,current,frame,filename(Kind::pdf,serial++),true,env.Get(),web.Get(),wait);test(bool(pdf),"native PDF bytes");publish(*pdf);
  BOOL visible=TRUE;test(SUCCEEDED(ctl->get_IsVisible(&visible))&&!visible&&!IsWindowVisible(hwnd)&&GetForegroundWindow()!=hwnd,"hidden/no focus");
  std::cout<<"Native preview/export checks "<<checks<<"; exact approved outputs "<<exports<<"; zero Electron/Node/Python runtime; no visible window.\n";
  ctl->Close();web.Reset();ctl.Reset();env.Reset();DestroyWindow(hwnd);std::cout<<"PASS bounded hidden PDF streams, no physical print\n";return 0;
 }catch(std::exception const&e){std::cerr<<e.what()<<"\n";if(ctl)ctl->Close();web.Reset();ctl.Reset();env.Reset();if(hwnd)DestroyWindow(hwnd);return 1;}
}
