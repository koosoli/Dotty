#define _WIN32_WINNT 0x0A00
#include "local-panel.cpp"
#include "local-reply-image.hpp"
#include "service-dispatch.hpp"
#include <fstream>
#include <wrl.h>
#include <WebView2EnvironmentOptions.h>
#include <filesystem>
#include <map>
#include <functional>
#include <atomic>
using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;
using Microsoft::WRL::Make;
using namespace dotty_bridge;
using namespace dotty_transport;
using namespace dotty_controller;
using namespace dotty_shell;
using namespace dotty_local;
using std::wstring;
static const wstring fixture_id=L"0123456789abcdef~abcdef01234567";
static const wstring canonical=L"https://chatgpt.com/dots/"+fixture_id;
static const wstring observer_nonce=L"fixture_observer_aabbccddeeff";
static const wstring command_nonce=L"fixture_command_aabbccddeeff";
static HWND fixture_window=nullptr,local_window=nullptr;
static std::atomic<bool> fixture_focused=false;
static std::atomic<unsigned> other_foreground_events=0;
static bool own_focus(HWND w){return w&&((fixture_window&&(w==fixture_window||IsChild(fixture_window,w)||GetAncestor(w,GA_ROOT)==fixture_window))||(local_window&&(w==local_window||IsChild(local_window,w)||GetAncestor(w,GA_ROOT)==local_window)));}
static void CALLBACK foreground_event(HWINEVENTHOOK,DWORD,HWND w,LONG,LONG,DWORD,DWORD){
 if(own_focus(w))fixture_focused=true;else other_foreground_events++;
}
static bool wait_for(std::function<bool()> done,DWORD timeout=15000){
 auto until=GetTickCount64()+timeout;
 while(!done()&&GetTickCount64()<until){
  MSG m;while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){if(m.message==WM_QUIT)return false;TranslateMessage(&m);DispatchMessageW(&m);}
  if(done())break;
  MsgWaitForMultipleObjectsEx(0,nullptr,20,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
 }
 return done();
}
static wstring source(ICoreWebView2* web){LPWSTR p=nullptr;if(!web||FAILED(web->get_Source(&p))||!p)return {};wstring s(p);CoTaskMemFree(p);return s;}
static void require(bool v,const char* msg){if(!v)throw std::runtime_error(msg);}
struct ScriptReply{HRESULT hr=E_PENDING;wstring raw;bool complete=false;};
static ScriptReply execute(ICoreWebView2* web,wstring const& script){
 auto result=std::make_shared<ScriptReply>();
 auto done=Callback<ICoreWebView2ExecuteScriptCompletedHandler>([result](HRESULT hr,LPCWSTR raw)->HRESULT{
  result->hr=hr;if(raw)result->raw=raw;result->complete=true;return S_OK;});
 if(FAILED(web->ExecuteScript(script.c_str(),done.Get())))return {};
 if(!wait_for([&]{return result->complete;}))return {};
 return *result;
}
static ScriptReply cdp(ICoreWebView2* web,const wchar_t* method,const wchar_t* params=L"{}"){
 auto result=std::make_shared<ScriptReply>();
 auto done=Callback<ICoreWebView2CallDevToolsProtocolMethodCompletedHandler>([result](HRESULT hr,LPCWSTR raw)->HRESULT{
  result->hr=hr;if(raw)result->raw=raw;result->complete=true;return S_OK;});
 if(FAILED(web->CallDevToolsProtocolMethod(method,params,done.Get())))return {};
 if(!wait_for([&]{return result->complete;}))return {};
 return *result;
}
static wstring fixture_wrap(wstring const& exact_script){
 // Test-only lexical mapping. The real source remains about:blank. This
 // never ships or enters adapter.cpp; production execute_checked rejects it.
 return L"(()=>{const location={get href(){return window.__fixtureRoute;}};return "+exact_script+L"})()";
}
static const wchar_t* html=LR"FIXTURE(
<!doctype html><meta charset="utf-8"><meta http-equiv="Content-Security-Policy" content="default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; img-src data:; connect-src 'none'; frame-src about:;">
<style>body{font:16px sans-serif}main{display:block;width:700px}article{display:block;padding:8px}textarea{width:300px;height:60px}button{padding:5px}</style>
<main class="thread-pane">
<article class="self message-row" data-message-id="old-user"><div class="message-text">Synthetic previous request</div></article>
<article class="message-row" data-message-id="answer-1"><div class="message-text">Choose a colour</div><div role="group" aria-label="choose an option"><button type="button" aria-pressed="false">Blue</button><button type="button" aria-pressed="false">Red</button></div></article>
<form><textarea></textarea><input type="file" hidden multiple><button type="button" aria-label="Send message" disabled>Send</button></form>
</main><button type="button" aria-label="Start call">Call</button>
<script>
window.__fixtureRoute='https://chatgpt.com/dots/0123456789abcdef~abcdef01234567';
window.__fixtureSends=0;window.__fixtureChoices=0;
const root=document.querySelector('main'),editor=document.querySelector('textarea'),send=document.querySelector('[aria-label="Send message"]');
editor.addEventListener('input',()=>send.disabled=!editor.value.trim());
root.querySelector('[role="group"]').addEventListener('click',e=>{if(e.target.tagName==='BUTTON'){window.__fixtureChoices++;e.target.setAttribute('aria-pressed','true');}});
send.addEventListener('click',()=>{window.__fixtureSends++;const row=document.createElement('article');row.className='self message-row';row.dataset.messageId='posted-'+window.__fixtureSends;
const t=document.createElement('div');t.className='message-text';t.textContent=editor.value;row.append(t);root.insertBefore(row,root.querySelector('form'));editor.value='';send.disabled=true;});
</script>)FIXTURE";
int main(int argc,char** argv){
 HWND hwnd=nullptr;HWINEVENTHOOK focus_hook=nullptr;ComPtr<ICoreWebView2Environment> env;ComPtr<ICoreWebView2Controller> controller;ComPtr<ICoreWebView2> web; HWND local_hwnd=nullptr;ComPtr<ICoreWebView2Environment> local_env;ComPtr<ICoreWebView2Controller> local_ctl;ComPtr<ICoreWebView2> local_web;
 auto foreground=GetForegroundWindow();uint32_t generation=0,ticket=0;unsigned denied=0,navigations=0,accepted_signals=0,rejected_signals=0;
 bool nav_complete=false,nav_success=false,fixture_nav_pending=false;wstring nav_scheme;
 std::map<uint64_t,wstring> default_contexts;wstring main_frame;Coordinator coordinator;OwnerInstance owner_instance;ShellLifecycle shell(coordinator);
 auto mapped_source=[&](bool top=true){return Source{1,source(web.Get())==L"about:blank"?canonical:L"",top};};
 ComPtr<ICoreWebView2DevToolsProtocolEventReceiver> ctx_rx,clear_rx,console_rx;
 try{
  require(argc==2,"isolated data folder required");
  auto folder=std::filesystem::absolute(std::filesystem::path(argv[1]));require(folder.filename().wstring().starts_with(L"runtime-fixture-profile-"),"fixture profile name only");
  require(!std::filesystem::exists(folder),"fresh fixture profile required");
  wchar_t executable[32768]{};auto chars=GetModuleFileNameW(nullptr,executable,32768);
  require(chars>0&&chars<32768,"runtime fixture executable path unavailable");
  require(std::filesystem::weakly_canonical(folder.parent_path())==std::filesystem::weakly_canonical(std::filesystem::path(executable).parent_path()),"fixture profile must be beside isolated executable");
  winrt::init_apartment(winrt::apartment_type::single_threaded);
  require(owner_instance.acquire(folder.filename().wstring(),true)==InstanceRole::primary,"fixture singleton primary unavailable");
  require(shell.start(true,true)&&shell.select(fixture_id,true,false),"trusted fixture owner selection");
  require(shell.snapshot().state==State::dormant&&!env&&!controller&&!web,"WebView eagerly constructed");
  require(shell.event(Intent::restore_opt_in,{true,false})==Effect::none&&shell.event(Intent::hover,{true,false})==Effect::none,"implicit startup requested WebView");
  require(shell.event(Intent::second_instance,{true,false})==Effect::show_panel_noactivate&&shell.event(Intent::hotkey_toggle,{true,true})==Effect::hide_panel,"local shell toggle");
  require(shell.snapshot().state==State::dormant&&!env&&!controller&&!web,"shell event opened WebView");
  require(shell.event(Intent::owner_connect,{true,false})==Effect::none,"unconfirmed connect accepted");
  require(shell.event(Intent::owner_connect,{true,true})==Effect::start_hidden_controller&&shell.snapshot().state==State::opening,"explicit fixture connect denied");
  hwnd=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,L"STATIC",L"Hidden Dotty test only",WS_POPUP,0,0,800,600,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
  require(hwnd&&!IsWindowVisible(hwnd),"hidden HWND unavailable");fixture_window=hwnd;focus_hook=SetWinEventHook(EVENT_SYSTEM_FOREGROUND,EVENT_SYSTEM_FOREGROUND,nullptr,foreground_event,0,0,WINEVENT_OUTOFCONTEXT);require(focus_hook&&!own_focus(GetForegroundWindow()),"focus monitor unavailable");
  auto opts=Make<CoreWebView2EnvironmentOptions>();
  require(bool(opts),"environment options failed");
  require(SUCCEEDED(opts->put_AdditionalBrowserArguments(L"--disable-background-networking --disable-component-update --disable-sync --no-first-run --no-default-browser-check --host-resolver-rules=\"MAP * ~NOTFOUND\" --proxy-server=http://127.0.0.1:9 --proxy-bypass-list=<-loopback>")),"offline options");
  bool ready=false;HRESULT result=E_PENDING;
  auto envcb=Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>([&](HRESULT hr,ICoreWebView2Environment* value)->HRESULT{
   result=hr;if(value)env=value;ready=true;return S_OK;});
  require(SUCCEEDED(CreateCoreWebView2EnvironmentWithOptions(nullptr,folder.c_str(),opts.Get(),envcb.Get())),"environment creation request");
  require(wait_for([&]{return ready;},25000)&&SUCCEEDED(result)&&env,"environment unavailable");
  ready=false;result=E_PENDING;
  auto ctlcb=Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>([&](HRESULT hr,ICoreWebView2Controller* value)->HRESULT{result=hr;if(value)controller=value;ready=true;return S_OK;});
  require(SUCCEEDED(env->CreateCoreWebView2Controller(hwnd,ctlcb.Get())),"controller request failed");
  require(wait_for([&]{return ready;},25000)&&SUCCEEDED(result)&&controller,"controller unavailable");
  RECT bounds{0,0,800,600};require(SUCCEEDED(controller->put_IsVisible(FALSE))&&SUCCEEDED(controller->put_Bounds(bounds))&&SUCCEEDED(controller->get_CoreWebView2(&web))&&web,"hidden controller bounds");
  BOOL shown=TRUE;require(SUCCEEDED(controller->get_IsVisible(&shown))&&!shown&&!IsWindowVisible(hwnd),"controller not hidden");
  ComPtr<ICoreWebView2Settings> settings;require(SUCCEEDED(web->get_Settings(&settings))&&settings,"settings unavailable");
  require(SUCCEEDED(settings->put_AreHostObjectsAllowed(FALSE))&&SUCCEEDED(settings->put_IsWebMessageEnabled(FALSE))&&SUCCEEDED(settings->put_AreDevToolsEnabled(FALSE)),"security setup");
  EventRegistrationToken tnav{},tcomplete{},tweb{},tpop{},tctx{},tclear{},tconsole{},tperm{};
  auto nav=Callback<ICoreWebView2NavigationStartingEventHandler>([&](ICoreWebView2*,ICoreWebView2NavigationStartingEventArgs* e)->HRESULT{
   LPWSTR p=nullptr;wstring uri;if(SUCCEEDED(e->get_Uri(&p))&&p){uri=p;CoTaskMemFree(p);}
   nav_scheme=uri.starts_with(L"data:")?L"data":uri==L"about:blank"?L"about:blank":L"other";
   if(!fixture_nav_pending||(uri!=L"about:blank"&&!uri.starts_with(L"data:text/html"))){denied++;e->put_Cancel(TRUE);return S_OK;}fixture_nav_pending=false;
   generation++;ticket=0;navigations++;default_contexts.clear();main_frame.clear();coordinator.navigating(1);return S_OK;
  });
  auto complete=Callback<ICoreWebView2NavigationCompletedEventHandler>([&](ICoreWebView2*,ICoreWebView2NavigationCompletedEventArgs* e)->HRESULT{BOOL ok=FALSE;e->get_IsSuccess(&ok);nav_success=ok;nav_complete=true;return S_OK;});
  auto resource=Callback<ICoreWebView2WebResourceRequestedEventHandler>([&](ICoreWebView2*,ICoreWebView2WebResourceRequestedEventArgs* e)->HRESULT{
   denied++;ComPtr<ICoreWebView2WebResourceResponse> response;
   if(SUCCEEDED(env->CreateWebResourceResponse(nullptr,403,L"Offline fixture: blocked",L"Content-Type: text/plain",response.GetAddressOf())))e->put_Response(response.Get());return S_OK;
  });
  auto pop=Callback<ICoreWebView2NewWindowRequestedEventHandler>([](ICoreWebView2*,ICoreWebView2NewWindowRequestedEventArgs* e)->HRESULT{return e->put_Handled(TRUE);});
  auto perm=Callback<ICoreWebView2PermissionRequestedEventHandler>([](ICoreWebView2*,ICoreWebView2PermissionRequestedEventArgs* e)->HRESULT{return e->put_State(COREWEBVIEW2_PERMISSION_STATE_DENY);});
  require(SUCCEEDED(web->add_NavigationStarting(nav.Get(),&tnav))&&SUCCEEDED(web->add_NavigationCompleted(complete.Get(),&tcomplete))&&
          SUCCEEDED(web->AddWebResourceRequestedFilter(L"*",COREWEBVIEW2_WEB_RESOURCE_CONTEXT_ALL))&&SUCCEEDED(web->add_WebResourceRequested(resource.Get(),&tweb))&&
          SUCCEEDED(web->add_NewWindowRequested(pop.Get(),&tpop))&&SUCCEEDED(web->add_PermissionRequested(perm.Get(),&tperm)),"offline guards");
  require(SUCCEEDED(web->GetDevToolsProtocolEventReceiver(L"Runtime.executionContextCreated",ctx_rx.GetAddressOf()))&&
          SUCCEEDED(web->GetDevToolsProtocolEventReceiver(L"Runtime.executionContextsCleared",clear_rx.GetAddressOf()))&&
          SUCCEEDED(web->GetDevToolsProtocolEventReceiver(L"Runtime.consoleAPICalled",console_rx.GetAddressOf())),"CDP receivers");
  auto ctx_event=Callback<ICoreWebView2DevToolsProtocolEventReceivedEventHandler>([&](ICoreWebView2*,ICoreWebView2DevToolsProtocolEventReceivedEventArgs* e)->HRESULT{
   LPWSTR p=nullptr;if(FAILED(e->get_ParameterObjectAsJson(&p))||!p)return S_OK;wstring raw(p);CoTaskMemFree(p);
   try{if(raw.size()>65536)return S_OK;auto o=JsonObject::Parse(hstring(raw)).GetNamedObject(L"context");auto aux=o.GetNamedObject(L"auxData");
    if(aux.GetNamedBoolean(L"isDefault",false)){auto n=o.GetNamedNumber(L"id");auto frame=field(aux,L"frameId",128);if(n>0&&n<=0xffffffff&&std::floor(n)==n)default_contexts[uint64_t(n)]=frame;}
   }catch(...){}return S_OK;
  });
  auto clear_event=Callback<ICoreWebView2DevToolsProtocolEventReceivedEventHandler>([&](ICoreWebView2*,ICoreWebView2DevToolsProtocolEventReceivedEventArgs*)->HRESULT{default_contexts.clear();coordinator.observer_context_lost(1);return S_OK;});
  auto console_event=Callback<ICoreWebView2DevToolsProtocolEventReceivedEventHandler>([&](ICoreWebView2*,ICoreWebView2DevToolsProtocolEventReceivedEventArgs* e)->HRESULT{
   LPWSTR p=nullptr;if(FAILED(e->get_ParameterObjectAsJson(&p))||!p)return S_OK;wstring raw(p);CoTaskMemFree(p);
   try{if(raw.size()>65536)return S_OK;auto o=JsonObject::Parse(hstring(raw));if(o.GetNamedString(L"type")!=L"debug")return S_OK;
    auto args=o.GetNamedArray(L"args");if(args.Size()!=1)return S_OK;auto a=args.GetAt(0).GetObject();if(a.GetNamedString(L"type")!=L"string")return S_OK;
    auto msg=field(a,L"value",256);if(!msg.starts_with(L"[DOTTY_EVENT:"))return S_OK;auto n=o.GetNamedNumber(L"executionContextId");
    if(n<=0||n>0xffffffff||std::floor(n)!=n){rejected_signals++;return S_OK;}
    auto context=uint64_t(n);auto it=default_contexts.find(context);bool top=it!=default_contexts.end()&&!main_frame.empty()&&it->second==main_frame;
    // The test route is mapped ONLY inside this fixture. Actual about:blank must
    // be checked independently and never accepted by the production source gate.
    if(source(web.Get())==L"about:blank"&&coordinator.signal(mapped_source(top),context,msg))accepted_signals++;else rejected_signals++;
   }catch(...){}return S_OK;
  });
  require(SUCCEEDED(ctx_rx->add_DevToolsProtocolEventReceived(ctx_event.Get(),&tctx))&&SUCCEEDED(clear_rx->add_DevToolsProtocolEventReceived(clear_event.Get(),&tclear))&&
          SUCCEEDED(console_rx->add_DevToolsProtocolEventReceived(console_event.Get(),&tconsole)),"CDP event subscriptions");
  require(SUCCEEDED(cdp(web.Get(),L"Runtime.enable").hr)&&SUCCEEDED(cdp(web.Get(),L"Page.enable").hr),"CDP enable failed");
  require(shell.controller_opened(1,command_nonce),"shell controller attach");
  nav_complete=false;fixture_nav_pending=true;require(SUCCEEDED(web->NavigateToString(html)),"fixture navigation request");
  require(wait_for([&]{return nav_complete;})&&nav_success&&source(web.Get())==L"about:blank"&&generation>0,"synthetic about:blank navigation failed");
  auto frame_tree=cdp(web.Get(),L"Page.getFrameTree");require(SUCCEEDED(frame_tree.hr),"main frame tree unavailable");
  main_frame=field(JsonObject::Parse(hstring(frame_tree.raw)).GetNamedObject(L"frameTree").GetNamedObject(L"frame"),L"id",128);
  uint64_t main_context=0;for(auto const& [context,frame]:default_contexts)if(frame==main_frame)main_context=context;
  require(main_context!=0,"top-frame default execution context unavailable");require(coordinator.navigation_complete(mapped_source()),"coordinator bound fixture mapping");
  auto make_request=[&](Op op){Request r{op,fixture_id,canonical};r.gesture=true;r.hidden=true;r.nonce=observer_nonce;return r;};
  auto null_completion=Callback<ICoreWebView2ExecuteScriptCompletedHandler>([](HRESULT,LPCWSTR)->HRESULT{return S_OK;});
  require(execute_checked(web.Get(),make_request(Op::status),{generation,1,1},command_nonce,null_completion.Get())==E_ACCESSDENIED,"real route guard accepted synthetic source");
  // The actual production COM port also rejects the synthetic actual source.
  auto forbidden=coordinator.begin({Op::status},mapped_source(),GetTickCount64());require(bool(forbidden.command),"fixture preflight");
  ComPort real_port(coordinator,web.Get(),1);
  require(real_port.start(forbidden.command->stamp,null_completion.Get())==E_ACCESSDENIED,"production COM port accepted fixture mapping");
  require(coordinator.cancel(forbidden.command->stamp,mapped_source())==Finish::refused,"fixture plan cleanup");
  auto run=[&](Action const& action,std::function<bool(Stamp)> bind={ })->wstring{
    require(source(web.Get())==L"about:blank"&&!IsWindowVisible(hwnd),"fixture source/visibility changed");
    auto plan=coordinator.begin(action,mapped_source(),GetTickCount64());
    require(plan.decision==Disposition::execute&&plan.command,"coordinator refused valid fixture command");
    auto command=*plan.command;auto stamp=command.stamp;if(bind)require(bind(stamp),"fixture bind rejected");
    auto begin=begin_script(command.request,stamp,command.command_nonce);require(bool(begin),"native request refused");
    require(coordinator.dispatch(stamp,mapped_source()),"coordinator dispatch");
    auto started=execute(web.Get(),fixture_wrap(*begin));require(SUCCEEDED(started.hr)&&started.raw==L"true","native begin failed");
    auto poll=poll_script(stamp,command.command_nonce);require(bool(poll),"native poll generation");
    wstring value;bool finished=false;
    require(wait_for([&]{if(finished)return true;
     if(!coordinator.poll(stamp,mapped_source()))throw std::runtime_error("coordinator poll stale");
     auto r=execute(web.Get(),*poll);if(FAILED(r.hr))throw std::runtime_error("poll ExecuteScript failed");
     auto o=JsonObject::Parse(hstring(r.raw));if(!o.GetNamedBoolean(L"done",false))return false;
     value=wstring(o.GetNamedValue(L"value").Stringify());
     auto result=coordinator.complete(stamp,mapped_source(),value,GetTickCount64());
     require(result!=Finish::ignored&&result!=Finish::refused&&result!=Finish::review,"coordinator result refused");
     finished=true;return true;},7000)&&finished,"native result timeout");
    auto again=execute(web.Get(),*poll);require(SUCCEEDED(again.hr)&&!JsonObject::Parse(hstring(again.raw)).GetNamedBoolean(L"done",false),"result replay");
    require(!coordinator.poll(stamp,mapped_source()),"coordinator accepted consumed result");
    return value;
  };
  run({Op::status});auto status=coordinator.last_status();require(status&&status->connected&&status->ready&&status->card&&status->call==Call::inactive,"typed DOM status/card missing");
  // Exact local avatar assets in a SEPARATE hidden WebView2 environment/profile.
  // Never map the real app root; only staged known public local UI assets.
  auto assets=std::filesystem::path(executable).parent_path()/L"ui-assets";
  require(std::filesystem::is_regular_file(assets/L"avatar.html"),"staged exact local UI assets missing");
  auto local_profile=folder.parent_path()/(folder.filename().wstring()+L"-ui");
  require(!std::filesystem::exists(local_profile),"fresh local UI fixture profile required");
  local_hwnd=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,L"STATIC",L"Hidden local Dotty UI fixture only",WS_POPUP,0,0,550,750,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
  require(local_hwnd&&!IsWindowVisible(local_hwnd),"local UI HWND hidden");local_window=local_hwnd;
  ready=false;result=E_PENDING;
  auto local_envcb=Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>([&](HRESULT hr,ICoreWebView2Environment* value)->HRESULT{result=hr;if(value)local_env=value;ready=true;return S_OK;});
  require(SUCCEEDED(CreateCoreWebView2EnvironmentWithOptions(nullptr,local_profile.c_str(),opts.Get(),local_envcb.Get())),"local UI environment request");
  require(wait_for([&]{return ready;},25000)&&SUCCEEDED(result)&&local_env,"local UI environment");
  ready=false;result=E_PENDING;
  auto local_ctlcb=Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>([&](HRESULT hr,ICoreWebView2Controller* value)->HRESULT{result=hr;if(value)local_ctl=value;ready=true;return S_OK;});
  require(SUCCEEDED(local_env->CreateCoreWebView2Controller(local_hwnd,local_ctlcb.Get())),"local UI controller request");
  require(wait_for([&]{return ready;},25000)&&SUCCEEDED(result)&&local_ctl,"local UI controller");
  RECT local_bounds{0,0,550,750};require(SUCCEEDED(local_ctl->put_IsVisible(FALSE))&&SUCCEEDED(local_ctl->put_Bounds(local_bounds))&&SUCCEEDED(local_ctl->get_CoreWebView2(&local_web))&&local_web,"local UI controller hidden");
  ComPtr<ICoreWebView2Settings> local_settings;require(SUCCEEDED(local_web->get_Settings(&local_settings))&&local_settings,"local settings");
  require(SUCCEEDED(local_settings->put_AreHostObjectsAllowed(FALSE))&&SUCCEEDED(local_settings->put_IsWebMessageEnabled(TRUE))&&SUCCEEDED(local_settings->put_AreDevToolsEnabled(FALSE)),"local-only message boundary");
  BOOL remote_messaging=TRUE;require(SUCCEEDED(settings->get_IsWebMessageEnabled(&remote_messaging))&&!remote_messaging,"remote WebMessage accidentally enabled");
  ComPtr<ICoreWebView2_3> local3;require(SUCCEEDED(local_web.As(&local3))&&local3,"virtual host mapping unavailable");
  require(SUCCEEDED(local3->SetVirtualHostNameToFolderMapping(L"dotty-ui.invalid",assets.c_str(),COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_DENY_CORS)),"local asset mapping failed");
  LocalBoundary local_bridge;const wstring local_owner=L"local_owner_fixture_"+folder.filename().wstring().substr(folder.filename().wstring().size()-32);
  require(local_bridge.bind(2,local_owner,1),"local immutable owner binding");
  auto local_source=[&](){return LocalSource{2,source(local_web.Get()),source(local_web.Get()),true};};
  std::ifstream seed_file(std::filesystem::path(executable).parent_path()/L"synthetic-state.json",std::ios::binary);
  require(bool(seed_file),"synthetic state missing");std::string seed((std::istreambuf_iterator<char>(seed_file)),{});PanelState panel(wstring(to_hstring(seed)));auto sync_panel=[&](){dotty_reply::OwnerFacts f;f.trustedSource=true;f.localVisible=true;f.review=coordinator.snapshot().review_required;return panel.synchronize(coordinator,f,GetTickCount64());};sync_panel();
  std::ifstream preset_file(std::filesystem::path(executable).parent_path()/L"synthetic-presets.json",std::ios::binary);require(bool(preset_file),"source-defined bilingual presets missing");std::string preset_bytes((std::istreambuf_iterator<char>(preset_file)),{});auto presets=JsonObject::Parse(to_hstring(preset_bytes));bool vision_requested=false;LocalImageDelivery images;bool allow_image_read=false,stale_image_read=false;unsigned image_reads=0,image_denials=0;
  std::ifstream png_file(std::filesystem::path(executable).parent_path()/L"synthetic-png-url.txt",std::ios::binary);require(bool(png_file),"synthetic PNG missing");std::string png_bytes((std::istreambuf_iterator<char>(png_file)),{});const wstring png_url(to_hstring(png_bytes));
  bool local_nav_pending=true,local_complete=false,local_success=false;unsigned local_blocked=0,local_denied=0;
  EventRegistrationToken ln{},lc{},lr{},lm{},lp{},lperm{};
  auto local_nav=Callback<ICoreWebView2NavigationStartingEventHandler>([&](ICoreWebView2*,ICoreWebView2NavigationStartingEventArgs* e)->HRESULT{
   LPWSTR p=nullptr;wstring uri;if(SUCCEEDED(e->get_Uri(&p))&&p){uri=p;CoTaskMemFree(p);}
   if(!local_nav_pending||uri!=LocalOrigin){local_blocked++;e->put_Cancel(TRUE);return S_OK;}
   local_nav_pending=false;return S_OK;
  });
  auto local_done=Callback<ICoreWebView2NavigationCompletedEventHandler>([&](ICoreWebView2*,ICoreWebView2NavigationCompletedEventArgs* e)->HRESULT{BOOL ok=FALSE;e->get_IsSuccess(&ok);local_success=ok;local_complete=true;return S_OK;});
  auto local_resource=Callback<ICoreWebView2WebResourceRequestedEventHandler>([&](ICoreWebView2*,ICoreWebView2WebResourceRequestedEventArgs* e)->HRESULT{
   ComPtr<ICoreWebView2WebResourceRequest> request;LPWSTR p=nullptr;wstring uri;
   if(SUCCEEDED(e->get_Request(&request))&&request&&SUCCEEDED(request->get_Uri(&p))&&p){uri=p;CoTaskMemFree(p);}
   for(auto file:{L"avatar.html",L"avatar.css",L"avatar.js",L"sound-presets.js",L"navigation.js",L"film.js",L"scene.js",L"protocol.js",L"fonts/DottyPixels.ttf"})
    if(uri==wstring(L"https://dotty-ui.invalid/")+file)return S_OK;
   local_blocked++;ComPtr<ICoreWebView2WebResourceResponse> response;
   if(SUCCEEDED(local_env->CreateWebResourceResponse(nullptr,403,L"Local fixture blocked",L"Content-Type: text/plain",response.GetAddressOf())))e->put_Response(response.Get());return S_OK;
  });
  auto local_msg=Callback<ICoreWebView2WebMessageReceivedEventHandler>([&](ICoreWebView2* sender,ICoreWebView2WebMessageReceivedEventArgs* e)->HRESULT{
   // Only the top-level local controller event is subscribed. Never subscribe
   // remote controller or frame messages. Check actual independent source too.
   if(sender!=local_web.Get()){local_denied++;return S_OK;}
   LPWSTR p=nullptr,q=nullptr;if(FAILED(e->get_Source(&p))||!p){local_denied++;return S_OK;}wstring from(p);CoTaskMemFree(p);
   if(FAILED(e->TryGetWebMessageAsString(&q))||!q){local_denied++;return S_OK;}
   wstring raw(q);CoTaskMemFree(q);
   if(!local_bridge.receive({2,source(local_web.Get()),from,true},raw))local_denied++;
   return S_OK; // process queue outside callback to avoid re-entrant COM calls
  });
  require(SUCCEEDED(local_web->add_NavigationStarting(local_nav.Get(),&ln))&&SUCCEEDED(local_web->add_NavigationCompleted(local_done.Get(),&lc))&&
          SUCCEEDED(local_web->AddWebResourceRequestedFilter(L"*",COREWEBVIEW2_WEB_RESOURCE_CONTEXT_ALL))&&SUCCEEDED(local_web->add_WebResourceRequested(local_resource.Get(),&lr))&&
          SUCCEEDED(local_web->add_WebMessageReceived(local_msg.Get(),&lm))&&SUCCEEDED(local_web->add_NewWindowRequested(pop.Get(),&lp))&&SUCCEEDED(local_web->add_PermissionRequested(perm.Get(),&lperm)),"local UI resource/event restrictions");
  auto shim=bootstrap(local_owner,1);require(bool(shim),"fixed local UI shim unavailable");
  bool shim_ready=false;HRESULT shim_result=E_PENDING;
  auto shimcb=Callback<ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler>([&](HRESULT hr,LPCWSTR)->HRESULT{shim_result=hr;shim_ready=true;return S_OK;});
  require(SUCCEEDED(local_web->AddScriptToExecuteOnDocumentCreated(shim->c_str(),shimcb.Get()))&&wait_for([&]{return shim_ready;})&&SUCCEEDED(shim_result),"local UI immutable shim injection");
  require(SUCCEEDED(local_web->Navigate(LocalOrigin))&&wait_for([&]{return local_complete;})&&local_success&&source(local_web.Get())==LocalOrigin,"local UI exact source failed");
  auto local_exec=[&](wstring const& code){return execute(local_web.Get(),code);}; // synthetic test DOM interaction only
  require(local_exec(L"Object.isFrozen(window.dotty)&&Object.getOwnPropertyDescriptor(window,'dotty').writable===false&&Object.getOwnPropertyDescriptor(window,'dotty').configurable===false").raw==L"true","immutable local facade");
  auto push=[&](){
   require(local_bridge.matches(local_source()),"local state destination mismatch");
   require(SUCCEEDED(local_web->PostWebMessageAsJson(local_bridge.state_message(panel.snapshot()).c_str())),"local state publish");
  };
  namespace sd=dotty_service_dispatch;
  sd::SyntheticDispatcher services;uint64_t focus_epoch=1,service_serial=0;unsigned project_policy_count=0,dictation_policy_count=0,call_policy_count=0;bool fixture_project_accept=false,fixture_dictation_accept=false,fixture_dictation_stale=false,fixture_call_test=false;
  const serviceprobe_Identity synthetic_root{101,202,303};
  auto service_context=[&](){
   auto n=panel.panel();sd::Panel p=sd::Panel::none;
   if(n==L"chat")p=sd::Panel::chat;else if(n==L"reply")p=sd::Panel::reply;else if(n==L"peek")p=sd::Panel::peek;
   else if(n==L"coding")p=sd::Panel::coding;else if(n==L"settings")p=sd::Panel::settings;else if(n==L"brain")p=sd::Panel::brain;
   auto c=panel.snapshot();return sd::Context{9911,GetCurrentThreadId(),2,local_bridge.generation(),coordinator.snapshot().generation,777,focus_epoch,p,
    local_bridge.matches(local_source()),true,c.GetNamedBoolean(L"busy",false),c.GetNamedBoolean(L"calling",false)};
  };
  require(services.bind(service_context(),GetTickCount64(),888,synthetic_root),"unified synthetic service bind");
  auto service_update=[&](){require(services.update(service_context(),GetTickCount64()),"unified synthetic context update");};
  // Only test harness explicitly arms an exact owner permit and separately
  // marks synthetic consent. No WebMessage fields may construct a Gesture.
  auto sg=[&](sd::Intent intent){return sd::Gesture{service_context(),++service_serial,intent,true};};
  auto process_one=[&](){
   auto request=local_bridge.pop(local_source());if(!request)return false;service_update();
   IJsonValue answer=dotty_local::result(false,L"Not available in synthetic fixture");
   switch(request->op){
    case LocalOp::state:answer=panel.snapshot();break;
    case LocalOp::panel:{
     auto name=field(request->args,L"name",16);
     if(name==L"history"){
      if(local_bridge.take(local_source(),Permit::history,GetTickCount64())){
       auto stamp=panel.begin_history(request->id);require(bool(stamp),"approved history scope absent");run({Op::history});auto h=coordinator.last_history();require(bool(h)&&panel.set_history(*h,*stamp),"coordinator history absent or stale");panel.set_panel(name);answer=dotty_local::result(true,L"History");
      }
     }else{panel.set_panel(name);answer=dotty_local::result(true,L"Panel");}
     break;
    }
    case LocalOp::choice:{
     auto const& current=coordinator.last_status();auto card_id=field(request->args,L"id",512),label=field(request->args,L"label",160);
     bool allowed=local_bridge.take(local_source(),Permit::choice,GetTickCount64())&&current&&current->card&&current->card->id==card_id&&
                (panel.panel()==L"chat"||panel.panel()==L"reply"||panel.panel()==L"peek");
     if(allowed){Action action{Op::choice,true};action.label=label;run(action);run({Op::status});sync_panel();}
     answer=JsonValue::CreateBooleanValue(allowed);break;
    }
    case LocalOp::send:{
     if(local_bridge.take(local_source(),Permit::send,GetTickCount64())&&(panel.panel()==L"chat"||panel.panel()==L"reply")){
      Action action{Op::send,true};action.text=field(request->args,L"text",8000);auto sent=send_from(run(action));
      require(sent&&sent->confirmed,"local synthetic send not confirmed");run({Op::status});sync_panel();answer=dotty_local::result(true,L"Sent",true);
     }break;
    }
    case LocalOp::save:{
     if(panel.panel()==L"settings"&&local_bridge.take(local_source(),Permit::save,GetTickCount64())&&panel.save_cosmetic(request->args.GetNamedObject(L"prefs")))answer=panel.snapshot();
     break;
    }
        case LocalOp::brain_state:
     if(panel.panel()==L"brain")answer=panel.brain(presets);
     break;
    case LocalOp::brain_save:
     answer=dotty_local::result(false,panel.localized(L"Saving Brain instructions is disabled in this fixture. Nothing was saved.",L"Das Speichern von Gehirn-Anweisungen ist im Test deaktiviert. Nichts wurde gespeichert."));
     break;
    case LocalOp::brain_share:
     answer=dotty_local::result(false,panel.localized(L"Sharing instructions is disabled in this fixture. Nothing was sent.",L"Das Teilen von Anweisungen ist im Test deaktiviert. Nichts wurde gesendet."));
     break;
    case LocalOp::project_folder:{
     bool ready=false;
     if(panel.panel()==L"coding"&&local_bridge.take(local_source(),Permit::project,GetTickCount64())){
      auto p=services.begin_project(sg(sd::Intent::begin_project),GetTickCount64(),service_serial+200,service_serial+400);
      if(p){auto explicit_accept=fixture_project_accept;fixture_project_accept=false;auto r=services.approve_project(sg(sd::Intent::approve_project),GetTickCount64(),*p,explicit_accept,synthetic_root);
       ready=r.outcome==sd::Outcome::policy_ready_no_io;if(ready)project_policy_count++;}
     }
     if(ready)answer=JsonValue::CreateStringValue(panel.fixture_project());
     else answer=dotty_local::result(false,panel.localized(L"No real folder access in this read-only fixture.",L"Kein echter Ordnerzugriff in diesem Nur-Lese-Test."));
     break;
    }
    case LocalOp::local_check:case LocalOp::cancel_local:
     answer=dotty_local::result(false,panel.localized(L"Local check, diff, undo and commands are disabled. No files accessed.",L"Lokale Prüfung, Diff, Rückgängig und Befehle sind deaktiviert. Keine Dateien geöffnet."));
     break;
    case LocalOp::coding_send:
     answer=dotty_local::result(false,panel.localized(L"Coding and Work / Codex are disabled in this fixture. Nothing was sent or executed.",L"Coding und Work / Codex sind im Test deaktiviert. Nichts wurde gesendet oder ausgeführt."));
     break;
    case LocalOp::vision:
     if(local_bridge.take(local_source(),Permit::vision,GetTickCount64()))vision_requested=true;
     answer=dotty_local::result(false,panel.localized(L"Vision sources are disabled in this fixture. No screen data read or captured.",L"Bildschirmquellen sind im Test deaktiviert. Keine Bildschirmdaten gelesen oder aufgenommen."));
     break;
    case LocalOp::voices:answer=JsonArray();break;
    case LocalOp::voice:{
     if(local_bridge.take(local_source(),Permit::call,GetTickCount64())&&fixture_call_test){
      fixture_call_test=false;auto start=services.begin_call(sg(sd::Intent::begin_call),GetTickCount64(),0);
      require(start.second&&start.first.outcome==sd::Outcome::call_lease_fixture,"unified call lease policy");auto l=*start.second;
      require(services.call_permission(l,GetTickCount64(),999,1).outcome==sd::Outcome::permission_prompt_fixture,"unified call prompt policy");
      require(services.approve_call(sg(sd::Intent::approve_call),GetTickCount64(),l,999,false,1).outcome==sd::Outcome::denied,"unified synthetic call denial");call_policy_count++;
     }
     answer=dotty_local::result(false,panel.localized(L"Voice and audio are disabled in this fixture. No device or account accessed.",L"Stimme und Audio sind im Test deaktiviert. Kein Gerät oder Konto verwendet."));break;
    }
    case LocalOp::voice_settings:case LocalOp::sample_voice:case LocalOp::auto_read:case LocalOp::read_aloud:
     answer=dotty_local::result(false,panel.localized(L"Voice and audio are disabled in this fixture. No device or account accessed.",L"Stimme und Audio sind im Test deaktiviert. Kein Gerät oder Konto verwendet."));break;
    case LocalOp::dictate:{
     bool allow=false,stale=false;const wstring fixture_text=L"[SYNTHETISCHER DIKTAT-TEST]";
     if(local_bridge.take(local_source(),Permit::dictate,GetTickCount64())&&fixture_dictation_accept){
      fixture_dictation_accept=false;auto start=services.begin_dictation(sg(sd::Intent::begin_dictation),GetTickCount64(),0);
      require(start.second&&start.first.outcome==sd::Outcome::permission_prompt_fixture,"unified dictation prompt");auto l=*start.second;
      require(services.approve_dictation(sg(sd::Intent::approve_dictation),GetTickCount64(),l,true,0).outcome==sd::Outcome::prepare_adapter_fixture,"unified dictation preparation");
      require(services.dictation_armed(l,GetTickCount64(),1).outcome==sd::Outcome::wait_os_fixture,"unified WAIT_OS");
      require(services.dictation_armed(l,GetTickCount64(),2).outcome==sd::Outcome::start_adapter_fixture,"unified synthetic START");
      require(services.dictation_listening(l,GetTickCount64(),2).outcome==sd::Outcome::listening_fixture,"unified synthetic LISTEN");
      require(services.dictation_result(l,GetTickCount64(),2,fixture_text.size()).outcome==sd::Outcome::hold_fixture,"unified synthetic HOLD");
      if(fixture_dictation_stale){fixture_dictation_stale=false;focus_epoch++;service_update();stale=true;}
      auto result=services.dictation_closed(l,GetTickCount64(),2);allow=!stale&&result.outcome==sd::Outcome::draft_ready_no_send&&result.draft_units==fixture_text.size();
      require(allow||stale&&result.outcome==sd::Outcome::closed_fixture,"unified terminal close policy");dictation_policy_count++;
     }
     JsonObject r;r.Insert(L"ok",JsonValue::CreateBooleanValue(allow));
     if(allow)r.Insert(L"text",JsonValue::CreateStringValue(fixture_text));
     else {r.Insert(L"reason",JsonValue::CreateStringValue(stale?L"changed":L"engine"));r.Insert(L"message",JsonValue::CreateStringValue(panel.localized(L"Dictation disabled; no microphone opened.",L"Diktat deaktiviert; kein Mikrofon geöffnet.")));}
     answer=r;break;
    }
    case LocalOp::reply_image:{
     answer=JsonValue::CreateNullValue();
     if(images.begin(local_bridge,local_source(),panel,*request,GetTickCount64(),allow_image_read)){
      Stamp stamp{};Action data{Op::image_data,true};data.row=panel.current_image();
      run(data,[&](Stamp value){stamp=value;return images.bind_remote(request->id,stamp);});image_reads++;
      if(stale_image_read){stale_image_read=false;require(execute(web.Get(),L"document.querySelector('main.thread-pane article.message-row:last-child .message-text').textContent='Superseded fixture image'").hr==S_OK,"supersede fixture image");run({Op::status});sync_panel();push();}
      auto const& preview=coordinator.last_preview();answer=images.complete(local_bridge,local_source(),panel,*request,stamp,preview?&*preview:nullptr);
     }else image_denials++;
     break;
    }
    case LocalOp::official:break; // fixture never opens a real original UI
   }
   require(local_bridge.matches(local_source()),"local response source changed");
   require(SUCCEEDED(local_web->PostWebMessageAsJson(local_bridge.response(*request,answer).c_str())),"local response publish");
   if(request->op!=LocalOp::state)push();return true;
  };
  auto wait_ui=[&](std::function<bool()> done){
   return wait_for([&]{while(process_one()){}return done();},10000);
  };
  require(wait_ui([&]{return local_exec(L"document.body.dataset.panel==='chat'&&document.querySelectorAll('#chat-languages button').length===2").raw==L"true";}),"exact local avatar chat/card did not initialise");
  // Unknown op/other owner attempts cannot reach coordinator.
  auto invalid=local_denied;
  local_exec(L"chrome.webview.postMessage(JSON.stringify({v:1,owner:'not-the-owner',generation:1,id:100,op:'send',args:{text:'no',mode:'chat'}}))");
  require(wait_ui([&]{return local_denied>invalid;}),"forged owner message not rejected");
  require(execute(web.Get(),L"window.__fixtureSends").raw==L"0","forged owner caused remote action");
  // Negative local frame test: same exact local URL but a separate child
  // execution context must never get the top-frame facade or handler.
  std::map<uint64_t,wstring> local_contexts;ComPtr<ICoreWebView2DevToolsProtocolEventReceiver> local_ctx_rx;EventRegistrationToken lctx{};
  require(SUCCEEDED(local_web->GetDevToolsProtocolEventReceiver(L"Runtime.executionContextCreated",local_ctx_rx.GetAddressOf())),"local context receiver");
  auto local_ctx_event=Callback<ICoreWebView2DevToolsProtocolEventReceivedEventHandler>([&](ICoreWebView2*,ICoreWebView2DevToolsProtocolEventReceivedEventArgs* e)->HRESULT{
   LPWSTR p=nullptr;if(FAILED(e->get_ParameterObjectAsJson(&p))||!p)return S_OK;wstring raw(p);CoTaskMemFree(p);
   try{if(raw.size()>65536)return S_OK;auto c=JsonObject::Parse(hstring(raw)).GetNamedObject(L"context");auto aux=c.GetNamedObject(L"auxData");auto n=c.GetNamedNumber(L"id");
    if(aux.GetNamedBoolean(L"isDefault",false)&&n>0&&n<=0xffffffff&&std::floor(n)==n)local_contexts[uint64_t(n)]=field(aux,L"frameId",128);
   }catch(...){}return S_OK;
  });
  require(SUCCEEDED(local_ctx_rx->add_DevToolsProtocolEventReceived(local_ctx_event.Get(),&lctx))&&SUCCEEDED(cdp(local_web.Get(),L"Runtime.enable").hr)&&SUCCEEDED(cdp(local_web.Get(),L"Page.enable").hr),"local context mapping");
  auto local_main_tree=cdp(local_web.Get(),L"Page.getFrameTree");require(SUCCEEDED(local_main_tree.hr),"local main frame tree");
  auto local_main_frame=field(JsonObject::Parse(hstring(local_main_tree.raw)).GetNamedObject(L"frameTree").GetNamedObject(L"frame"),L"id",128);
  local_exec(L"(()=>{const f=document.createElement('iframe');f.hidden=true;f.id='fixture-local-child';f.src='avatar.html';document.body.append(f);return true})()");
  uint64_t local_child_ctx=0;wstring local_child_frame;
  require(wait_ui([&]{for(auto const& [ctx,frame]:local_contexts)if(frame!=local_main_frame){local_child_ctx=ctx;local_child_frame=frame;return true;}return false;}),"local child context");
  auto local_tree=cdp(local_web.Get(),L"Page.getFrameTree");require(SUCCEEDED(local_tree.hr),"local child tree");
  auto local_child=JsonObject::Parse(hstring(local_tree.raw)).GetNamedObject(L"frameTree").GetNamedArray(L"childFrames");
  require(local_child.Size()==1,"unexpected local child frame count");
  auto child_frame_info=local_child.GetAt(0).GetObject().GetNamedObject(L"frame");
  require(field(child_frame_info,L"id",128)==local_child_frame&&field(child_frame_info,L"url",128)==LocalOrigin,"local child source not exact fixture");
  auto eval_child=[&](wstring const& expression){wstring params=L"{\"expression\":"+quote(expression)+L",\"contextId\":"+std::to_wstring(local_child_ctx)+L",\"returnByValue\":true}";return cdp(local_web.Get(),L"Runtime.evaluate",params.c_str());};
  auto child_facade=eval_child(L"typeof window.dotty==='undefined'");require(SUCCEEDED(child_facade.hr)&&JsonObject::Parse(hstring(child_facade.raw)).GetNamedObject(L"result").GetNamedBoolean(L"value",false),"child received top-level facade");
  unsigned before_child_denied=local_denied;
  wstring child_wire=L"{\"v\":1,\"owner\":"+quote(local_owner)+L",\"generation\":1,\"id\":4294967294,\"op\":\"send\",\"args\":{\"text\":\"child must not send\",\"mode\":\"chat\"}}";
  auto child_post=eval_child(L"chrome.webview.postMessage("+quote(child_wire)+L");true");
  require(SUCCEEDED(child_post.hr)&&JsonObject::Parse(hstring(child_post.raw)).GetNamedObject(L"result").GetNamedBoolean(L"value",false),"local child cannot attempt negative message");
  auto settle=GetTickCount64()+400;
  require(wait_for([&]{while(process_one()){}return GetTickCount64()>=settle;},1000),"child negative settle");
  require(local_denied==before_child_denied&&local_bridge.queued()==0&&execute(web.Get(),L"window.__fixtureSends").raw==L"0","child message reached top-level handler");
  wstring child_image_wire=L"{\"v\":1,\"owner\":"+quote(local_owner)+L",\"generation\":1,\"id\":4294967294,\"op\":\"reply_image\",\"args\":{\"capture\":false}}";
  require(SUCCEEDED(eval_child(L"chrome.webview.postMessage("+quote(child_image_wire)+L");true").hr),"child image attempt");
  settle=GetTickCount64()+400;require(wait_for([&]{while(process_one()){}return GetTickCount64()>=settle;},1000),"child image negative settle");
  require(local_denied==before_child_denied&&local_bridge.queued()==0&&image_reads==0,"child image reached host");
  local_exec(L"document.querySelector('#fixture-local-child').remove()");
  // Only test harness arms trusted owner permit; no method in JS facade can arm it.
  require(local_bridge.arm(local_source(),Permit::choice,GetTickCount64(),true),"choice owner permit");
  require(local_exec(L"(()=>{[...document.querySelectorAll('#chat-languages button')].find(x=>x.textContent==='Blue').click();return true})()").raw==L"true","exact local card click");
  require(wait_ui([&]{return execute(web.Get(),L"window.__fixtureChoices").raw==L"1";}),"local choice did not reach coordinator");
  Action obs{Op::observe};obs.nonce=observer_nonce;auto o=JsonObject::Parse(hstring(run(obs)));require(o.GetNamedBoolean(L"ok",false),"observer install");
  require(coordinator.bind_observer_context(mapped_source(),main_context,true),"coordinator observer context");
  require(SUCCEEDED(execute(web.Get(),L"document.querySelector('[data-message-id=answer-1] .message-text').textContent='Synthetic streaming answer'").hr),"fixture mutation");
  require(wait_for([&]{return accepted_signals>=1;},5000),"real top-frame observer signal missing");
  auto before=accepted_signals;
  execute(web.Get(),L"console.debug('[DOTTY_EVENT:fixture_observer_aabbccddeeff] extra')");
  require(wait_for([&]{return rejected_signals>=1;},3000)&&accepted_signals==before,"spoofed marker accepted");
  // Nested synthetic about:blank frame: discover its separate default context
  // and verify Page.getFrameTree says it is the local child before CDP evaluate.
  // This is a fixture-only synthetic signal generator, NOT production code.
  const unsigned rejected_before_frame=rejected_signals;
  auto frame_emit=execute(web.Get(),L"(()=>{const f=document.createElement('iframe');f.hidden=true;f.src='about:blank';document.body.append(f);return true})()");
  require(SUCCEEDED(frame_emit.hr)&&frame_emit.raw==L"true","synthetic subframe request");
  uint64_t child_context=0;wstring child_frame;
  require(wait_for([&]{for(auto const& [context,frame]:default_contexts)if(frame!=main_frame){child_context=context;child_frame=frame;return true;}return false;},5000),"local child default context missing");
  auto tree=cdp(web.Get(),L"Page.getFrameTree");require(SUCCEEDED(tree.hr),"child frame tree failed");
  auto children=JsonObject::Parse(hstring(tree.raw)).GetNamedObject(L"frameTree").GetNamedArray(L"childFrames");
  require(children.Size()==1,"unexpected child frame count");
  auto cf=children.GetAt(0).GetObject().GetNamedObject(L"frame");
  require(field(cf,L"id",128)==child_frame&&field(cf,L"url",128)==L"about:blank"&&child_context!=main_context,"nonlocal child context");
  wstring params=L"{\"expression\":\"console.debug('[DOTTY_EVENT:fixture_observer_aabbccddeeff]')\",\"contextId\":"+std::to_wstring(child_context)+L",\"returnByValue\":true}";
  auto child=cdp(web.Get(),L"Runtime.evaluate",params.c_str());require(SUCCEEDED(child.hr),"child synthetic event failed");
  require(wait_for([&]{return rejected_signals>rejected_before_frame;},5000)&&accepted_signals==before,"exact subframe marker not rejected");
  run({Op::status});const auto status2=coordinator.last_status();require(status2&&status2->assistant_text==L"Synthetic streaming answer","observer reread failed");
  sync_panel();push();
  require(local_bridge.arm(local_source(),Permit::send,GetTickCount64(),true),"send owner permit");
  require(local_exec(L"(()=>{const t=document.querySelector('#chat-input');t.value='fixture only';t.dispatchEvent(new Event('input',{bubbles:true}));document.querySelector('#chat-form').requestSubmit();return true})()").raw==L"true","exact avatar mini send click");
  require(wait_ui([&]{return execute(web.Get(),L"window.__fixtureSends").raw==L"1"&&local_exec(L"document.querySelector('#chat-input').value===''").raw==L"true";}),"local mini chat send not confirmed once/cleared");
  require(local_bridge.arm(local_source(),Permit::history,GetTickCount64(),true),"history permit");
  local_exec(L"document.querySelector('#chat-history').click()");
  require(wait_ui([&]{return local_exec(L"document.body.dataset.panel==='history'&&document.querySelector('#history-messages').innerText.includes('fixture only')").raw==L"true";}),"exact local history not rendered");
  auto history=coordinator.last_history();require(history&&history->messages.size()==3&&history->messages.back().text=="fixture only","coordinator history fixture mismatch");
  local_exec(L"document.querySelector('#history-back').click()");
  require(wait_ui([&]{return local_exec(L"document.body.dataset.panel==='chat'").raw==L"true";}),"history back");
  local_exec(L"document.querySelector('#settings-btn').click()");
  require(wait_ui([&]{return local_exec(L"document.body.dataset.panel==='settings'").raw==L"true";}),"settings panel not rendered");
  require(local_bridge.arm(local_source(),Permit::save,GetTickCount64(),true),"settings owner permit");
  local_exec(L"(()=>{const f=document.querySelector('#settings-form');f.elements.theme.value='mint';f.requestSubmit();return true})()");
  require(wait_ui([&]{return local_exec(L"document.body.dataset.theme==='mint'&&document.body.dataset.panel==='none'").raw==L"true";}),"exact cosmetic settings save not applied");
  require(panel.snapshot().GetNamedObject(L"preferences").GetNamedString(L"theme")==L"mint","native cosmetic value absent");
  // Exact original Brain controls: source-defined EN presets, local edits,
  // explicit save/share denial (no pretend saved draft or remote send).
  local_exec(L"document.querySelector('#brain-btn').click()");
  if(!wait_ui([&]{return local_exec(L"document.body.dataset.panel==='brain'&&document.querySelector('#brain-preset').options.length===9").raw==L"true";})){
    auto debug=local_exec(L"JSON.stringify({panel:document.body.dataset.panel,opts:[...document.querySelector('#brain-preset').options].map(o=>o.textContent),feedback:document.querySelector('#brain-feedback').textContent,lang:document.documentElement.lang})");
    std::cerr<<"Synthetic Brain diagnostic "<<to_string(hstring(debug.raw))<<" localDenied "<<local_denied<<" hostPanel "<<to_string(hstring(panel.panel()))<<"\n";
    throw std::runtime_error("English Brain presets missing");
  }
  local_exec(L"(()=>{const p=document.querySelector('#brain-preset');p.value='hal';p.dispatchEvent(new Event('change'));return true})()");
  require(local_exec(L"document.querySelector('#brain-text').value.includes('British English')").raw==L"true","original preset editor");
  local_exec(L"document.querySelector('#brain-save').click()");
  require(wait_ui([&]{return local_exec(L"document.querySelector('#brain-feedback').textContent.includes('Nothing was saved')").raw==L"true";}),"Brain save denied not visible");
  local_exec(L"document.querySelector('#brain-share').click()");
  require(wait_ui([&]{return local_exec(L"document.querySelector('#brain-feedback').textContent.includes('Nothing was sent')").raw==L"true";}),"Brain share denied not visible");
  // Coding exposes only an expressly labelled synthetic read-only project.
  local_exec(L"document.querySelector('#code-btn').click()");
  require(wait_ui([&]{return local_exec(L"document.body.dataset.panel==='coding'").raw==L"true";}),"Coding panel");
  require(local_bridge.arm(local_source(),Permit::project,GetTickCount64(),true),"project cancel owner permit");
  local_exec(L"document.querySelector('#choose-folder').click()");
  require(wait_ui([&]{return project_policy_count==0&&local_exec(L"document.querySelector('#coding-feedback').textContent.includes('No real folder access')").raw==L"true";}),"fixture picker refusal not visible");
  fixture_project_accept=true;
  require(local_bridge.arm(local_source(),Permit::project,GetTickCount64(),true),"project owner permit");
  local_exec(L"document.querySelector('#choose-folder').click()");
  require(wait_ui([&]{return local_exec(L"document.querySelector('#folder-label').textContent.includes('read-only; no filesystem')").raw==L"true";}),"synthetic project not labelled");require(project_policy_count==1,"unified picker policy not exercised exactly once");
  local_exec(L"document.querySelector('#local-check').click()");
  require(wait_ui([&]{return local_exec(L"document.querySelector('#coding-feedback').textContent.includes('No files accessed')").raw==L"true";}),"local check denial not visible");
  local_exec(L"(()=>{const t=document.querySelector('#code-input');t.value='synthetic task only';t.dispatchEvent(new Event('input',{bubbles:true}));document.querySelector('#code-form').requestSubmit();return true})()");
  require(wait_ui([&]{return local_exec(L"document.querySelector('#coding-feedback').textContent.includes('Nothing was sent or executed')").raw==L"true";}),"coding task denial not visible");
  local_exec(L"(()=>{document.querySelector('#coding-work-mode').checked=true;document.querySelector('#code-form').requestSubmit();return true})()");
  require(wait_ui([&]{return local_exec(L"document.querySelector('#coding-feedback').textContent.includes('Nothing was sent or executed')").raw==L"true";}),"Work/Codex denial not visible");
  require(execute(web.Get(),L"window.__fixtureSends").raw==L"1","Brain/coding caused unrequested remote send");
  // Real original Settings locale changes only synthetic cosmetic state.
  local_exec(L"document.querySelector('#settings-btn').click()");
  require(wait_ui([&]{return local_exec(L"document.body.dataset.panel==='settings'").raw==L"true";}),"second settings panel");
  require(local_bridge.arm(local_source(),Permit::save,GetTickCount64(),true),"language owner permit");
  local_exec(L"(()=>{const f=document.querySelector('#settings-form');f.elements.language.value='de';f.requestSubmit();return true})()");
  require(wait_ui([&]{return local_exec(L"document.documentElement.lang==='de'&&document.body.dataset.panel==='none'").raw==L"true";}),"German UI locale save");
  local_exec(L"document.querySelector('#brain-btn').click()");
  require(wait_ui([&]{return local_exec(L"document.body.dataset.panel==='brain'&&document.querySelector('#brain-preset').options.length===9&&document.documentElement.lang==='de'").raw==L"true";}),"German Brain presets missing");
  local_exec(L"(()=>{const p=document.querySelector('#brain-preset');p.value='hal';p.dispatchEvent(new Event('change'));document.querySelector('#brain-save').click();return true})()");
  require(wait_ui([&]{return local_exec(L"document.querySelector('#brain-feedback').textContent.includes('Nichts wurde gespeichert')").raw==L"true";}),"German Brain denial missing");
  local_exec(L"document.querySelector('#code-btn').click()");
  require(wait_ui([&]{return local_exec(L"document.body.dataset.panel==='coding'&&document.querySelector('#folder-label').textContent.includes('kein Dateizugriff')").raw==L"true";}),"German synthetic project label");
  local_exec(L"document.querySelector('#local-check').click()");
  require(wait_ui([&]{return local_exec(L"document.querySelector('#coding-feedback').textContent.includes('Keine Dateien geöffnet')").raw==L"true";}),"German local-check denial");
  local_exec(L"document.querySelector('#write-btn').click()");
  require(wait_ui([&]{return local_exec(L"document.body.dataset.panel==='chat'").raw==L"true";}),"German chat panel");
  local_exec(L"(()=>{const t=document.querySelector('#chat-input');t.value='local draft';t.dispatchEvent(new Event('input',{bubbles:true}));document.querySelector('#chat-dictate').click();return true})()");
  require(wait_ui([&]{return local_exec(L"!document.querySelector('#chat-dictate').hasAttribute('aria-busy')&&document.querySelector('#chat-input').value==='local draft'&&document.querySelector('#chat-feedback').textContent.length>0").raw==L"true";}),"dictation denial changed draft or no feedback");
  require(dictation_policy_count==0,"untrusted dictate reached synthetic service");
  // No real microphone or OS prompt: fixture-only explicit permit/consent,
  // fixed marked transcript, original renderer inserts only after exact close.
  focus_epoch++;fixture_dictation_accept=true;
  require(local_bridge.arm(local_source(),Permit::dictate,GetTickCount64(),true),"dictation trusted permit");
  local_exec(L"(()=>{const t=document.querySelector('#chat-input');t.setSelectionRange(t.value.length,t.value.length);document.querySelector('#chat-dictate').click();return true})()");
  require(wait_ui([&]{return dictation_policy_count==1&&local_exec(L"!document.querySelector('#chat-dictate').hasAttribute('aria-busy')&&document.querySelector('#chat-input').value==='local draft [SYNTHETISCHER DIKTAT-TEST]'").raw==L"true";}),"synthetic terminal-close transcript not inserted exactly once");
  focus_epoch++;fixture_dictation_accept=true;fixture_dictation_stale=true;
  require(local_bridge.arm(local_source(),Permit::dictate,GetTickCount64(),true),"stale dictate trusted permit");
  local_exec(L"document.querySelector('#chat-dictate').click()");
  require(wait_ui([&]{return dictation_policy_count==2&&local_exec(L"!document.querySelector('#chat-dictate').hasAttribute('aria-busy')&&document.querySelector('#chat-input').value==='local draft [SYNTHETISCHER DIKTAT-TEST]'&&document.querySelector('#chat-feedback').textContent.length>0").raw==L"true";}),"stale dictate altered original draft");
  fixture_call_test=true;require(local_bridge.arm(local_source(),Permit::call,GetTickCount64(),true),"call synthetic trusted permit");
  local_exec(L"document.querySelector('#voice-btn').click()");
  require(wait_ui([&]{return local_exec(L"document.querySelector('#chat-feedback').textContent.includes('Kein Gerät oder Konto')").raw==L"true";}),"voice denial not visible");require(call_policy_count==1,"call consent test absent");
  require(local_bridge.arm(local_source(),Permit::vision,GetTickCount64(),true),"Vision owner permit");
  local_exec(L"document.querySelector('#vision-btn').click()");
  require(wait_ui([&]{return vision_requested&&local_exec(L"document.querySelector('#chat-feedback').textContent.includes('Keine Bildschirmdaten')").raw==L"true";}),"Vision denial not visible");
  require(execute(web.Get(),L"window.__fixtureSends").raw==L"1","unsupported controls sent remote message");
  // Add only a known synthetic PNG to the remote fixture, never a real session.
  unsigned synthetic_image_number=0;
  auto set_image=[&](wstring_view text){
   auto row=L"fixture-image-"+std::to_wstring(++synthetic_image_number);
   auto code=L"(()=>{const a=document.createElement('article');a.className='message-row';a.dataset.messageId="+quote(row)+L";a.append(document.createElement('div'));a.firstChild.className='message-text';document.querySelector('main.thread-pane').append(a);const t=a.firstChild;t.textContent="+quote(text)+L";const i=document.createElement('img');i.src="+quote(png_url)+L";t.append(i);return true})()";
   require(execute(web.Get(),code).raw==L"true","synthetic image DOM insertion");
   require(wait_for([&]{return execute(web.Get(),L"(()=>{const i=document.querySelector('main.thread-pane article.message-row:last-child img');return !!i&&i.complete&&i.naturalWidth===240&&i.naturalHeight===160})()").raw==L"true";},5000),"remote synthetic image failed to load");
   run({Op::status});sync_panel();require(panel.remote_generation()!=0,"remote image generation");
  };
  // First request is authorized by the explicit fixture test harness, not JS.
  allow_image_read=true;set_image(L"Synthetic reply image");panel.set_panel(L"reply");push();
  require(panel.current_image()==L"fixture-image-1","no current image");
  require(wait_ui([&]{return local_exec(L"(()=>{const box=document.querySelector('#reply-media'),i=box.querySelector('img'),r=i.getBoundingClientRect();return !box.hidden&&!i.hidden&&i.complete&&i.naturalWidth===240&&i.naturalHeight===160&&i.alt==='Antwortbild'&&getComputedStyle(i).display==='block'&&getComputedStyle(i).maxHeight==='120px'&&r.width>0&&r.height>0&&r.height<=120&&Math.abs(r.width/r.height-1.5)<.05})()").raw==L"true";}),"actual original image geometry or natural size failed");
  require(image_reads==1,"image automatically requested more than once");
  require(local_exec(L"(()=>{document.querySelector('#reply-media button').click();return document.querySelector('#png-view').open&&document.querySelector('#png-image').src===document.querySelector('#reply-media img').src})()").raw==L"true","same validated image modal");
  local_exec(L"document.querySelector('#png-close').click()");
  require(wait_ui([&]{return local_exec(L"!document.querySelector('#png-view').open").raw==L"true";}),"modal did not close");
  // Native stale response: status changes before completion; actual renderer must
  // remove old URL and no delayed result may restore it.
  stale_image_read=true;set_image(L"Changed synthetic reply");push();
  require(wait_ui([&]{return image_reads==2&&!stale_image_read&&local_exec(L"document.querySelector('#reply-media').hidden&&!document.querySelector('#reply-media img').hasAttribute('src')").raw==L"true";}),"stale native result was displayed");
  auto denied_before=local_denied;local_exec(L"chrome.webview.postMessage(JSON.stringify({v:1,owner:'not-the-owner',generation:1,id:100,op:'reply_image',args:{capture:false}}))");
  require(wait_ui([&]{return local_denied>denied_before;}),"wrong image owner accepted");
  // Automatic read denied and explicit capture-like UI action has no native
  // Permit::reply_capture. Denial is null and original UI offers full chat.
  allow_image_read=false;set_image(L"Denied synthetic reply");push();
  require(wait_ui([&]{return image_denials>=1&&local_exec(L"!document.querySelector('#reply-media button').disabled&&!document.querySelector('#reply-media').hidden&&!document.querySelector('#reply-media img').hasAttribute('src')").raw==L"true";}),"unauthorized automatic image read did not fail closed");
  allow_image_read=true;local_exec(L"document.querySelector('#reply-media button').click()");
  require(wait_ui([&]{return image_denials>=2&&local_exec(L"!document.querySelector('#reply-media button').disabled&&!document.querySelector('#reply-media img').hasAttribute('src')").raw==L"true";}),"unpermitted explicit capture did not fail closed");
  require(image_reads==2,"denied capture caused remote read");
  require(services.close(GetTickCount64()),"unified synthetic service close");
  // NavigateToString reload is a real same-source navigation. Existing generation
  // is invalid even though WebView2 source remains about:blank.
  auto stale_plan=coordinator.begin({Op::status},mapped_source(),GetTickCount64());require(bool(stale_plan.command),"stale plan");auto stale_command=*stale_plan.command;auto stale=stale_command.stamp;auto pending=begin_script(stale_command.request,stale,stale_command.command_nonce);require(coordinator.dispatch(stale,mapped_source())&&pending&&execute(web.Get(),fixture_wrap(*pending)).raw==L"true","stale fixture arm");
  nav_complete=false;fixture_nav_pending=true;require(SUCCEEDED(web->NavigateToString(html))&&wait_for([&]{return nav_complete;})&&nav_success,"same-source reload");
  require(coordinator.navigation_complete(mapped_source())&&coordinator.snapshot().generation>stale.generation&&coordinator.complete(stale,mapped_source(),L"null",GetTickCount64())==Finish::ignored&&!coordinator.snapshot().observer_installed,"stale generation not invalidated");
  auto old=poll_script(stale,command_nonce);require(old&&!JsonObject::Parse(hstring(execute(web.Get(),*old).raw)).GetNamedBoolean(L"done",false),"stale slot survived navigation");
  require(!IsWindowVisible(hwnd)&&!IsWindowVisible(local_hwnd)&&SUCCEEDED(controller->get_IsVisible(&shown))&&!shown&&!fixture_focused&&!own_focus(GetForegroundWindow()),"fixture became visible/focused");require(SUCCEEDED(local_ctl->get_IsVisible(&shown))&&!shown,"local panel controller visible");
  // Same-source reload invalidated typed status. Sleep must first protect
  // unknown state, then may close only after the actual official-shaped reread.
  require(shell.event(Intent::sleep,{true,true})==Effect::review_required,"unverified sleep allowed");
  run({Op::status});
  require(shell.event(Intent::sleep,{true,true,false,true})==Effect::review_required,"local draft allowed sleep");
  require(shell.event(Intent::sleep,{true,true})==Effect::close_controller,"verified idle sleep denied");
  controller->Close();require(shell.controller_lost(1,false)&&shell.snapshot().state==State::dormant,"lazy controller release");
  std::cout<<"Integrated exact local avatar WebView fixture passed: distinct local/remote environments, immutable owner boundary, real avatar choice/send/history/cosmetic settings and bilingual Brain/Coding/Vision controls, unified synthetic picker/dictation/call policy and actual bounded PNG UI via coordinator, observer/reload and guarded sleep release. Source about:blank; production route denied. Top-frame signals "<<accepted_signals<<", rejected "<<rejected_signals<<", navigations "<<navigations<<", blocked resource/nav "<<denied<<", local blocked "<<local_blocked<<", local denied "<<local_denied<<", unrelated foreground changed "<<(GetForegroundWindow()!=foreground)<<", unrelated foreground events "<<other_foreground_events.load()<<".\n";
  local_bridge.invalidate();local_ctl->Close();local_web.Reset();local_ctl.Reset();local_env.Reset();DestroyWindow(local_hwnd);web.Reset();controller.Reset();env.Reset();if(focus_hook)UnhookWinEvent(focus_hook);DestroyWindow(hwnd);return 0;
 }catch(std::exception const& e){
  std::cerr<<"Hidden runtime gate incomplete: "<<e.what()<<"; navigation scheme "<<to_string(hstring(nav_scheme))<<"; completed "<<nav_complete<<"; success "<<nav_success<<"; source-about-blank "<<(web&&source(web.Get())==L"about:blank")<<"; generation "<<generation<<"; blocked "<<denied<<"\n";
 }catch(...){std::cerr<<"Hidden runtime gate incomplete: native error\n";}
 if(local_ctl)local_ctl->Close();local_web.Reset();local_ctl.Reset();local_env.Reset();if(local_hwnd)DestroyWindow(local_hwnd);if(controller)controller->Close();web.Reset();controller.Reset();env.Reset();if(focus_hook)UnhookWinEvent(focus_hook);if(hwnd)DestroyWindow(hwnd);return 1;
}
