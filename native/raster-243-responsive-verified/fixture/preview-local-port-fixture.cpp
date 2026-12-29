#define _WIN32_WINNT 0x0A00
#define DOTTY_PREVIEW_FIXTURE 1
#include "local-preview-port.hpp"
#include "preview-placement.hpp"
#include <cassert>
#include <iostream>
#include <functional>
using namespace dotty_preview;
static bool wait(std::function<bool()> done,DWORD timeout=25000){auto end=GetTickCount64()+timeout;while(!done()&&GetTickCount64()<end){MSG m;while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){if(m.message==WM_QUIT)return false;TranslateMessage(&m);DispatchMessageW(&m);}MsgWaitForMultipleObjectsEx(0,nullptr,20,QS_ALLINPUT,MWMO_INPUTAVAILABLE);}return done();}
int wmain(int argc,wchar_t**argv){
 if(argc!=2||GetFileAttributesW(argv[1])!=INVALID_FILE_ATTRIBUTES)return 2;winrt::init_apartment(winrt::apartment_type::single_threaded);assert(blood_thread_enter()==0);
 auto root=std::filesystem::path(argv[0]).parent_path();if(root.empty())root=std::filesystem::current_path();auto assets=root/L"preview-ui-assets";auto udf=std::filesystem::path(argv[1]);if(udf.parent_path()!=root||!udf.filename().wstring().starts_with(L"synthetic-idle-")||udf.wstring().size()>150||root.wstring().size()>110)return 82;
 assert(local_assets_ok(assets));assert(!local_resource(L"https://dotty-ui.invalid/private.json"));assert(!local_resource(L"https://chatgpt.com/dots/test"));assert(local_resource(L"https://dotty-ui.invalid/avatar.html"));
 HWND h=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_NOREDIRECTIONBITMAP,L"STATIC",L"Hidden isolated local preview port test",WS_POPUP,0,0,550,750,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);assert(h&&!IsWindowVisible(h));
 HWND foreground=GetForegroundWindow();auto p=std::make_shared<LocalPreviewPort>();bool ready=false,completed=false;p->bounds({0,0,550,750});
 assert(p->open(h,assets,argv[1],L"native_local_preview_fixture_nonce_1234",[&](bool ok){ready=ok;completed=true;}));auto begin=GetTickCount64();std::wstring lastStage;auto progressed=[&]{p->poll();std::wstring stage=p->stage();if(stage!=lastStage){lastStage=stage;std::wcout<<L"INIT stage="<<lastStage<<L" elapsed_ms="<<(GetTickCount64()-begin)<<L"\n";}return completed;};if(!wait(progressed,60000)||!ready){std::wcerr<<L"STOP hidden local initialization stage="<<p->stage()<<L" elapsed_ms="<<(GetTickCount64()-begin)<<L"\n";p->close();DestroyWindow(h);blood_thread_leave();return 81;}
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
 auto collapsedPlan=plan(L"none",21);assert(collapsedPlan&&collapsedPlan->count==1&&collapsedPlan->epoch==21);assert(!plan(L"reply",22));
 assert(!p->sendMouse({COREWEBVIEW2_MOUSE_EVENT_KIND_MOVE,COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS_NONE,0,{5,5}}));
 // Test-only actual hidden native source raster renewal. No desktop capture,
 // keyboard/pointer, account, network or visible DevTools UI. Stop on failure.
 auto safe=[&]{return !IsWindowVisible(h)&&GetFocus()!=h&&GetForegroundWindow()!=h&&!IsChild(h,GetForegroundWindow());};assert(safe());assert(p->prearm()&&safe());
 auto boolCall=[&](auto invoke){auto result=std::make_shared<std::optional<bool>>();if(!invoke([result](bool v){*result=v;}))return false;return wait([&]{return result->has_value();},4000)&&result->value()&&safe();};
 if(!boolCall([&](auto cb){return p->fixtureIdleBackground(cb);})){std::cerr<<"STOP hidden native CDP background unavailable\n";return 70;}
 const auto captureDir=root/(L"idle-capture-"+std::filesystem::path(argv[1]).filename().wstring());assert(!std::filesystem::exists(captureDir));std::filesystem::create_directory(captureDir);
 auto browserVersion=p->fixtureIdleBrowserVersion();if(!browserVersion){std::cerr<<"STOP exact local renderer version unavailable\n";return 80;}{std::ofstream f(captureDir/L"webview-version.txt",std::ios::binary);assert(f);f<<std::string(browserVersion->begin(),browserVersion->end());assert(f.good());}
 state.Insert(L"nativeSettingsCapabilities",dotty_settings_capability::state());state.Insert(L"connected",JsonValue::CreateBooleanValue(true));state.Insert(L"ready",JsonValue::CreateBooleanValue(true));state.Insert(L"state",JsonValue::CreateNumberValue(2));state.Insert(L"pose",JsonValue::CreateNumberValue(4));state.Insert(L"busy",JsonValue::CreateBooleanValue(false));state.Insert(L"calling",JsonValue::CreateBooleanValue(false));state.Insert(L"unread",JsonValue::CreateNumberValue(0));state.Insert(L"newReplyPending",JsonValue::CreateBooleanValue(false));state.Insert(L"replyImageAvailable",JsonValue::CreateBooleanValue(false));state.Insert(L"replySequence",JsonValue::CreateNumberValue(1));state.Insert(L"replyRevision",JsonValue::CreateNumberValue(2));state.Insert(L"hop",JsonValue::CreateNullValue());state.Insert(L"activityMode",JsonValue::CreateStringValue(L"idle"));
 for(bool dark:{false,true})for(unsigned dpi:{96u,144u}){
  if(!boolCall([&](auto cb){return p->fixtureIdleMetrics(dpi,cb);})){std::cerr<<"STOP hidden native CDP metrics unavailable\n";return 71;}
  state.Insert(L"systemDark",JsonValue::CreateBooleanValue(dark));prefs.Insert(L"animations",JsonValue::CreateBooleanValue(false));assert(p->publish(state));auto start=GetTickCount64();assert(wait([&]{return GetTickCount64()>=start+200;},1000));prefs.Insert(L"animations",JsonValue::CreateBooleanValue(true));assert(p->publish(state));start=GetTickCount64();assert(wait([&]{return GetTickCount64()>=start+250;},1000));
  for(unsigned ms:{0u,350u,700u,1050u,1400u,1750u,2100u,2450u}){
   if(!boolCall([&](auto cb){return p->fixtureIdleFreeze(ms,dark,dpi,cb);})){std::cerr<<"STOP current source idle phase proof unavailable\n";return 72;}
   if(!wait([&]{return boolCall([&](auto cb){return p->fixtureIdleProof(ms,dark,dpi,cb);});},4000)){std::cerr<<"STOP paused source proof unavailable\n";return 75;}
   auto n=L"idle-bunny-"+std::to_wstring(ms)+L"-"+std::to_wstring(dpi)+L"-135-lilac-"+(dark?L"dark":L"light");
   for(unsigned mode:{1u,2u}){
    if(!boolCall([&](auto cb){return p->fixtureIdleLayer(mode,cb);})){std::cerr<<"STOP source layer CSSOM visibility unavailable\n";return 77;}if(!boolCall([&](auto cb){return p->fixtureIdleProof(ms,dark,dpi,cb);})){std::cerr<<"STOP source layer paused phase proof unavailable\n";return 83;}
    auto layer=std::make_shared<std::optional<std::optional<LocalPreviewPort::IdlePng>>>();
    if(!p->fixtureIdlePng([layer](auto v){layer->emplace(std::move(v));})||!wait([&]{return layer->has_value();},4000)||!layer->value()||!safe()){std::cerr<<"STOP hidden source layer unavailable\n";return 78;}
    if(!boolCall([&](auto cb){return p->fixtureIdleProof(ms,dark,dpi,cb);})||!boolCall([&](auto cb){return p->fixtureIdleLayer(0,cb);})){std::cerr<<"STOP source layer clear failed\n";return 79;}
    auto const& bytes=layer->value().value();std::ofstream f(captureDir/(n+(mode==1?L"-hud.png":L"-scene.png")),std::ios::binary);assert(f);f.write(reinterpret_cast<char const*>(bytes.data()),bytes.size());assert(f.good());
   }
   auto pngState=std::make_shared<std::optional<std::optional<LocalPreviewPort::IdlePng>>>();if(!p->fixtureIdlePng([pngState](auto v){pngState->emplace(std::move(v));})||!wait([&]{return pngState->has_value();},4000)||!pngState->value()||!safe()){std::cerr<<"STOP hidden native source PNG unavailable; no visibility fallback\n";return 73;}
   auto maskState=std::make_shared<std::optional<std::optional<std::vector<uint8_t>>>>();if(!p->fixtureIdleDomMask(dpi,[maskState](auto v){maskState->emplace(std::move(v));})||!wait([&]{return maskState->has_value();},4000)||!maskState->value()||!safe()){std::cerr<<"STOP hidden source semantic mask unavailable\n";return 74;}
   if(!boolCall([&](auto cb){return p->fixtureIdleProof(ms,dark,dpi,cb);})){std::cerr<<"STOP source phase changed during capture\n";return 76;}
   const auto& png=pngState->value();const auto& mask=maskState->value();
   {std::ofstream f(captureDir/(n+L"-full.png"),std::ios::binary);assert(f);f.write(reinterpret_cast<char const*>(png->data()),png->size());assert(f.good());}{std::ofstream f(captureDir/(n+L".dom-mask"),std::ios::binary);assert(f);f.write(reinterpret_cast<char const*>(mask->data()),mask->size());assert(f.good());}
  }
 }
 std::cout<<"PASS actual hidden native current source 32 independent source scene/HUD and full local renderer frames and semantic masks; comparison to old native oracle still required. No visible/focus/account.\n";p->show(false);assert(safe());p->close();DestroyWindow(h);return 0;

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
