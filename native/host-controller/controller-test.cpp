#include "gesture_service.cpp"
#include "host_controller.cpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace dotty;
using namespace dotty_gesture;
using namespace dotty_host_fixture;
static std::vector<std::uint8_t> bytes(std::string const& p){std::ifstream f(p,std::ios::binary);assert(f.good());return {std::istreambuf_iterator<char>(f),{}};}
static LPARAM at(Point p){return MAKELPARAM(p.x,p.y);}
static void click(HWND w,HiddenFixtureHost& h,Hit t){
 Point p{-1,-1};for(int y=0;y<h.dimensions.h&&p.x<0;++y)for(int x=0;x<h.dimensions.w;++x)if(h.hit({x,y})==t){p={x,y};break;}
 assert(p.x>=0);SendMessageW(w,WM_LBUTTONDOWN,MK_LBUTTON,at(p));SendMessageW(w,WM_LBUTTONUP,0,at(p));
}
static Point first(HiddenFixtureHost& h,Hit t){for(int y=0;y<h.dimensions.h;++y)for(int x=0;x<h.dimensions.w;++x)if(h.hit({x,y})==t)return {x,y};return {-1,-1};}
static std::wstring closeJson(unsigned id){return L"{\"v\":1,\"owner\":\"fixture_owner_aabbccddeeff\",\"generation\":1,\"id\":"+std::to_wstring(id)+L",\"op\":\"panel\",\"args\":{\"name\":\"none\"}}";}
static Key lookup(Frames const& frames,std::string id){for(auto const& c:frames.cases())if(c.id==id)return c.key;assert(false);return {};}
static void verify(Controller& c,HiddenFixtureHost& h,Route expected,HWND wnd){
 assert(c.route()==expected&&c.owners()==1);
 assert(c.nativeVisibleIntent()!=c.localVisibleIntent());
 assert(h.mapReady==c.nativeVisibleIntent());
 assert(IsWindow(wnd)&&!IsWindowVisible(wnd)&&GetFocus()!=wnd&&GetForegroundWindow()!=wnd);
 assert(SendMessageW(wnd,WM_MOUSEACTIVATE,0,0)==MA_NOACTIVATE);
}
int main(){
 winrt::init_apartment(winrt::apartment_type::single_threaded);assert(blood_thread_enter()==0);std::setvbuf(stdout,nullptr,_IONBF,0);{
 Frames frames("frames/cases.txt");
 std::size_t pixels=0;
 for(auto const& c:frames.cases()){
  const auto f=frames.render(c.key);assert(f);
  assert(f->prem==bytes("reference/"+c.id+".expected-pbgra"));assert(f->mask==bytes("reference/"+c.id+".expected-mask"));
  for(std::size_t j=0;j<f->prem.size();++j)assert(unsigned(f->visualDib.bytes()[j])+f->inputDib.bytes()[j]==f->prem[j]);
  pixels+=f->mask.size();
  std::printf("%s exact source frame+hit map %zu pixels\n",c.id.c_str(),f->mask.size());
 }
 auto seed=bytes("bridge/synthetic-state.json");
 dotty_local::PanelState panel(winrt::to_hstring(std::string(seed.begin(),seed.end())).c_str());panel.set_panel(L"none");
 dotty_local::LocalBoundary boundary;const std::wstring owner=L"fixture_owner_aabbccddeeff";assert(boundary.bind(42,owner,1));
 dotty_local::LocalSource source{42,dotty_local::LocalOrigin,dotty_local::LocalOrigin,true},wrong{43,dotty_local::LocalOrigin,dotty_local::LocalOrigin,true};
 WNDCLASSEXW wc{};wc.cbSize=sizeof(wc);wc.lpfnWndProc=FixtureWndProc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"DottyIsolatedCombinedHost";
 assert(RegisterClassExW(&wc));HiddenFixtureHost h;
 HWND wnd=CreateWindowExW(InteractiveExStyle,wc.lpszClassName,L"Synthetic only",PetStyle,-500,200,108,145,nullptr,nullptr,wc.hInstance,&h);
 assert(wnd&&!IsWindowVisible(wnd));
 const Monitor left{{-1920,-180,0,900},96},right{{0,0,2560,1440},144};
 Service svc(wnd,h,boundary,panel,source,1,owner,{{-500,200,-392,345},75,96,false});
 Controller controller(h,svc,panel,frames,true);
 Key bunny=lookup(frames,"bunny-lilac-75-tools");
 assert(controller.select(bunny));verify(controller,h,Route::NativeCollapsed,wnd);
 const Rect original=svc.model.bounds;unsigned closeId=1;
 click(wnd,h,Hit::Chat);assert(!controller.input(wnd,wrong,1,left));verify(controller,h,Route::NativeCollapsed,wnd);
 assert(controller.input(wnd,source,1,left));verify(controller,h,Route::LocalPanel,wnd);assert(panel.panel()==L"chat"&&svc.focus==FocusIntent::chat_input);
 assert(!controller.select(bunny));verify(controller,h,Route::LocalPanel,wnd);
 assert(controller.dismiss(source,closeJson(closeId++),left,bunny));verify(controller,h,Route::NativeCollapsed,wnd);
 assert(svc.model.size==75&&svc.model.bounds.left==original.left&&svc.model.bounds.top==original.top&&svc.model.bounds.right==original.right&&svc.model.bounds.bottom==original.bottom&&svc.focus==FocusIntent::none);
 // Explicit settings/brain/coding control clicks do not request input focus.
 for(auto [hit,name]:{std::pair{Hit::Brain,L"brain"},std::pair{Hit::Coding,L"coding"},std::pair{Hit::Settings,L"settings"}}){
  click(wnd,h,hit);assert(controller.input(wnd,source,1,left));verify(controller,h,Route::LocalPanel,wnd);assert(panel.panel()==name&&svc.focus==FocusIntent::none);
  assert(controller.dismiss(source,closeJson(closeId++),left,bunny));verify(controller,h,Route::NativeCollapsed,wnd);
 }
 // Exact animated pose hit map, not reused idle geometry.
 Key work=lookup(frames,"work-robot-740-96-75-lilac");assert(controller.select(work));verify(controller,h,Route::NativeAnimated,wnd);
 click(wnd,h,Hit::Body);assert(controller.input(wnd,source,1,left));verify(controller,h,Route::LocalPanel,wnd);
 assert(controller.dismiss(source,closeJson(closeId++),left,work));verify(controller,h,Route::NativeAnimated,wnd);
 click(wnd,h,Hit::Body);assert(controller.input(wnd,source,1,left));verify(controller,h,Route::LocalPanel,wnd);
 Key stale=work;stale.elapsed+=1;assert(controller.dismiss(source,closeJson(closeId++),left,stale));verify(controller,h,Route::LocalFallback,wnd);
 Key hop=lookup(frames,"hop-clippy-121-96-75-lilac");assert(controller.select(hop));verify(controller,h,Route::NativeAnimated,wnd);
 auto bad=hop;bad.source^=1;assert(!controller.select(bad));verify(controller,h,Route::LocalFallback,wnd);
 // Synthetic cursor seam. Exact stale map must be relinquished before new DPI.
 svc.model={{-150,200,-42,345},75,96,false};Key hal=lookup(frames,"hal-lilac-75-hidden");assert(controller.select(hal));verify(controller,h,Route::NativeCollapsed,wnd);
 Point p=first(h,Hit::Body);SendMessageW(wnd,WM_LBUTTONDOWN,MK_LBUTTON,at(p));SendMessageW(wnd,WM_MOUSEMOVE,MK_LBUTTON,at({p.x+220,p.y}));
 assert(controller.input(wnd,source,1,right));verify(controller,h,Route::LocalFallback,wnd);assert(svc.model.dpi==144&&svc.model.bounds.right==178&&svc.model.size==75);
 assert(!controller.select(hal));verify(controller,h,Route::LocalFallback,wnd);
 RECT suggested{svc.model.bounds.left,svc.model.bounds.top,svc.model.bounds.right,svc.model.bounds.bottom};
 SendMessageW(wnd,WM_DPICHANGED,MAKEWPARAM(144,144),reinterpret_cast<LPARAM>(&suggested));controller.invalidateDpi();verify(controller,h,Route::LocalFallback,wnd);
 Key hal144=lookup(frames,"idle-hal-0-144-75-lilac");assert(controller.select(hal144));verify(controller,h,Route::NativeCollapsed,wnd);
 const Rect rightAnchor=svc.model.bounds;
 click(wnd,h,Hit::Body);assert(controller.input(wnd,source,1,right));verify(controller,h,Route::LocalPanel,wnd);
 assert(controller.dismiss(source,closeJson(closeId++),right,hal144));verify(controller,h,Route::NativeCollapsed,wnd);assert(svc.model.bounds.left==rightAnchor.left&&svc.model.bounds.top==rightAnchor.top&&svc.model.bounds.right==rightAnchor.right&&svc.model.bounds.bottom==rightAnchor.bottom);
 Key call=lookup(frames,"call-clippy-900-144-75-lilac");assert(controller.select(call));verify(controller,h,Route::NativeAnimated,wnd);
 auto unverified=call;unverified.dpi=120;assert(!controller.select(unverified));verify(controller,h,Route::LocalFallback,wnd);
 // Product routing stays disabled by default regardless of exact fixture assets.
 Controller productionDisabled(h,svc,panel,frames,false);assert(!productionDisabled.select(hal144));verify(productionDisabled,h,Route::LocalFallback,wnd);
 assert(DestroyWindow(wnd)&&UnregisterClassW(wc.lpszClassName,wc.hInstance));
 std::printf("PASS 9 exact source frames+semantic hit maps (%zu pixels), mutually exclusive native static/animated and local panel/fallback owner, synthetic open/dismiss/focus, stale phase/DPI/source reject, original size+anchor, monitor seam, live route disabled. No real window show/focus/move/presentation.\n",pixels);
 }blood_thread_leave();winrt::uninit_apartment();
}
