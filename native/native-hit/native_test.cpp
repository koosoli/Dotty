#include "interaction.hpp"
#include "build/hit.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
#include <array>
#include <algorithm>
using namespace dotty;
static std::vector<std::uint8_t> read(const std::string& p){std::ifstream f(p,std::ios::binary);assert(f.good());return {std::istreambuf_iterator<char>(f),{}};}
static LPARAM at(Point p){assert(p.x>=-32768&&p.x<=32767&&p.y>=-32768&&p.y<=32767);return MAKELPARAM(p.x,p.y);}
static Point find(const HiddenFixtureHost& h,Hit v){
 for(int y=0;y<h.dimensions.h;++y)for(int x=0;x<h.dimensions.w;++x)if(h.hit({x,y})==v)return {x,y};
 return {-1,-1};
}
static bool event(const HiddenFixtureHost& h,Intent type){return std::any_of(h.events.begin(),h.events.end(),[type](auto e){return e.type==type;});}
static void assertHidden(HWND hwnd){
 assert(IsWindow(hwnd)&&!IsWindowVisible(hwnd)&&GetFocus()!=hwnd&&GetForegroundWindow()!=hwnd);
 const auto ex=GetWindowLongPtrW(hwnd,GWL_EXSTYLE);
 assert((ex&WS_EX_NOACTIVATE)!=0&&(ex&WS_EX_LAYERED)!=0&&(ex&WS_EX_TOOLWINDOW)!=0);
}
int main(){
 assert(blood_thread_enter()==0);
 WNDCLASSEXW wc{};wc.cbSize=sizeof(wc);wc.lpfnWndProc=FixtureWndProc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"DottyIsolatedHiddenHitFixture";
 const auto cls=RegisterClassExW(&wc);assert(cls!=0);
 std::ifstream list("maps/cases.txt");
 std::string id;unsigned size,dpi;int w,h;std::size_t fixtures=0,pixels=0,interactive=0,transparent=0,decorative=0,actions=0;
 while(list>>id>>size>>dpi>>w>>h){
  HiddenFixtureHost host;host.dimensions={w,h};host.origin={-800,100};host.dpi=dpi;host.size=size;host.mapReady=true;
  const auto raw=read("maps/"+id+".dom"),rgba=read("maps/"+id+".rgba"),expected=read("maps/"+id+".mask");
  std::size_t n=0;assert(layoutBytes(host.dimensions,n)&&raw.size()==n/4&&rgba.size()==n&&expected.size()==n/4);
  host.mask.resize(n/4);assert(dotty_hit_gate(raw.data(),raw.size(),rgba.data(),rgba.size(),host.mask.data(),host.mask.size())==n/4);
  assert(host.mask==expected&&blood_last_trap_code()==0);
  std::vector<std::uint8_t> prem(n),visual(n);host.interactive.resize(n);
  assert(premultiplyRGBA(rgba,prem)&&splitPremultiplied(prem,host.mask,visual,host.interactive));
  MemoryDib v,i;assert(v.create(host.dimensions)&&i.create(host.dimensions)&&v.uploadPremultiplied(visual)&&i.uploadPremultiplied(host.interactive));
  // Own hidden HWND only; no ShowWindow, activation, real pointer or actual capture.
  HWND hwnd=CreateWindowExW(InteractiveExStyle,wc.lpszClassName,L"Synthetic only",PetStyle,host.origin.x,host.origin.y,w,h,nullptr,nullptr,wc.hInstance,&host);
  assert(hwnd);assertHidden(hwnd);
  assert(SendMessageW(hwnd,WM_MOUSEACTIVATE,0,MAKELPARAM(HTCLIENT,WM_LBUTTONDOWN))==MA_NOACTIVATE);
  for(int y=0;y<h;++y)for(int x=0;x<w;++x){
   const auto j=static_cast<std::size_t>(y)*w+x;const bool active=expected[j]!=0;
   assert(host.hit({x,y})==static_cast<Hit>(expected[j]));
   assert(SendMessageW(hwnd,WM_NCHITTEST,0,at({host.origin.x+x,host.origin.y+y}))==(active?HTCLIENT:HTTRANSPARENT));
   for(unsigned c=0;c<4;++c)assert(unsigned(v.bytes()[j*4+c])+i.bytes()[j*4+c]==prem[j*4+c]);
   if(active){assert(i.bytes()[j*4+3]!=0);++interactive;}
   else {assert(i.bytes()[j*4+3]==0);if(rgba[j*4+3]==0)++transparent;else ++decorative;}
  }
  pixels+=n/4;++fixtures;
  const Point body=find(host,Hit::Body),empty=find(host,Hit::None);assert(body.x>=0&&empty.x>=0);
  SendMessageW(hwnd,WM_MOUSEMOVE,0,at(body));assert(event(host,Intent::HoverEnter));SendMessageW(hwnd,WM_MOUSELEAVE,0,0);assert(event(host,Intent::HoverLeave));host.events.clear();
  SendMessageW(hwnd,WM_LBUTTONDOWN,MK_LBUTTON,at(empty));SendMessageW(hwnd,WM_LBUTTONUP,0,at(empty));assert(host.events.empty());
  const auto click=[&](Point p){SendMessageW(hwnd,WM_LBUTTONDOWN,MK_LBUTTON,at(p));SendMessageW(hwnd,WM_LBUTTONUP,0,at(p));};
  host.pending=true;host.hasReply=true;host.clockMs=1000;click(body);assert(event(host,Intent::Reply));host.events.clear();
  host.clockMs=1499;click(body);assert(event(host,Intent::Chat));host.events.clear();host.lastTap=false;
  // Below threshold, then above: source 4 logical pixel threshold, no click after drag.
  const int a=static_cast<int>(std::floor(3.0*dpi/96.0)),b=static_cast<int>(std::ceil(4.0*dpi/96.0));
  SendMessageW(hwnd,WM_LBUTTONDOWN,MK_LBUTTON,at(body));SendMessageW(hwnd,WM_MOUSEMOVE,MK_LBUTTON,at({body.x+a,body.y}));assert(!event(host,Intent::Drag));
  SendMessageW(hwnd,WM_MOUSEMOVE,MK_LBUTTON,at({body.x+b,body.y}));assert(event(host,Intent::Drag));SendMessageW(hwnd,WM_LBUTTONUP,0,at({body.x+b,body.y}));assert(!event(host,Intent::Chat)&&!event(host,Intent::Reply));host.events.clear();
  SendMessageW(hwnd,WM_LBUTTONDOWN,MK_LBUTTON,at(body));SendMessageW(hwnd,WM_CANCELMODE,0,0);SendMessageW(hwnd,WM_LBUTTONUP,0,at(body));assert(host.events.empty());
  SendMessageW(hwnd,WM_RBUTTONUP,0,at(body));assert(event(host,Intent::Menu));host.events.clear();
  const std::array<std::pair<Hit,Intent>,8> controls={{{Hit::Chat,Intent::Chat},{Hit::Voice,Intent::Voice},{Hit::Vision,Intent::Vision},{Hit::Brain,Intent::Brain},{Hit::Coding,Intent::Coding},{Hit::Settings,Intent::Settings},{Hit::Close,Intent::Close},{Hit::Reply,Intent::Reply}}};
  for(auto [hit,intent]:controls){const auto p=find(host,hit);if(p.x<0)continue;click(p);assert(event(host,intent));++actions;host.events.clear();
   SendMessageW(hwnd,WM_LBUTTONDOWN,MK_LBUTTON,at(p));SendMessageW(hwnd,WM_LBUTTONUP,0,at(empty));assert(!event(host,intent));host.events.clear();}
  const Point drag=find(host,Hit::Drag);if(drag.x>=0){click(drag);assert(host.events.empty());SendMessageW(hwnd,WM_LBUTTONDOWN,MK_LBUTTON,at(drag));SendMessageW(hwnd,WM_MOUSEMOVE,MK_LBUTTON,at({drag.x+b,drag.y}));assert(event(host,Intent::Drag));SendMessageW(hwnd,WM_LBUTTONUP,0,at({drag.x+b,drag.y}));host.events.clear();}
  const Point resize=find(host,Hit::Resize);if(resize.x>=0){click(resize);assert(host.events.empty());SendMessageW(hwnd,WM_LBUTTONDOWN,MK_LBUTTON,at(resize));SendMessageW(hwnd,WM_MOUSEMOVE,MK_LBUTTON,at({resize.x-b,resize.y}));assert(event(host,Intent::Resize));SendMessageW(hwnd,WM_CAPTURECHANGED,0,0);assert(!host.pressed);host.events.clear();}
  RECT suggested{-1200,-40,-1000,250};SendMessageW(hwnd,WM_DPICHANGED,MAKEWPARAM(120,120),reinterpret_cast<LPARAM>(&suggested));assert(!host.mapReady&&host.dpi==120&&host.origin.x==-1200);assert(SendMessageW(hwnd,WM_NCHITTEST,0,at({-1199,-39}))==HTTRANSPARENT);
  assertHidden(hwnd);assert(DestroyWindow(hwnd));
  std::printf("%s: %zu source pixels; hidden HWND semantic hit/click/drag/resize/cancel/noactivation checks pass\n",id.c_str(),n/4);
 }
 assert(UnregisterClassW(wc.lpszClassName,wc.hInstance));
 // Physical top-right anchor under scale change, negative monitors and tiny work area.
 const auto b=resizeAtTopRight({-1000,-100,-838,118},dpiPixels(footprint(100),144),{-1920,-180,0,900});
 assert(b.right==-838&&b.top==-100&&b.right-b.left==216&&b.bottom-b.top==290);
 const auto c=resizeAtTopRight({-1910,840,-1748,1058},{216,290},{-1920,-180,0,900});
 assert(c.left==-1920&&c.bottom==900);
 const auto tiny=resizeAtTopRight({0,0,10,10},{216,290},{0,0,100,100});assert(tiny.right==0);
 assert(dotty_avatar_resize(75,-14.4,0)==85&&dotty_avatar_resize(150,-100.0,0)==150&&dotty_avatar_resize(50,100.0,0)==50);
 assert(dotty_click_panel(3,0)==2&&dotty_click_panel(1,0)==0);
 // Half-step rounding and double tap boundaries follow source's math.
 assert(dotty_dragged(2.4,3.2)&&!dotty_dragged(2.3,3.2));
 assert(dotty_double_tap(500,6,8)&&!dotty_double_tap(501,0,0));
 std::ifstream source("maps/source-events.txt");char kind;std::size_t refs=0;
 while(source>>kind){
  if(kind=='R'){unsigned old,expected;double x,y;source>>old>>x>>y>>expected;assert(dotty_avatar_resize(old,x,y)==expected);}
  else if(kind=='N'){unsigned panel,flags,expected;source>>panel>>flags>>expected;assert(dotty_click_panel(panel,flags)==expected);}
  else if(kind=='D'){double x,y;unsigned expected;source>>x>>y>>expected;assert(dotty_dragged(x,y)==bool(expected));}
  else if(kind=='T'){std::uint64_t dt;double x,y;unsigned expected;source>>dt>>x>>y>>expected;assert(dotty_double_tap(dt,x,y)==bool(expected));}
  else assert(false);
  ++refs;
 }
 assert(refs==5324);std::printf("PASS %zu direct source JS reference interaction math cases\n",refs);
 blood_thread_leave();std::printf("TOTAL %zu fixtures %zu pixels; interactive=%zu transparent=%zu decorative=%zu typed controls=%zu. Hidden HWND only, no real pointer/capture/focus or presentation.\n",fixtures,pixels,interactive,transparent,decorative,actions);
 return fixtures==16?0:1;
}
