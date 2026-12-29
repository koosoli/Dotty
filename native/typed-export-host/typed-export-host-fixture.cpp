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
#include "typed-export-host.hpp"
#include "bound-batch.hpp"
#include "synthetic-fixtures.hpp"
#include <cassert>
#include <iomanip>
using namespace dotty_prepare;
using namespace dotty_export_host;
using namespace dotty_batch;
namespace fs=std::filesystem;
template<class F> F symbol(HMODULE m,char const* name){auto p=GetProcAddress(m,name);if(!p)throw std::runtime_error("atomic symbol");return reinterpret_cast<F>(p);}
std::string filename(Kind kind,uint32_t serial){std::ostringstream s;s<<"Dotty-2026-12-29-"<<std::hex<<std::setw(8)<<std::setfill('0')<<serial<<"."<<extension(kind);return s.str();}
Bytes read_exact(fs::path const& p){auto s=read(p,MaxOutput);return Bytes(s.begin(),s.end());}
int wmain(int argc,wchar_t**argv){
 HWND hwnd=nullptr;ComPtr<ICoreWebView2Environment> env;ComPtr<ICoreWebView2Controller> ctl;ComPtr<ICoreWebView2> web;
 try{
  check(argc==2,"fixture arg");auto root=std::filesystem::canonical(argv[1]);check(root.filename().wstring().starts_with(L"agent-typed-export-host-20261229")&&root.parent_path().filename()==L"dist","fixture directory");check(blood_thread_enter()==0,"Blood thread");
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
  View live{101,202,303,1,1,500,1,Panel::reply,true,true,false,false};size_t checks=0,exports=0;uint64_t clock=100,serial=0;uint32_t names=1;
  auto test=[&](bool ok,const char* why){check(ok,why);checks++;};
  auto atomic=LoadLibraryExW((root/L"adapter.dll").c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);check(atomic,"atomic adapter");
  AtomicApi a{symbol<decltype(AtomicApi::open)>(atomic,"dotty_os_open_base"),symbol<decltype(AtomicApi::close)>(atomic,"dotty_os_close_base"),symbol<decltype(AtomicApi::identity)>(atomic,"dotty_os_base_identity"),symbol<decltype(AtomicApi::default_probe)>(atomic,"dotty_os_default_probe"),symbol<decltype(AtomicApi::default_create)>(atomic,"dotty_os_default_create"),symbol<decltype(AtomicApi::output_probe)>(atomic,"dotty_os_output_probe"),symbol<decltype(AtomicApi::output_create)>(atomic,"dotty_os_output_create"),symbol<decltype(AtomicApi::publish)>(atomic,"dotty_os_publish_bound")};
  HostApi api{{&dotty_service_init,&dotty_service_prepare,&dotty_service_approve,&dotty_service_revise,&dotty_service_tick,&dotty_service_reset_root},&dotty_service_close,&blood_last_trap_code};
  auto target=root/L"fixture-owned";test(fs::create_directory(target)&&fs::canonical(target).parent_path()==root,"fresh publication root");
  auto docs_=docs();auto get=[&](Kind kind)->DocFixture const&{auto it=std::find_if(docs_.begin(),docs_.end(),[&](auto const& x){return x.kind==kind;});check(it!=docs_.end(),"fixture kind");return *it;};
  auto const& txt=get(Kind::txt);auto const& csv=get(Kind::csv);auto const& xlsx=get(Kind::xlsx);auto const& pptx=get(Kind::pptx);
  for(auto const& f:docs_)if(f.kind==Kind::xlsx||f.kind==Kind::pptx)test(dotty_office::build(f.kind,f.calls[0].input)==f.expected,"native Office exact old bytes");
  Card card{live,1,CardKind::table,Bytes{'T',0,'a',0,'b',0,'l',0,'e',0},txt.calls[0].input,csv.calls[0].input,xlsx.calls[0].input,{}};
  Card deck{live,2,CardKind::slides,Bytes{'S',0,'l',0,'i',0,'d',0,'e',0,'s',0},{},{},{},pptx.calls[0].input};
  auto images=imgs();ImageGroup group{live,3,{},Recipe{Crop::wide,256,Kind::png},true};
  ReadView rv=[&]()->std::optional<View>{return live;};ReadCard rc=[&](uint64_t id)->std::optional<Card>{if(id==1){card.view=live;return card;}if(id==2){deck.view=live;return deck;}return {};};ReadImages ri=[&](uint64_t id)->std::optional<ImageGroup>{if(id!=3)return {};group.view=live;return group;};
  Host host(a,api,live,clock++,0,target.wstring(),rv,rc,ri,{env.Get(),web.Get(),wait});
  auto gesture=[&](Op op,Kind kind,uint64_t id){return Gesture{live,++serial,op,kind,id,true};};
  auto request=[&](Kind kind,uint64_t id,size_t count=1){Request r{id,kind,{}};while(count--)r.filenames.push_back(filename(kind,names++));return r;};
  auto prep=[&](Request const& r){return host.prepare(gesture(Op::prepare,r.format,r.card_id),r,clock++,11,22);};
  auto finish=[&](Proposal const& p,bool yes){return host.resolve(gesture(yes?Op::approve:Op::cancel,p.format,p.card_id),p,yes,clock++);};
  auto check_saved=[&](Proposal const& p,Receipt const& r,std::optional<Bytes> expected={}){test(r.approval_status==1&&!r.setup_failed&&r.items.size()==p.review.items.size(),"approved receipt");for(size_t i=0;i<r.items.size();i++){auto const& item=p.review.items[i];auto bytes=read_exact(fs::path(p.review.destination)/std::wstring(item.filename.begin(),item.filename.end()));test(r.items[i].status==ItemStatus::saved&&bytes.size()==item.length&&same(sha(bytes),item.digest),"reviewed bytes");if(expected)test(bytes==*expected,"old codec byte parity");exports++;}};
  auto q=request(Kind::txt,1);auto forged=gesture(Op::prepare,Kind::txt,1);forged.native_owner_input=false;test(!host.prepare(forged,q,clock++,11,22),"forged gesture");
  auto wrong=gesture(Op::prepare,Kind::pdf,1);test(!host.prepare(wrong,q,clock++,11,22),"wrong operation format");
  auto first_proposal=prep(q);test(bool(first_proposal)&&!fs::exists(target/L"outputs"),"preview no writes");auto fake=*first_proposal;fake.review.items[0].length++;test(finish(fake,true).approval_status==2&&!fs::exists(target/L"outputs"),"tampered review denied");test(finish(*first_proposal,false).approval_status==3&&!fs::exists(target/L"outputs"),"cancel no writes");test(finish(*first_proposal,true).approval_status==2,"replay denied");
  auto p=prep(request(Kind::txt,1));test(bool(p),"card prepared");card.raw_utf16[0]^=1;test(finish(*p,true).approval_status==4&&!fs::exists(target/L"outputs"),"changed card evidence consumed denial");card.raw_utf16[0]^=1;
  p=prep(request(Kind::txt,1));test(bool(p),"stale fixture");live.reply_sequence++;test(host.update(live,clock++),"reply transition");test(finish(*p,true).approval_status==2&&!fs::exists(target/L"outputs"),"stale reply denied");
  p=prep(request(Kind::txt,1));test(bool(p),"expiry fixture");clock=p->review.token.expiry+1;test(host.tick(clock++),"tick expiry");test(finish(*p,true).approval_status==2&&!fs::exists(target/L"outputs"),"expiry denied");
  test(!prep(request(Kind::pptx,1)),"wrong card kind");
  for(auto kind:{Kind::txt,Kind::csv,Kind::xlsx,Kind::pptx}){p=prep(request(kind,kind==Kind::pptx?2:1));test(bool(p),"typed document prepare");check_saved(*p,finish(*p,true),get(kind).expected);test(finish(*p,true).approval_status==2,"one use");}
  p=prep(request(Kind::pdf,1));test(bool(p),"typed hidden PDF");check_saved(*p,finish(*p,true));
  auto context=host.context();Current current=[&](Context const& c){return c==host.context();};for(size_t i=0;i<images.size();i++){auto frozen=snapshot(context,current,{i+1,Kind::png,images[i].source},true,true,false);test(bool(frozen),"typed image snapshot");group.selected.push_back(std::move(*frozen));}
  p=prep(request(Kind::png,3,group.selected.size()));test(bool(p),"typed image prepare");group.selected[0].id++;test(finish(*p,true).approval_status==4,"changed selection ID denied");group.selected[0].id--;
  p=prep(request(Kind::png,3,group.selected.size()));test(bool(p),"typed image retry prepare");check_saved(*p,finish(*p,true));
  p=prep(request(Kind::txt,1));test(bool(p),"panel stale fixture");live.panel=Panel::none;test(host.update(live,clock++),"panel closed");test(finish(*p,true).approval_status==2,"closed panel denies");host.close(clock++);
  std::cout<<"Native typed export host checks "<<checks<<"; exact approved outputs "<<exports<<"; fixed Office direct native byte parity.\n";
  BOOL visible=TRUE;check(SUCCEEDED(ctl->get_IsVisible(&visible))&&!visible&&!IsWindowVisible(hwnd)&&GetForegroundWindow()!=hwnd,"hidden/no focus");

  ctl->Close();web.Reset();ctl.Reset();env.Reset();DestroyWindow(hwnd);std::cout<<"PASS bounded hidden PDF streams, no physical print\n";return 0;
 }catch(std::exception const&e){std::cerr<<e.what()<<"\n";if(ctl)ctl->Close();web.Reset();ctl.Reset();env.Reset();if(hwnd)DestroyWindow(hwnd);return 1;}
}
