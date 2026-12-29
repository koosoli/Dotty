#include "gesture_service.cpp"
#include <windowsx.h>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
using namespace dotty;
using namespace dotty_gesture;
static std::vector<std::uint8_t> read(const std::string& p){std::ifstream f(p,std::ios::binary);assert(f.good());return {std::istreambuf_iterator<char>(f),{}};}
static LPARAM at(Point p){return MAKELPARAM(p.x,p.y);}
static Point find(HiddenFixtureHost& h,Hit v){for(int y=0;y<h.dimensions.h;++y)for(int x=0;x<h.dimensions.w;++x)if(h.hit({x,y})==v)return {x,y};return {-1,-1};}
static void hidden(HWND h){assert(IsWindow(h)&&!IsWindowVisible(h)&&GetFocus()!=h&&GetForegroundWindow()!=h);}
static void click(HWND w,HiddenFixtureHost& h,Hit t){auto p=find(h,t);assert(p.x>=0);SendMessageW(w,WM_LBUTTONDOWN,MK_LBUTTON,at(p));SendMessageW(w,WM_LBUTTONUP,0,at(p));}
static void load(HiddenFixtureHost& h,std::string id,Size s,unsigned dpi,Point origin){
 h.cancel();h.lastTap=false;h.hovered=false;h.events.clear();h.dimensions=s;h.dpi=dpi;h.origin=origin;
 h.mask=read("maps/"+id+".mask");auto rgba=read("maps/"+id+".rgba");std::vector<std::uint8_t> prem(rgba.size()),visual(rgba.size());h.interactive.resize(rgba.size());
 assert(premultiplyRGBA(rgba,prem)&&splitPremultiplied(prem,h.mask,visual,h.interactive));h.mapReady=true;
}
static std::wstring closeJson(unsigned id,unsigned gen=1,std::wstring_view owner=L"fixture_owner_aabbccddeeff"){
 return L"{\"v\":1,\"owner\":\""+std::wstring(owner)+L"\",\"generation\":"+std::to_wstring(gen)+L",\"id\":"+std::to_wstring(id)+L",\"op\":\"panel\",\"args\":{\"name\":\"none\"}}";
}
int main(){
 winrt::init_apartment(winrt::apartment_type::single_threaded);assert(blood_thread_enter()==0);std::setvbuf(stdout,nullptr,_IONBF,0); {
 auto seed=read("bridge/synthetic-state.json");
 PanelState panel(winrt::to_hstring(std::string(seed.begin(),seed.end())).c_str());panel.set_panel(L"none");
 LocalBoundary boundary;const std::wstring owner=L"fixture_owner_aabbccddeeff";assert(boundary.bind(42,owner,1));
 LocalSource source{42,dotty_local::LocalOrigin,dotty_local::LocalOrigin,true},wrong{43,dotty_local::LocalOrigin,dotty_local::LocalOrigin,true};
 WNDCLASSEXW wc{};wc.cbSize=sizeof(wc);wc.lpfnWndProc=FixtureWndProc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"DottyIsolatedGestureService";
 assert(RegisterClassExW(&wc));HiddenFixtureHost h,other;
 const Monitor left{{-1920,-180,0,900},96},right{{0,0,2560,1440},144};
 load(h,"bunny-75-96-tools",{108,145},96,{-500,200});
 HWND hwnd=CreateWindowExW(InteractiveExStyle,wc.lpszClassName,L"Synthetic only",PetStyle,-500,200,108,145,nullptr,nullptr,wc.hInstance,&h);
 HWND rogue=CreateWindowExW(InteractiveExStyle,wc.lpszClassName,L"Other synthetic",PetStyle,-600,200,108,145,nullptr,nullptr,wc.hInstance,&other);
 assert(hwnd&&rogue);hidden(hwnd);hidden(rogue);
 Service svc(hwnd,h,boundary,panel,source,1,owner,{{-500,200,-392,345},75,96,false});
 std::puts("fixture initialized"); // Actual hidden native button event; wrong HWND/controller/generation cannot drain owner queue.
 click(hwnd,h,Hit::Chat);assert(!svc.consume(rogue,source,1,left));assert(!svc.consume(hwnd,wrong,1,left));assert(!svc.consume(hwnd,source,2,left));
 assert(panel.panel()==L"none"&&svc.consume(hwnd,source,1,left));assert(panel.panel()==L"chat"&&svc.focus==FocusIntent::chat_input&&!h.mapReady);
 assert(svc.model.bounds.right==-392&&svc.model.bounds.bottom==345);
 // Local close uses actual bridge parser and immutable owner/generation/id.
 assert(!svc.closeFromLocal(wrong,closeJson(1),left));assert(!svc.closeFromLocal(source,closeJson(1,2),left));assert(!svc.closeFromLocal(source,closeJson(1,1,L"fixture_wrong_abcdef"),left));
 assert(svc.closeFromLocal(source,closeJson(1),left));assert(panel.panel()==L"none"&&svc.focus==FocusIntent::none);assert(!svc.closeFromLocal(source,closeJson(1),left));
 unsigned id=2;
 for(auto [hit,name]:{std::pair{Hit::Brain,L"brain"},std::pair{Hit::Coding,L"coding"},std::pair{Hit::Settings,L"settings"}}){
  load(h,"bunny-75-96-tools",{108,145},96,{svc.model.bounds.left,svc.model.bounds.top});click(hwnd,h,hit);
  assert(svc.consume(hwnd,source,1,left)&&panel.panel()==name&&svc.focus==FocusIntent::none);
  assert(svc.closeFromLocal(source,closeJson(id++),left)&&panel.panel()==L"none");
 }
 load(h,"clippy-75-96-unread",{108,145},96,{svc.model.bounds.left,svc.model.bounds.top});h.pending=true;h.hasReply=true;click(hwnd,h,Hit::Body);
 assert(svc.consume(hwnd,source,1,left)&&panel.panel()==L"reply"&&svc.focus==FocusIntent::reply_input);
 assert(svc.closeFromLocal(source,closeJson(id++),left));h.pending=false;h.hasReply=false;
 load(h,"bunny-75-96-tools",{108,145},96,{svc.model.bounds.left,svc.model.bounds.top});
 click(hwnd,h,Hit::Voice);assert(svc.consume(hwnd,source,1,left)&&svc.deferred==Deferred::voice&&panel.panel()==L"none");
 click(hwnd,h,Hit::Vision);assert(svc.consume(hwnd,source,1,left)&&svc.deferred==Deferred::vision&&panel.panel()==L"none");
 assert(!boundary.take(source,dotty_local::Permit::vision,1000)); // never arm privileged operations
 const auto b=find(h,Hit::Body);SendMessageW(hwnd,WM_MOUSEMOVE,0,at(b));assert(svc.consume(hwnd,source,1,left)&&svc.hoverFallback);
 SendMessageW(hwnd,WM_MOUSELEAVE,0,0);assert(svc.consume(hwnd,source,1,left)&&!svc.hoverFallback);
 std::puts("panel and deferred controls passed"); // Cross virtual monitor seam. Only geometry model is moved; actual HWND stays hidden/untouched.
 svc.model={{-150,200,-42,345},75,96,false};load(h,"hal-75-96-hidden",{108,145},96,{-150,200});
 Point p=find(h,Hit::Body);SendMessageW(hwnd,WM_LBUTTONDOWN,MK_LBUTTON,at(p));SendMessageW(hwnd,WM_MOUSEMOVE,MK_LBUTTON,at({p.x+220,p.y}));
 assert(svc.consume(hwnd,source,1,right)&&svc.model.dpi==144&&svc.model.bounds.left==16&&svc.model.bounds.right==178&&svc.model.bounds.bottom==345&&!h.mapReady&&!h.pressed);
 // Direct synthetic DPI notification invalidates old mask; exact source map rebinding required.
 RECT suggested{svc.model.bounds.left,svc.model.bounds.top,svc.model.bounds.right,svc.model.bounds.bottom};
 SendMessageW(hwnd,WM_DPICHANGED,MAKEWPARAM(144,144),reinterpret_cast<LPARAM>(&suggested));assert(!h.mapReady);
 load(h,"hal-75-144-hidden",{162,218},144,{svc.model.bounds.left,svc.model.bounds.top});
 click(hwnd,h,Hit::Body);assert(svc.consume(hwnd,source,1,right)&&panel.panel()==L"chat"&&svc.focus==FocusIntent::chat_input);
 assert(svc.closeFromLocal(source,closeJson(id++),right));assert(svc.model.bounds.right==178&&svc.model.bounds.bottom==345);
 std::puts("mixed DPI panel open/close passed"); // Native resize events from source tool map: physical 6px at 144 DPI -> 4 DIP.
 load(h,"hal-75-144-tools",{162,218},144,{svc.model.bounds.left,svc.model.bounds.top});svc.model.invalidated=false;
 p=find(h,Hit::Resize);SendMessageW(hwnd,WM_LBUTTONDOWN,MK_LBUTTON,at(p));SendMessageW(hwnd,WM_MOUSEMOVE,MK_LBUTTON,at({p.x-6,p.y}));
 assert(svc.consume(hwnd,source,1,right)&&svc.model.size==78&&svc.model.bounds.right==178&&!h.mapReady);
 std::puts("resize passed"); // Source host panel state message still owner-bound; no real focus API.
 const auto msg=winrt::Windows::Data::Json::JsonObject::Parse(winrt::hstring(boundary.state_message(panel.snapshot())));
 assert(std::wstring(msg.GetNamedString(L"owner"))==owner&&msg.GetNamedNumber(L"generation")==1&&std::wstring(msg.GetNamedObject(L"data").GetNamedString(L"panel"))==L"none");
 boundary.invalidate();assert(!svc.valid(hwnd,source,1));assert(boundary.bind(42,L"fixture_new_owner_aabbcc",2));assert(!svc.valid(hwnd,source,1));assert(!svc.closeFromLocal(source,closeJson(id++),right));boundary.invalidate();
 hidden(hwnd);hidden(rogue);assert(DestroyWindow(hwnd)&&DestroyWindow(rogue));assert(UnregisterClassW(wc.lpszClassName,wc.hInstance));
 } blood_thread_leave();winrt::uninit_apartment();
 std::puts("PASS actual hidden HWND typed events -> exact LocalBoundary/PanelState synthetic open/close/focus intent, wrong owner/generation/replay denied, voice/vision deferred, physical synthetic monitor seam and resize invalidation; no real focus or movement.");
}
