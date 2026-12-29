#pragma once
#include <windows.h>
#include <windowsx.h>
#include <WebView2.h>
#include <array>
#include <functional>
#include <algorithm>
#include <cstdint>
namespace dotty_preview::presentation {
// The surface knows no route, permission or renderer request; only typed source
// input and geometry. No SendInput, global hooks or foreground query.
struct Mouse { COREWEBVIEW2_MOUSE_EVENT_KIND kind; COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS keys; UINT data; POINT point; };
struct HitPlan {
 std::array<RECT,8> rects{};unsigned count=0;uint64_t epoch=0;
 bool hit(POINT p)const noexcept {for(unsigned i=0;i<count&&i<rects.size();++i)if(PtInRect(&rects[i],p))return true;return false;}
 bool replace(std::array<RECT,8> const& src,unsigned n,uint64_t e,RECT client)noexcept{
  if(!e||e<epoch||n>src.size())return false;
  for(unsigned i=0;i<n;++i){auto r=src[i];if(r.left<client.left||r.top<client.top||r.right>client.right||r.bottom>client.bottom||r.right<=r.left||r.bottom<=r.top)return false;}
  rects=src;count=n;epoch=e;return true;
 }
 void clear(){count=0;++epoch;}
};
struct Hooks {
 std::function<void(Mouse const&)> mouse;
 std::function<void(bool,POINT,bool)> manual_pointer,open_pointer;
 std::function<void()> focus,close,wake,cancel,blur;
 std::function<void(RECT)> bounds;
 std::function<void(UINT)> dpi;
};
class CompositionPopup {
 HWND hwnd_{};HitPlan hit_{};Hooks hooks_;bool presented_=false,interactive_=false,pressed_=false,fixture_=false,tracking_=false,focus_intent_=false;uint64_t owner_epoch_=0;
 static constexpr wchar_t name[]=L"DottyLocalCompositionSurfaceV1";
 static constexpr UINT requestWake=WM_APP+0x451;
 static LRESULT CALLBACK wnd(HWND w,UINT m,WPARAM wp,LPARAM lp) {
  CompositionPopup* self=reinterpret_cast<CompositionPopup*>(GetWindowLongPtrW(w,GWLP_USERDATA));
  if(m==WM_NCCREATE){auto cs=reinterpret_cast<CREATESTRUCTW*>(lp);self=static_cast<CompositionPopup*>(cs->lpCreateParams);self->hwnd_=w;SetWindowLongPtrW(w,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self));}
  return self?self->message(m,wp,lp):DefWindowProcW(w,m,wp,lp);
 }
 bool inputActive()const noexcept{return presented_||fixture_;}
 void resetCapture(){if(pressed_&&!fixture_&&GetCapture()==hwnd_)ReleaseCapture();pressed_=false;tracking_=false;focus_intent_=false;if(hooks_.cancel)hooks_.cancel();}
 POINT point(UINT m,LPARAM l)const noexcept{POINT p{GET_X_LPARAM(l),GET_Y_LPARAM(l)};if(m==WM_MOUSEWHEEL||m==WM_MOUSEHWHEEL||m==WM_NCHITTEST)ScreenToClient(hwnd_,&p);return p;}
 LRESULT message(UINT m,WPARAM w,LPARAM l){
  switch(m){
   case WM_ERASEBKGND:return 1; // no opaque parent fill; composition visual owns all drawing
   case WM_PAINT:{PAINTSTRUCT ps{};BeginPaint(hwnd_,&ps);EndPaint(hwnd_,&ps);return 0;}
   case WM_NCHITTEST:return inputActive()&&(pressed_||hit_.hit(point(m,l)))?HTCLIENT:HTTRANSPARENT;
   case WM_MOUSEACTIVATE:return inputActive()&&interactive_&&!fixture_?MA_ACTIVATE:MA_NOACTIVATE;
   case WM_SETFOCUS:if(inputActive()&&interactive_&&focus_intent_&&!fixture_&&hooks_.focus)hooks_.focus();focus_intent_=false;return 0;
   case WM_KILLFOCUS:focus_intent_=false;if(inputActive()&&interactive_&&!fixture_&&hooks_.blur)hooks_.blur();return 0;
   case WM_GETDLGCODE:return inputActive()&&interactive_?DLGC_WANTALLKEYS:0;
   case WM_SIZE:{RECT r{};GetClientRect(hwnd_,&r);if(hooks_.bounds)hooks_.bounds(r);return 0;}
   case WM_DPICHANGED:if(hooks_.dpi)hooks_.dpi(LOWORD(w));return 0;
   case WM_CLOSE:if(hooks_.close)hooks_.close();return 0; // owner decides quit/draft confirmation
   case requestWake:if(hooks_.wake)hooks_.wake();return 0;
   case WM_CAPTURECHANGED:case WM_CANCELMODE:resetCapture();return 0;
   case WM_MOUSELEAVE:
    tracking_=false;if(inputActive()&&hooks_.mouse)hooks_.mouse({COREWEBVIEW2_MOUSE_EVENT_KIND_LEAVE,COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS_NONE,0,{0,0}});return 0;
   case WM_MOUSEMOVE:case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_LBUTTONDBLCLK:case WM_RBUTTONDOWN:case WM_RBUTTONUP:case WM_RBUTTONDBLCLK:case WM_MBUTTONDOWN:case WM_MBUTTONUP:case WM_MOUSEWHEEL:case WM_MOUSEHWHEEL:{
    if(!inputActive())return 0;POINT p=point(m,l);bool inside=hit_.hit(p);INPUT_MESSAGE_SOURCE origin{};const bool hardware=!fixture_&&GetCurrentInputMessageSource(&origin)&&origin.originId==IMO_HARDWARE;
    if(!inside&&!pressed_){if(tracking_&&hooks_.mouse){hooks_.mouse({COREWEBVIEW2_MOUSE_EVENT_KIND_LEAVE,COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS_NONE,0,{0,0}});tracking_=false;}return 0;}
    if(m==WM_MOUSEMOVE&&!tracking_){tracking_=true;if(!fixture_){TRACKMOUSEEVENT t{sizeof t,TME_LEAVE,hwnd_,0};TrackMouseEvent(&t);}}
    if(m==WM_LBUTTONDOWN||m==WM_LBUTTONDBLCLK){
     pressed_=true;
     // Only a real mouse-button action initiates browser focus; never startup,
     // hover, state pushes, timer, or speculative panel display.
     if(!fixture_){if(hardware&&inside&&interactive_&&presented_){focus_intent_=true;if(hooks_.focus)hooks_.focus();focus_intent_=false;}SetCapture(hwnd_);}
    }
    const auto keys=static_cast<COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS>(LOWORD(w)&0x7f);
    UINT data=(m==WM_MOUSEWHEEL||m==WM_MOUSEHWHEEL)?static_cast<UINT>(static_cast<int>(GET_WHEEL_DELTA_WPARAM(w))):0;
    // Actual owner window input before forwarding to WebView. Unknown or injected
    // source never grants direct native send/save. Hidden fixtures never arm.
    if((hooks_.manual_pointer||hooks_.open_pointer)&&(m==WM_LBUTTONDOWN||m==WM_LBUTTONUP||m==WM_LBUTTONDBLCLK)){const bool down=m!=WM_LBUTTONUP;if(hooks_.open_pointer)hooks_.open_pointer(down,p,hardware&&inside&&presented_);if(hooks_.manual_pointer&&m!=WM_LBUTTONDBLCLK)hooks_.manual_pointer(down,p,hardware&&inside&&interactive_&&presented_);}
    if(hooks_.mouse)hooks_.mouse({static_cast<COREWEBVIEW2_MOUSE_EVENT_KIND>(m),keys,data,p});
    if(m==WM_LBUTTONUP){pressed_=false;if(!fixture_&&GetCapture()==hwnd_)ReleaseCapture();}
    return 0;
   }
   default:return DefWindowProcW(hwnd_,m,w,l);
  }
 }
public:
 CompositionPopup()=default;CompositionPopup(CompositionPopup const&)=delete;CompositionPopup& operator=(CompositionPopup const&)=delete;
 ~CompositionPopup(){destroy();}
 HWND hwnd()const noexcept{return hwnd_;}
 bool pointerBusy()const noexcept{return pressed_||tracking_;}
 bool create(HINSTANCE instance,Hooks hooks,bool synthetic=false){
  if(hwnd_)return false;hooks_=std::move(hooks);fixture_=synthetic;
  WNDCLASSW c{};c.lpfnWndProc=wnd;c.hInstance=instance;c.lpszClassName=name;c.style=CS_DBLCLKS;c.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));c.hbrBackground=nullptr;
  if(!RegisterClassW(&c)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return false;
  hwnd_=CreateWindowExW(WS_EX_NOREDIRECTIONBITMAP|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,name,L"Dotty local panel",WS_POPUP|WS_CLIPCHILDREN|WS_CLIPSIBLINGS,0,0,1,1,nullptr,nullptr,instance,this);
  return hwnd_&&!IsWindowVisible(hwnd_);
 }
 bool place(RECT r,bool top){if(!hwnd_||r.right<=r.left||r.bottom<=r.top)return false;return bool(SetWindowPos(hwnd_,top?HWND_TOPMOST:HWND_NOTOPMOST,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOACTIVATE));}
 void invalidateHitPlan(){hit_.clear();}
 bool setHitPlan(std::array<RECT,8> const& r,unsigned n,uint64_t e){RECT c{};if(!hwnd_||!GetClientRect(hwnd_,&c))return false;return hit_.replace(r,n,e,c);}
 bool canPresent(uint64_t epoch,bool otherOwnerReleased)const noexcept{return hwnd_&&otherOwnerReleased&&epoch&&epoch>owner_epoch_&&hit_.epoch==epoch&&hit_.count;}
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
 bool acceptHiddenFixture(bool interactive,uint64_t epoch,bool otherOwnerReleased){if(!fixture_||IsWindowVisible(hwnd_)||!canPresent(epoch,otherOwnerReleased))return false;interactive_=interactive;owner_epoch_=epoch;return true;}
#endif
 bool present(bool interactive,uint64_t epoch,bool otherOwnerReleased){
  if(fixture_||!canPresent(epoch,otherOwnerReleased))return false;
  interactive_=interactive;auto ex=GetWindowLongPtrW(hwnd_,GWL_EXSTYLE);
  if(interactive)ex&=~WS_EX_NOACTIVATE;else ex|=WS_EX_NOACTIVATE;
  SetWindowLongPtrW(hwnd_,GWL_EXSTYLE,ex);owner_epoch_=epoch;presented_=true;ShowWindow(hwnd_,SW_SHOWNOACTIVATE);
  return IsWindowVisible(hwnd_);
 }
 void hide(){if(hwnd_){presented_=false;resetCapture();ShowWindow(hwnd_,SW_HIDE);hit_.clear();}}
 void destroy(){if(hwnd_){hide();auto h=hwnd_;hwnd_=nullptr;SetWindowLongPtrW(h,GWLP_USERDATA,0);DestroyWindow(h);}}
};
}

