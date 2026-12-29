#define _WIN32_WINNT 0x0A00
#include "composition-surface.hpp"
#include <cassert>
#include <iostream>
#include <vector>
using namespace dotty_preview::presentation;
int wmain(){
 CompositionPopup p;std::vector<Mouse> events;int focus=0,close=0,wake=0,dpi=0,cancels=0;RECT bounds{};
 Hooks hooks;hooks.mouse=[&](auto const& m){events.push_back(m);};hooks.focus=[&]{++focus;};hooks.close=[&]{++close;};hooks.wake=[&]{++wake;};hooks.bounds=[&](RECT r){bounds=r;};hooks.dpi=[&](UINT x){dpi=x;};hooks.cancel=[&]{++cancels;};
 assert(p.create(GetModuleHandleW(nullptr),std::move(hooks),true));auto h=p.hwnd();assert(!IsWindowVisible(h));assert(GetWindowLongPtrW(h,GWL_EXSTYLE)&WS_EX_NOREDIRECTIONBITMAP);assert(GetWindowLongPtrW(h,GWL_EXSTYLE)&WS_EX_NOACTIVATE);
 assert(p.place({-300,200,100,800},false));assert(bounds.right==400&&bounds.bottom==600);
 std::array<RECT,8> rects{};rects[0]={10,20,390,350};rects[1]={210,360,380,590};assert(p.setHitPlan(rects,2,10));assert(!p.setHitPlan(rects,2,9));auto bad=rects;bad[0].right=401;assert(!p.setHitPlan(bad,2,11));
 auto ht=[&](int x,int y){POINT a{x,y};ClientToScreen(h,&a);return SendMessageW(h,WM_NCHITTEST,0,MAKELPARAM(a.x,a.y));};
 assert(ht(0,0)==HTTRANSPARENT);assert(ht(20,30)==HTCLIENT);assert(ht(260,420)==HTCLIENT);assert(ht(200,400)==HTTRANSPARENT);assert(SendMessageW(h,WM_MOUSEACTIVATE,0,0)==MA_NOACTIVATE);
 SendMessageW(h,WM_MOUSEMOVE,0,MAKELPARAM(2,2));assert(events.empty());
 SendMessageW(h,WM_MOUSEMOVE,0,MAKELPARAM(20,30));assert(events.size()==1&&events.back().kind==COREWEBVIEW2_MOUSE_EVENT_KIND_MOVE);
 SendMessageW(h,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(20,30));assert(ht(2,2)==HTCLIENT);SendMessageW(h,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(-20,-20));SendMessageW(h,WM_LBUTTONUP,0,MAKELPARAM(-20,-20));
 assert(events.size()==4&&events[2].point.x==-20&&events[2].point.y==-20&&events.back().kind==COREWEBVIEW2_MOUSE_EVENT_KIND_LEFT_BUTTON_UP);assert(ht(2,2)==HTTRANSPARENT);
 POINT a{30,40};ClientToScreen(h,&a);SendMessageW(h,WM_MOUSEWHEEL,MAKEWPARAM(MK_CONTROL,-120),MAKELPARAM(a.x,a.y));assert(events.back().kind==COREWEBVIEW2_MOUSE_EVENT_KIND_WHEEL&&static_cast<int>(events.back().data)==-120&&events.back().point.x==30&&events.back().point.y==40);
 SendMessageW(h,WM_MOUSELEAVE,0,0);assert(events.back().kind==COREWEBVIEW2_MOUSE_EVENT_KIND_LEAVE);
 SendMessageW(h,WM_SETFOCUS,0,0);assert(focus==0);SendMessageW(h,WM_APP+0x451,0,0);SendMessageW(h,WM_DPICHANGED,MAKEWPARAM(144,144),0);SendMessageW(h,WM_CLOSE,0,0);assert(close==1&&wake==1&&dpi==144&&!IsWindowVisible(h));
 assert(!p.present(true,10,true));assert(!p.present(true,11,false));p.hide();assert(ht(20,30)==HTTRANSPARENT);assert(!IsWindowVisible(h)&&GetFocus()!=h&&GetForegroundWindow()!=h&&GetCapture()!=h);
 p.destroy();std::cout<<"PASS hidden DComp owner popup typed hit plan, negative coordinate drag, wheel, nofocus, stale/invalid geometry, owner close/wake/DPI routing; no real user input.\n";
}
