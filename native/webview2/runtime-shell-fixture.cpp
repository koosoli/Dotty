#define _WIN32_WINNT 0x0A00
#include "shell.cpp"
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
using std::wstring;
static const wstring fixture_id=L"0123456789abcdef~abcdef01234567";
static const wstring canonical=L"https://chatgpt.com/dots/"+fixture_id;
static const wstring observer_nonce=L"fixture_observer_aabbccddeeff";
static const wstring command_nonce=L"fixture_command_aabbccddeeff";
static HWND fixture_window=nullptr;
static std::atomic<bool> fixture_focused=false;
static std::atomic<unsigned> other_foreground_events=0;
static bool own_focus(HWND w){return w&&fixture_window&&(w==fixture_window||IsChild(fixture_window,w)||GetAncestor(w,GA_ROOT)==fixture_window);}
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
 HWND hwnd=nullptr;HWINEVENTHOOK focus_hook=nullptr;ComPtr<ICoreWebView2Environment> env;ComPtr<ICoreWebView2Controller> controller;ComPtr<ICoreWebView2> web;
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
  auto run=[&](Action const& action)->wstring{
    require(source(web.Get())==L"about:blank"&&!IsWindowVisible(hwnd),"fixture source/visibility changed");
    auto plan=coordinator.begin(action,mapped_source(),GetTickCount64());
    require(plan.decision==Disposition::execute&&plan.command,"coordinator refused valid fixture command");
    auto command=*plan.command;auto stamp=command.stamp;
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
  Action choice{Op::choice,true};choice.label=L"Blue";
  require(run(choice)==L"true"&&execute(web.Get(),L"window.__fixtureChoices").raw==L"1","original choice click missing");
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
  Action send{Op::send,true};send.text=L"fixture only";
  auto sent=send_from(run(send));require(sent&&sent->confirmed&&sent->submitted&&execute(web.Get(),L"window.__fixtureSends").raw==L"1","native send fixture not confirmed once");
  run({Op::status});run({Op::history});auto history=coordinator.last_history();require(history&&history->messages.size()==3&&history->messages.back().text=="fixture only","native history fixture mismatch");
  // NavigateToString reload is a real same-source navigation. Existing generation
  // is invalid even though WebView2 source remains about:blank.
  auto stale_plan=coordinator.begin({Op::status},mapped_source(),GetTickCount64());require(bool(stale_plan.command),"stale plan");auto stale_command=*stale_plan.command;auto stale=stale_command.stamp;auto pending=begin_script(stale_command.request,stale,stale_command.command_nonce);require(coordinator.dispatch(stale,mapped_source())&&pending&&execute(web.Get(),fixture_wrap(*pending)).raw==L"true","stale fixture arm");
  nav_complete=false;fixture_nav_pending=true;require(SUCCEEDED(web->NavigateToString(html))&&wait_for([&]{return nav_complete;})&&nav_success,"same-source reload");
  require(coordinator.navigation_complete(mapped_source())&&coordinator.snapshot().generation>stale.generation&&coordinator.complete(stale,mapped_source(),L"null",GetTickCount64())==Finish::ignored&&!coordinator.snapshot().observer_installed,"stale generation not invalidated");
  auto old=poll_script(stale,command_nonce);require(old&&!JsonObject::Parse(hstring(execute(web.Get(),*old).raw)).GetNamedBoolean(L"done",false),"stale slot survived navigation");
  require(!IsWindowVisible(hwnd)&&SUCCEEDED(controller->get_IsVisible(&shown))&&!shown&&!fixture_focused&&!own_focus(GetForegroundWindow()),"fixture became visible/focused");
  // Same-source reload invalidated typed status. Sleep must first protect
  // unknown state, then may close only after the actual official-shaped reread.
  require(shell.event(Intent::sleep,{true,true})==Effect::review_required,"unverified sleep allowed");
  run({Op::status});
  require(shell.event(Intent::sleep,{true,true,false,true})==Effect::review_required,"local draft allowed sleep");
  require(shell.event(Intent::sleep,{true,true})==Effect::close_controller,"verified idle sleep denied");
  controller->Close();require(shell.controller_lost(1,false)&&shell.snapshot().state==State::dormant,"lazy controller release");
  std::cout<<"Integrated lazy shell runtime fixture passed: owner singleton, no WebView until explicit Connect, actual WebView2 coordinator status/choice/send/history/observer/reload and guarded sleep release. Source about:blank; production route denied. Top-frame signals "<<accepted_signals<<", rejected "<<rejected_signals<<", navigations "<<navigations<<", blocked resource/nav "<<denied<<", unrelated foreground changed "<<(GetForegroundWindow()!=foreground)<<", unrelated foreground events "<<other_foreground_events.load()<<".\n";
  web.Reset();controller.Reset();env.Reset();if(focus_hook)UnhookWinEvent(focus_hook);DestroyWindow(hwnd);return 0;
 }catch(std::exception const& e){
  std::cerr<<"Hidden runtime gate incomplete: "<<e.what()<<"; navigation scheme "<<to_string(hstring(nav_scheme))<<"; completed "<<nav_complete<<"; success "<<nav_success<<"; source-about-blank "<<(web&&source(web.Get())==L"about:blank")<<"; generation "<<generation<<"; blocked "<<denied<<"\n";
 }catch(...){std::cerr<<"Hidden runtime gate incomplete: native error\n";}
 if(controller)controller->Close();web.Reset();controller.Reset();env.Reset();if(focus_hook)UnhookWinEvent(focus_hook);if(hwnd)DestroyWindow(hwnd);return 1;
}
