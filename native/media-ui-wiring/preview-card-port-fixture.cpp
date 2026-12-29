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
 auto root=std::filesystem::path(argv[0]).parent_path();if(root.empty())root=std::filesystem::current_path();auto assets=root/L"preview-ui-assets";
 assert(local_assets_ok(assets));assert(!local_resource(L"https://dotty-ui.invalid/private.json"));assert(!local_resource(L"https://chatgpt.com/dots/test"));assert(local_resource(L"https://dotty-ui.invalid/avatar.html"));
 HWND h=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_NOREDIRECTIONBITMAP,L"STATIC",L"Hidden isolated local preview port test",WS_POPUP,0,0,550,750,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);assert(h&&!IsWindowVisible(h));
 HWND foreground=GetForegroundWindow();auto p=std::make_shared<LocalPreviewPort>();bool ready=false,completed=false;p->bounds({0,0,550,750});
 assert(p->open(h,assets,argv[1],L"native_local_preview_fixture_nonce_1234",[&](bool ok){ready=ok;completed=true;}));assert(wait([&]{p->poll();return completed;}));if(!ready){std::cerr<<"Native local actual controller did not initialize\n";return 3;}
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
 // Fixed card parser executes only in the actual isolated local controller;
 // its owning parent remains hidden throughout (no visible or focus event).
 namespace om=dotty_owned_media;namespace ex=dotty_export_host;auto source=p->source();ex::View view{100,200,source.controller,p->boundary().generation(),1,1,1,ex::Panel::reply,true,true,false,false};
 om::CardKey key{view,1,L"synthetic-reply",LR"(```dotty-visual
{"v":1,"type":"table","title":"Synthetic table","columns":["Text","Value"],"rows":[["A",3]]}
```)",true,true};om::CardFrameCache cache([&](){return std::optional<om::CardKey>(key);});auto card_req=cache.begin();assert(card_req);assert(!p->cardFrame(*card_req,[](bool,std::wstring){assert(false);}));cache.invalidate();
 p->show(true);assert(!p->hidden()&&!IsWindowVisible(h));card_req=cache.begin();assert(card_req);auto forged=*card_req;forged.script=L"arbitrary code must not execute";assert(!p->cardFrame(forged,[](bool,std::wstring){assert(false);}));forged=*card_req;forged.key.view.local_generation++;assert(!p->cardFrame(forged,[](bool,std::wstring){assert(false);}));
 bool card_done=false,card_ok=false;auto request=*card_req;assert(p->cardFrame(request,[&](bool ok,std::wstring json){card_ok=cache.complete(request.ticket,request.key,json,ok);card_done=true;}));assert(wait([&]{return card_done;},5000)&&card_ok);auto typed=cache.get(1);assert(typed&&typed->kind==ex::CardKind::table&&!typed->csv_frame.empty()&&!typed->rows_frame.empty());auto csv=ex::call(ex::Kernel::csv,typed->csv_frame,ex::MaxFrame);assert(csv&&std::string(csv->begin(),csv->end())=="\xef\xbb\xbf\"Text\",\"Value\"\r\n\"A\",\"3\"\r\n");
 key.raw=L"new synthetic reply";assert(!cache.get(1));card_req=cache.begin();assert(card_req);request=*card_req;card_done=card_ok=false;assert(p->cardFrame(request,[&](bool ok,std::wstring json){card_ok=cache.complete(request.ticket,request.key,json,ok);card_done=true;}));key.raw=L"superseded";assert(wait([&]{return card_done;},5000)&&!card_ok);p->show(false);assert(p->hidden()&&!IsWindowVisible(h));
 assert(p->hidden()&&!IsWindowVisible(h)&&GetForegroundWindow()!=h&&!IsChild(h,GetForegroundWindow()));p->close();assert(!p->ready());DestroyWindow(h);
 std::cout<<"Actual hidden DComp system WebView composition controller initialized, original UI 135% German collapsed/chat layout and explicit connect IPC, exact source and stale response denied, no focus/visible/account.\n";return 0;
}
