#define _WIN32_WINNT 0x0A00
#define DOTTY_PREVIEW_FIXTURE 1
#define DOTTY_OWNER_LEASE_SYNTHETIC_FIXTURE 1
#ifndef DOTTY_CONNECTED_SOURCE_FIXTURE
#define DOTTY_CONNECTED_SOURCE_FIXTURE 1
#endif
#include "local-preview-port.hpp"
#include "preview-placement.hpp"
#include "preview_visual.hpp"
#include "owner-lease.hpp"
#include <cassert>
#include <iostream>
#include <functional>
using namespace dotty_preview;
static bool wait(std::function<bool()> done,DWORD timeout=25000){auto end=GetTickCount64()+timeout;while(!done()&&GetTickCount64()<end){MSG m;while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){if(m.message==WM_QUIT)return false;TranslateMessage(&m);DispatchMessageW(&m);}MsgWaitForMultipleObjectsEx(0,nullptr,20,QS_ALLINPUT,MWMO_INPUTAVAILABLE);}return done();}
int wmain(int argc,wchar_t**argv){
 if(argc!=2||GetFileAttributesW(argv[1])!=INVALID_FILE_ATTRIBUTES)return 2;winrt::init_apartment(winrt::apartment_type::single_threaded);assert(blood_thread_enter()==0);
 auto root=std::filesystem::path(argv[0]).parent_path();if(root.empty())root=std::filesystem::current_path();auto assets=root/L"preview-ui-assets";auto udf=std::filesystem::path(argv[1]);if(udf.parent_path()!=root||!udf.filename().wstring().starts_with(L"synthetic-cown-")||udf.wstring().size()>150||root.wstring().size()>110)return 80;
 assert(local_assets_ok(assets));assert(!local_resource(L"https://dotty-ui.invalid/private.json"));assert(!local_resource(L"https://chatgpt.com/dots/test"));assert(local_resource(L"https://dotty-ui.invalid/avatar.html"));
 HWND h=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_NOREDIRECTIONBITMAP,L"STATIC",L"Hidden isolated local preview port test",WS_POPUP,0,0,550,750,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);assert(h&&!IsWindowVisible(h));
 HWND foreground=GetForegroundWindow();auto p=std::make_shared<LocalPreviewPort>();bool ready=false,completed=false;p->bounds({0,0,550,750});
 assert(p->open(h,assets,argv[1],L"native_local_preview_fixture_nonce_1234",[&](bool ok){ready=ok;completed=true;}));if(!wait([&]{p->poll();return completed;},60000)||!ready){std::wcerr<<L"STOP hidden local initialization stage="<<p->stage()<<L"\n";p->close();DestroyWindow(h);blood_thread_leave();return 81;}
 assert(p->ready()&&p->hidden()&&p->compositionReady());std::optional<LocalRequest> initial;
 assert(wait([&]{if(!initial)initial=p->pop();return initial.has_value();}));assert(initial->op==LocalOp::state);
 std::ifstream in(root/L"preview-state.json",std::ios::binary);assert(in);std::string bytes((std::istreambuf_iterator<char>(in)),{});auto state=JsonObject::Parse(to_hstring(bytes));assert(p->respond(*initial,state,p->boundary().generation()));assert(p->publish(state));
 // Explicit synthetic visual-only configuration supplied by owner, not a
 // real profile. Exact original 135% German animated pixel fallback, before
 // any official account connection. Never substitute 75% English atlas.
 auto prefs=state.GetNamedObject(L"preferences");prefs.Insert(L"language",JsonValue::CreateStringValue(L"de"));prefs.Insert(L"size",JsonValue::CreateNumberValue(135));prefs.Insert(L"animations",JsonValue::CreateBooleanValue(true));prefs.Insert(L"hideToolsOnIdle",JsonValue::CreateBooleanValue(true));prefs.Insert(L"greeting",JsonValue::CreateBooleanValue(true));prefs.Insert(L"bubbleTone",JsonValue::CreateStringValue(L"system"));prefs.Insert(L"avatarTop",JsonValue::CreateBooleanValue(true));state.Insert(L"preferences",prefs);state.Insert(L"panel",JsonValue::CreateStringValue(L"none"));
 auto base=launch::logicalPanel(L"none",135);SetWindowPos(h,nullptr,0,0,base.w,base.h,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);p->bounds({0,0,base.w,base.h});assert(p->publish(state));
 auto probe=[&](bool chat){bool finished=false,ok=false;assert(p->probe_de135(chat,[&](bool v){ok=v;finished=true;}));assert(wait([&]{return finished;},5000));return ok;};
 assert(wait([&]{return probe(false);},10000));
 auto plan=[&](std::wstring panel,uint64_t epoch){std::optional<LocalPreviewPort::Layout> result;bool finished=false;assert(p->sourceLayout(panel,epoch,[&](auto v){result=v;finished=true;}));assert(wait([&]{return finished;},5000));return result;};
 state.Insert(L"nativeSettingsCapabilities",dotty_settings_capability::state());state.Insert(L"connected",JsonValue::CreateBooleanValue(true));state.Insert(L"ready",JsonValue::CreateBooleanValue(true));state.Insert(L"state",JsonValue::CreateNumberValue(2));state.Insert(L"pose",JsonValue::CreateNumberValue(4));state.Insert(L"busy",JsonValue::CreateBooleanValue(false));state.Insert(L"calling",JsonValue::CreateBooleanValue(false));state.Insert(L"unread",JsonValue::CreateNumberValue(0));state.Insert(L"newReplyPending",JsonValue::CreateBooleanValue(false));state.Insert(L"hop",JsonValue::CreateNullValue());state.Insert(L"activityMode",JsonValue::CreateStringValue(L"idle"));assert(p->publish(state));auto collapsedPlan=plan(L"none",21);assert(collapsedPlan&&collapsedPlan->count==1&&collapsedPlan->epoch==21);assert(!plan(L"reply",22));
 assert(!p->sendMouse({COREWEBVIEW2_MOUSE_EVENT_KIND_MOVE,COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS_NONE,0,{5,5}}));
 // Exact current original app-owned local source warm transfer. Native
 // layered HWNDs are opened hidden, never actual native visual presentation.
 auto safe=[&]{return !IsWindowVisible(h)&&GetFocus()!=h&&GetForegroundWindow()!=h&&!IsChild(h,GetForegroundWindow());};assert(safe());assert(p->prearm()&&safe());
 auto readProbe=[&]()->std::optional<unsigned>{auto done=std::make_shared<bool>(false);auto value=std::make_shared<std::optional<unsigned>>();if(!p->fixtureRetirementProbe([done,value](auto v){*done=true;*value=v;})||!wait([&]{return *done;},4000)||!safe())return{};return *value;};
 auto draft=[&](bool write){auto done=std::make_shared<bool>(false);auto ok=std::make_shared<bool>(false);return p->fixtureRetirementDraft(write,[done,ok](bool v){*ok=v;*done=true;})&&wait([&]{return *done;},4000)&&*ok&&safe();};
 std::optional<unsigned> clean;if(!wait([&]{clean=readProbe();return clean&&*clean==15;},4000))return 81;
 using namespace dotty_preview::connected_idle::owner239;Scope scope{1,p->boundary().generation(),21,1,1,1,96};Facts f{true,true,true,true,true,true,true,true,true,true,true,true,true,false,true,true,true};Lease lease;assert(!lease.prepare(scope,f));assert(draft(true));auto dirty=readProbe();if(!dirty||(*dirty&2)||(*dirty&13)!=13)return 82;auto bad=f;bad.noDraft=false;assert(!lease.fixturePrepare(scope,bad));
 auto drainDraft=[&](bool expected){bool matched=false;auto end=GetTickCount64()+4000;while(!matched&&GetTickCount64()<end){p->poll();while(auto q=p->pop()){if(q->op!=LocalOp::draft_status||q->args.GetNamedBoolean(L"present")!=expected)return false;if(!p->respond(*q,dotty_local::result(true,L"Synthetic draft boolean acknowledged"),p->boundary().generation()))return false;matched=true;}if(!matched)wait([&]{return GetTickCount64()>=end;},40);}return matched&&safe();};if(!drainDraft(true))return 83;assert(draft(false));if(!drainDraft(false))return 84;clean=readProbe();if(!clean||*clean!=15)return 85;
 PreviewVisualHost native;unsigned intents=0;if(!native.init(GetModuleHandleW(nullptr),root/L"atlas",[&](auto const&){++intents;}))return 86;
 auto nv=native.visualHwnd(),ni=native.inputHwnd();auto allHidden=[&]{return safe()&&nv&&ni&&!IsWindowVisible(nv)&&!IsWindowVisible(ni)&&GetFocus()!=nv&&GetFocus()!=ni&&GetForegroundWindow()!=nv&&GetForegroundWindow()!=ni&&!native.presented()&&!intents;};if(!allHidden())return 87;
 // Exact all three frame memory resources at each source-proven DPI; only
 // stage the actual hidden HWND at its own current DPI, never move visible UI.
 auto dpi=native.fixtureConnectedDpi();if(dpi!=96&&dpi!=144)return 88;if(!native.fixtureConnectedPrepare(root/L"connected-idle-assets",dpi==96?144:96))return 89;native.fixtureConnectedRelease();if(!native.fixtureConnectedPrepare(root/L"connected-idle-assets",dpi))return 90;
 scope.dpi=dpi;assert(lease.fixturePrepare(scope,f));if(p->hidden()||native.fixtureConnectedStage(0,false)||!allHidden())return 91;
 p->show(false);if(!p->hidden()||!allHidden())return 92;f.localVisible=false;assert(lease.concealed(scope,f));auto nativeEpoch=native.visualEpoch();if(!native.fixtureConnectedStage(0,p->hidden())||!allHidden())return 93;f.nativeVisible=true;assert(lease.presented(scope,f));
 for(unsigned ms:{700u,1400u,700u,0u}){if(!lease.current(scope,f)||!native.fixtureConnectedStage(ms,p->hidden())||native.visualHwnd()!=nv||native.inputHwnd()!=ni||native.visualEpoch()!=nativeEpoch||!allHidden()||!p->ready())return 94;}
 // Stale remote/layout/source lease invalidation -> no native tick; retain
 // original warm local source and restore it only after native resource release.
 auto stale=scope;++stale.layout;assert(!lease.current(stale,f));auto retirement=Retirement{scope,true,true,true,true,true,false,true,true,true};assert(!lease.mayRetire(scope,f,retirement));assert(lease.beginRestore());native.fixtureConnectedRelease();if(!allHidden()||!p->ready()||!p->hidden())return 95;
 auto original=p.get();auto generation=p->boundary().generation();if(!p->prearm()||p->hidden()||p.get()!=original||p->boundary().generation()!=generation||!allHidden())return 96;assert(lease.restored(true,false));if(!wait([&]{clean=readProbe();return clean&&*clean==15;},4000))return 97;
 p->show(false);p->close();native.destroy();DestroyWindow(h);assert(blood_last_trap_code()==0);blood_thread_leave();std::cout<<"PASS actual hidden current original DComp dirty/empty and nofocus, exact current connected frame preload both DPI, same hidden alpha-layer HWNDs phase staging, exclusive synthetic owner and warm original controller restoration; no visible native handoff, no account, production disabled\n";return 0;

 auto chat=launch::logicalPanel(L"chat",135);
 // WebView2 hidden controllers may defer subsequent viewport reallocations.
 // Verify the exact pre-positioned chat surface in a fresh hidden controller;
 // never show it or claim hidden dynamic resize is proof of real presentation.
 p->close();p=std::make_shared<LocalPreviewPort>();SetWindowPos(h,nullptr,0,0,chat.w,chat.h,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);p->bounds({0,0,chat.w,chat.h});state.Insert(L"panel",JsonValue::CreateStringValue(L"chat"));ready=completed=false;auto second=std::wstring(argv[1])+L"-chat";assert(GetFileAttributesW(second.c_str())==INVALID_FILE_ATTRIBUTES);
 assert(p->open(h,assets,second,L"native_local_preview_fixture_nonce_5678",[&](bool ok){ready=ok;completed=true;}));assert(wait([&]{p->poll();return completed;}));assert(ready&&p->hidden()&&p->compositionReady());initial.reset();assert(wait([&]{if(!initial)initial=p->pop();return initial.has_value();}));assert(initial->op==LocalOp::state);assert(p->respond(*initial,state,p->boundary().generation()));assert(p->publish(state));
 if(!wait([&]{return probe(true);},5000)){bool got=false;std::wstring details;assert(p->fixture_layout_details([&](std::wstring s){details=s;got=true;}));wait([&]{return got;},5000);std::wcerr<<details<<L"\n";return 4;}
 std::optional<LocalPreviewPort::Layout> chatPlan;bool planOk=wait([&]{chatPlan=plan(L"chat",23);return chatPlan&&chatPlan->count>=2&&chatPlan->epoch==23;},5000);if(!planOk){std::cerr<<"LAYOUT count="<<(chatPlan?chatPlan->count:0)<<"\n";bool got=false;std::wstring details;p->fixture_layout_details([&](std::wstring v){got=true;details=v;});wait([&]{return got;},3000);std::wcerr<<details<<L"\n";return 6;}
 bool clicked=false;assert(p->click_connect_fixture([&](bool ok){clicked=ok;}));assert(wait([&]{return clicked;},5000));std::optional<LocalRequest> connect;assert(wait([&]{while(auto r=p->pop()){if(r->op==LocalOp::connect_official)connect=r;}return connect.has_value();},5000));assert(p->respond(*connect,dotty_local::result(false,L"Synthetic test: no official navigation"),p->boundary().generation()));
 assert(!p->boundary().receive({2,L"https://dotty-ui.invalid/avatar.html",L"https://dotty-ui.invalid/avatar.html",false},L"{}"));assert(!p->respond(*initial,state,p->boundary().generation()+1));
 assert(p->hidden()&&!IsWindowVisible(h)&&GetForegroundWindow()!=h&&!IsChild(h,GetForegroundWindow()));p->close();assert(!p->ready());DestroyWindow(h);
 std::cout<<"Actual hidden DComp system WebView composition controller initialized, original UI 135% German collapsed/chat layout and explicit connect IPC, exact source and stale response denied, no focus/visible/account.\n";return 0;
}
