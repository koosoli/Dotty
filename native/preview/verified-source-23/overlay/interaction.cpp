#include "interaction.hpp"
#include "build/hit.h"
#include <windowsx.h>
#include <algorithm>
#include <cmath>
namespace dotty {
Hit HiddenFixtureHost::hit(Point p) const noexcept {return mapReady?hitAt(dimensions,mask,interactive,p):Hit::None;}
void HiddenFixtureHost::leave(){if(hovered){hovered=false;events.push_back({Intent::HoverLeave});}}
void HiddenFixtureHost::cancel() noexcept {pressed=false;moved=false;down=Hit::None;}
static int jsRound(double x) noexcept {return static_cast<int>(std::floor(x+.5));}
void HiddenFixtureHost::motion(Point p){
 const bool now=hit(p)!=Hit::None;
 if(now&&!hovered){hovered=true;events.push_back({Intent::HoverEnter});}
 if(!now&&hovered)leave();
 if(!pressed)return;
 const auto dip=[this](int x){return double(x)*96.0/dpi;};
 if(down==Hit::Body||down==Hit::Drag){
   if(!moved&&!dotty_dragged(dip(p.x-first.x),dip(p.y-first.y)))return;
   moved=true;
   auto dx=jsRound(dip(p.x-last.x)),dy=jsRound(dip(p.y-last.y));last=p;
   if(dx||dy)events.push_back({Intent::Drag,dx,dy});
 }else if(down==Hit::Resize){
   auto dx=jsRound(dip(p.x-last.x)),dy=jsRound(dip(p.y-last.y));last=p;
   if(dx||dy){moved=true;events.push_back({Intent::Resize,dx,dy});}
 }
}
void HiddenFixtureHost::press(Point p){
 auto h=hit(p);if(h==Hit::None)return;
 pressed=true;moved=false;down=h;first=last=p;
}
void HiddenFixtureHost::click(Hit h,Point p){
 if(h==Hit::Body){
   const bool dbl=lastTap&&clockMs>=tapMs&&dotty_double_tap(clockMs-tapMs,double(p.x-tap.x)*96.0/dpi,double(p.y-tap.y)*96.0/dpi);
   lastTap=!dbl;tap=p;tapMs=clockMs;
   auto panel=dotty_click_panel(0,(pending?1u:0u)|(hasReply?2u:0u)|(dbl?4u:0u));
   if(panel==1)events.push_back({Intent::Chat});else if(panel==2)events.push_back({Intent::Reply});
 }else switch(h){
  case Hit::Chat:events.push_back({Intent::Chat});break;case Hit::Reply:events.push_back({Intent::Reply});break;
  case Hit::Voice:events.push_back({Intent::Voice});break;case Hit::Vision:events.push_back({Intent::Vision});break;
  case Hit::Brain:events.push_back({Intent::Brain});break;case Hit::Coding:events.push_back({Intent::Coding});break;
  case Hit::Settings:events.push_back({Intent::Settings});break;case Hit::Close:events.push_back({Intent::Close});break;
  default:break;
 }
}
void HiddenFixtureHost::release(Point p){
 if(!pressed)return;
 const auto h=down;const bool clickAllowed=!moved&&(h==Hit::Body||hit(p)==h);
 cancel();if(clickAllowed)click(h,p);
}
LRESULT HiddenFixtureHost::dispatch(UINT msg,WPARAM wp,LPARAM lp){
 const Point p{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
 switch(msg){
 case WM_NCHITTEST:return hit({p.x-origin.x,p.y-origin.y})==Hit::None?HTTRANSPARENT:HTCLIENT;
 case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
 case WM_MOUSEMOVE:motion(p);return 0;
 case WM_MOUSELEAVE:leave();return 0;
 case WM_LBUTTONDOWN:press(p);return 0;
 case WM_LBUTTONUP:release(p);return 0;
 case WM_RBUTTONUP:if(hit(p)==Hit::Body)events.push_back({Intent::Menu});return 0;
 case WM_CAPTURECHANGED:case WM_CANCELMODE:cancel();return 0;
 case WM_DPICHANGED:{
   const auto requested=LOWORD(wp);
   const auto* suggested=reinterpret_cast<const RECT*>(lp);
   // Model only, no call to SetWindowPos or real monitor changes.
   if(!suggested||requested<48||requested>768||suggested->right<=suggested->left||suggested->bottom<=suggested->top)return 0;
   cancel();leave();lastTap=false;dpi=requested;origin={suggested->left,suggested->top};mapReady=false;
   return 0;
 }
 default:return 0;
 }
}
Rect resizeAtTopRight(Rect old,Size next,Rect work) noexcept{
 if(next.w<=0||next.h<=0||work.right<=work.left||work.bottom<=work.top||
    std::int64_t(next.w)>std::int64_t(work.right)-work.left||std::int64_t(next.h)>std::int64_t(work.bottom)-work.top)return {};
 const auto x=std::clamp(std::int64_t(old.right)-next.w,std::int64_t(work.left),std::int64_t(work.right)-next.w);
 const auto y=std::clamp(std::int64_t(old.top),std::int64_t(work.top),std::int64_t(work.bottom)-next.h);
 return {int(x),int(y),int(x+next.w),int(y+next.h)};
}
LRESULT CALLBACK FixtureWndProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
 if(msg==WM_NCCREATE){auto* c=reinterpret_cast<CREATESTRUCTW*>(lp);SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(c->lpCreateParams));return TRUE;}
 auto* host=reinterpret_cast<HiddenFixtureHost*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
 if(host)switch(msg){
 case WM_NCHITTEST:case WM_MOUSEACTIVATE:case WM_MOUSEMOVE:case WM_MOUSELEAVE:case WM_LBUTTONDOWN:
 case WM_LBUTTONUP:case WM_RBUTTONUP:case WM_CAPTURECHANGED:case WM_CANCELMODE:case WM_DPICHANGED:
    return host->dispatch(msg,wp,lp);
 default:break;
 }
 return DefWindowProcW(hwnd,msg,wp,lp);
}
}

