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
// Only fixture-owned paths and a no-write witness. Actual adapter publication is
// deliberately invoked with consent=0; the canonical atomic implementation must
// reject this before touching an existing filename or creating a staging file.
AtomicApi real_api{}; unsigned publish_attempts=0, create_attempts=0; Bytes witnessed;
uint32_t refuse_default(uint64_t,const uint16_t*,size_t,const uint8_t*,size_t,uint64_t* out,uint32_t){++create_attempts;*out=0;return 2;}
uint32_t refuse_output(uint64_t,const uint16_t*,size_t,const uint8_t*,size_t,uint32_t,uint64_t* out,uint32_t){++create_attempts;*out=0;return 2;}
uint32_t witness_publish(uint64_t base,const uint16_t* path,size_t plen,const uint8_t* id,size_t idlen,uint64_t child,const uint8_t* cid,size_t clen,uint32_t kind,const uint16_t* name,size_t count,const uint8_t* bytes,size_t length,uint32_t consent){
 ++publish_attempts;check(consent==1 && bytes && length<=MaxOutput,"fixture witness bound grant");witnessed.assign(bytes,bytes+length);
 auto status=real_api.publish(base,path,plen,id,idlen,child,cid,clen,kind,name,count,bytes,length,0);check(status==1,"native consent denial");return status;
}
std::wstring substitute_path;uint64_t substitute_open(const uint16_t*,size_t){return real_api.open(units(substitute_path),substitute_path.size());}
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
  auto target=root/L"fixture-owned";auto other=root/L"other-owned";auto missing=root/L"missing-owned";auto reparse=root/L"reparse-root";
  test(fs::canonical(target).parent_path()==root&&fs::is_directory(target/L"outputs")&&fs::is_directory(other)&&fs::is_directory(missing)&&!fs::exists(missing/L"outputs"),"fixture-only roots");
  real_api=a; a.default_create=&refuse_default;a.output_create=&refuse_output;a.publish=&witness_publish;
  auto selected=[&](fs::path const& p){auto hold=dotty_batch::open(real_api,p.wstring());return hold.id();};auto chosen=selected(target);auto other_id=selected(other);test(!same(chosen,other_id),"distinct selected identities");
  test(!real_api.open(units(reparse.wstring()),reparse.wstring().size()),"reparse root rejected");
  auto bad_root=target.wstring()+L"\\..\\other-owned";test(!real_api.open(units(bad_root),bad_root.size()),"traversal rejected");
  auto docs_=docs();auto get=[&](Kind kind)->DocFixture const&{auto it=std::find_if(docs_.begin(),docs_.end(),[&](auto const& x){return x.kind==kind;});check(it!=docs_.end(),"fixture kind");return *it;};
  auto const& txt=get(Kind::txt);auto const& csv=get(Kind::csv);auto const& xlsx=get(Kind::xlsx);auto const& pptx=get(Kind::pptx);
  for(auto const& f:docs_)if(f.kind==Kind::xlsx||f.kind==Kind::pptx)test(dotty_office::build(f.kind,f.calls[0].input)==f.expected,"native Office exact old bytes");
  Card card{live,1,CardKind::table,Bytes{'T',0,'a',0,'b',0,'l',0,'e',0},txt.calls[0].input,csv.calls[0].input,xlsx.calls[0].input,{}};
  Card deck{live,2,CardKind::slides,Bytes{'S',0,'l',0,'i',0,'d',0,'e',0,'s',0},{},{},{},pptx.calls[0].input};
  auto images=imgs();ImageGroup group{live,3,{},Recipe{Crop::wide,256,Kind::png},true};
  ReadView rv=[&]()->std::optional<View>{return live;};ReadCard rc=[&](uint64_t id)->std::optional<Card>{if(id==1){card.view=live;return card;}if(id==2){deck.view=live;return deck;}return {};};ReadImages ri=[&](uint64_t id)->std::optional<ImageGroup>{if(id!=3)return {};group.view=live;return group;};
  auto make=[&](AtomicApi x,fs::path const& p,Id id){return std::make_unique<Host>(x,api,live,clock++,0,p.wstring(),rv,rc,ri,PrintPort{env.Get(),web.Get(),wait},id);};
  auto refuses=[&](AtomicApi x,fs::path const& p,Id id){try{auto h=make(x,p,id);return false;}catch(...){return true;}};
  auto wrong_id=chosen;wrong_id.a^=1;test(refuses(a,target,wrong_id),"selected identity mismatch");test(refuses(a,reparse,other_id),"reparse host denied");
  auto swapped=a;substitute_path=other.wstring();swapped.open=&substitute_open;test(refuses(swapped,target,chosen),"substitute root on constructor reopen");
  auto host_ptr=make(a,target,chosen);auto& host=*host_ptr;
  auto gesture=[&](Op op,Kind kind,uint64_t id){return Gesture{live,++serial,op,kind,id,true};};
  auto request=[&](Kind kind,uint64_t id,size_t count=1){Request r{id,kind,{}};while(count--)r.filenames.push_back(filename(kind,names++));return r;};
  auto prep=[&](Request const& r){return host.prepare(gesture(Op::prepare,r.format,r.card_id),r,clock++,11,22);};
  auto finish=[&](Proposal const& p,bool yes){return host.resolve(gesture(yes?Op::approve:Op::cancel,p.format,p.card_id),p,yes,clock++);};
  auto no_effect=[&]{test(publish_attempts==0&&create_attempts==0,"no publication callback");};
  auto q=request(Kind::txt,1);auto forged=gesture(Op::prepare,Kind::txt,1);forged.native_owner_input=false;test(!host.prepare(forged,q,clock++,11,22),"forged gesture");
  auto bad=q;bad.filenames[0]="..\\outside.txt";test(!prep(bad),"raw path denied");
  auto first_review=prep(q);test(bool(first_review),"owner prepare");test(first_review->review.destination==(target/L"outputs").wstring(),"exact selected destination");
  auto alter=[&](Proposal changed){test(finish(changed,true).approval_status==2,"tampered shown proposal denied");no_effect();};
  auto changed=*first_review;changed.review.destination=(other/L"outputs").wstring();alter(changed);changed=*first_review;changed.review.items[0].length++;alter(changed);changed=*first_review;changed.review.items[0].digest.a^=1;alter(changed);changed=*first_review;changed.review.items[0].filename="Dotty-2026-12-29-ffffffff.txt";alter(changed);changed=*first_review;changed.review.manifest_hash.a^=1;alter(changed);changed=*first_review;changed.review.token.nonce_a^=1;alter(changed);
  test(finish(*first_review,false).approval_status==3,"cancel");test(finish(*first_review,true).approval_status==2,"replay");no_effect();
  auto p=prep(request(Kind::txt,1));test(bool(p),"source prepare");card.raw_utf16[0]^=1;test(finish(*p,true).approval_status==4,"changed evidence denied");card.raw_utf16[0]^=1;no_effect();
  p=prep(request(Kind::txt,1));test(bool(p),"stale prepare");live.reply_sequence++;test(host.update(live,clock++),"reply revised");test(finish(*p,true).approval_status==2,"stale denied");no_effect();
  p=prep(request(Kind::txt,1));test(bool(p),"expiry prepare");clock=p->review.token.expiry+1;test(host.tick(clock++),"expiry tick");test(finish(*p,true).approval_status==2,"expiry denied");no_effect();
  // Selected workspace has an existing sentinel collision name created by the runner.
  auto sentinel=target/L"outputs"/L"Dotty-2026-12-29-ffffffff.txt";
  auto original=read_exact(sentinel);test(original==Bytes({'s','e','n','t','i','n','e','l'}),"fixture sentinel");
  for(auto kind:{Kind::txt,Kind::csv,Kind::xlsx,Kind::pptx,Kind::pdf}){
   auto req=request(kind,kind==Kind::pptx?2:1);if(kind==Kind::txt)req.filenames[0]="Dotty-2026-12-29-ffffffff.txt";
   p=prep(req);test(bool(p),"document prepared");test(p->review.destination==(target/L"outputs").wstring()&&p->review.items.size()==1&&p->review.items[0].filename==req.filenames[0],"review exact display fields");
   auto forged_approval=gesture(Op::approve,kind,req.card_id);forged_approval.native_owner_input=false;test(host.resolve(forged_approval,*p,true,clock++).approval_status==2,"independent native consent required");
   auto before=publish_attempts;auto receipt=finish(*p,true);test(receipt.approval_status==1&&!receipt.setup_failed&&receipt.items.size()==1&&receipt.items[0].status==ItemStatus::failed&&receipt.items[0].native_status==1,"witness denies actual write");
   test(publish_attempts==before+1&&witnessed.size()==p->review.items[0].length&&same(sha(witnessed),p->review.items[0].digest),"exact reviewed immutable bytes");
   if(kind==Kind::pdf)test(witnessed.size()>5&&std::string(witnessed.begin(),witnessed.begin()+5)=="%PDF-","bounded hidden PDF stream");else test(witnessed==get(kind).expected,"exact legacy bytes");
   test(finish(*p,true).approval_status==2&&publish_attempts==before+1,"one-shot no retry");exports++;
  }
  test(read_exact(sentinel)==original&&std::distance(fs::directory_iterator(target/L"outputs"),fs::directory_iterator())==1,"sentinel unchanged/no output or staging");test(create_attempts==0&&publish_attempts==5,"only approved witness calls");
  host.close(clock++);
  auto absent=make(a,missing,selected(missing));auto req=request(Kind::txt,1);p=absent->prepare(gesture(Op::prepare,Kind::txt,1),req,clock++,11,22);test(bool(p)&&!fs::exists(missing/L"outputs"),"missing destination no create before approval");
  test(absent->resolve(gesture(Op::cancel,Kind::txt,1),*p,false,clock++).approval_status==3&&!fs::exists(missing/L"outputs")&&create_attempts==0,"cancel does not create");absent->close(clock++);
  // Direct bound publisher root reset uses the same selected identity, never
  // accepts a replacement identity supplied by its reopen operation.
  Context c{101,202,1,500}, next=c;next.generation++;
  Publisher pub(a,api,c,clock++,0,target.wstring(),chosen);Batch batch{c,{},{{Kind::txt,"Dotty-2026-12-29-ffffffff.txt",Bytes{'x'}}},{},"synthetic reset"};
  auto token=pub.prepare(batch,clock++,5,6);test(bool(token)&&bool(pub.review(c,*token)),"root reset pending review");
  test(!pub.reset(c,next,clock++,0,other.wstring(),chosen),"mismatched selected reset denied");
  test(pub.reset(c,next,clock++,0,other.wstring(),other_id),"explicit new selected root");
  test(pub.approve(c,*token,true,{},batch.trusted_manifest,clock++).approval_status==2,"old root approval retired");pub.close(next,clock++);
  test(fs::is_empty(other),"outside fixture destination untouched");
  std::cout<<"PASS selected workspace document owner checks "<<checks<<"; exact approved byte witnesses "<<exports<<"; zero publications, zero directory creation\n";
  BOOL visible=TRUE;check(SUCCEEDED(ctl->get_IsVisible(&visible))&&!visible&&!IsWindowVisible(hwnd)&&GetForegroundWindow()!=hwnd,"hidden/no focus");

  ctl->Close();web.Reset();ctl.Reset();env.Reset();DestroyWindow(hwnd);std::cout<<"PASS bounded hidden PDF streams, no physical print\n";return 0;
 }catch(std::exception const&e){std::cerr<<e.what()<<"\n";if(ctl)ctl->Close();web.Reset();ctl.Reset();env.Reset();if(hwnd)DestroyWindow(hwnd);return 1;}
}
