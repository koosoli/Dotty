#pragma once
#include <cstdint>
#include <windows.h>
namespace dotty_preview::shortcut {
// Exact original e43a28d passive release-only modifier chord. Only six
// modifier bits plus armed/contaminated/time; no text, logging, key output,
// suppression, storage, automation or authorization beyond chat toggle.
inline constexpr unsigned lc=1,rc=2,la=4,ra=8,ls=16,rs=32;
inline constexpr UINT ChatWake=WM_APP+0x459;
constexpr unsigned modifier(DWORD vk)noexcept{
 switch(vk){case VK_LCONTROL:return lc;case VK_RCONTROL:return rc;
 case VK_LMENU:return la;case VK_RMENU:return ra;
 case VK_LSHIFT:return ls;case VK_RSHIFT:return rs;default:return 0;}
}
struct ChordState {
 unsigned held{};bool armed{},contaminated{};uint64_t start{};
 bool step(unsigned key,bool down,uint64_t now)noexcept{
  if(!key){if(held)contaminated=true;return false;}
  if(down){if(!held){start=now;armed=false;contaminated=false;}held|=key;
   if(held&ra)contaminated=true;
   if((held&(lc|rc))&&(held&la)&&(held&(ls|rs))&&!contaminated)armed=true;
   return false;}
  held&=~key;if(held)return false;
  const bool fire=armed&&!contaminated&&now>=start&&now-start<=1500;
  armed=contaminated=false;start=0;return fire;
 }
};
enum class Toggle:uint8_t{refuse,open,close};
constexpr Toggle toggle(bool allowed,bool chatCurrent,bool chatOpening)noexcept{
 return !allowed?Toggle::refuse:chatCurrent||chatOpening?Toggle::close:Toggle::open;
}
// The real adapter is UI-thread-owned, registered only by trusted local
// startup/explicit saved preference. Hook always calls next, never asks
// for key content except fixed modifier classification, never logs any key.
// A completed physical chord posts a one-use opaque local event; delivery
// requires same foreground HWND and a short monotonic deadline.
class GlobalChord{
 inline static GlobalChord* owner_=nullptr;
 HWND target_{},foreground_{};HHOOK hook_{};DWORD thread_{};ChordState state_{};
 UINT_PTR serial_{},queued_{};uint64_t queuedAt_{};
 static LRESULT CALLBACK callback(int n,WPARAM event,LPARAM value)noexcept{
  auto* p=owner_;
  if(n==HC_ACTION&&p&&p->hook_&&value){
   auto const* k=reinterpret_cast<KBDLLHOOKSTRUCT const*>(value);
   if(!(k->flags&(LLKHF_INJECTED|LLKHF_LOWER_IL_INJECTED))){
    bool down=event==WM_KEYDOWN||event==WM_SYSKEYDOWN;
    bool up=event==WM_KEYUP||event==WM_SYSKEYUP;
    const auto now=GetTickCount64();
    if((down||up)&&p->state_.step(modifier(k->vkCode),down,now))p->post(now);
   }
  }
  return CallNextHookEx(nullptr,n,event,value);
 }
 void post(uint64_t now)noexcept{
  if(!target_||serial_==UINTPTR_MAX)return;
  auto fg=GetForegroundWindow();if(!fg)return;
  foreground_=fg;queuedAt_=now;queued_=++serial_;
  if(!PostMessageW(target_,ChatWake,queued_,0)){queued_=0;foreground_=nullptr;}
 }
public:
 GlobalChord()=default;GlobalChord(GlobalChord const&)=delete;GlobalChord& operator=(GlobalChord const&)=delete;
 ~GlobalChord(){stop();}
 bool registered()const noexcept{return hook_!=nullptr;}
 void stop()noexcept{
  if(owner_==this)owner_=nullptr;
  if(hook_)UnhookWindowsHookEx(hook_);
  hook_=nullptr;target_=foreground_=nullptr;queued_=0;queuedAt_=0;thread_=0;state_={};
 }
 bool configure(HWND target,bool enabled)noexcept{
  if(!enabled){stop();return true;}
  if(hook_&&target==target_&&GetCurrentThreadId()==thread_)return true;
  stop();if(!target||owner_||GetWindowThreadProcessId(target,nullptr)!=GetCurrentThreadId())return false;
  target_=target;thread_=GetCurrentThreadId();
  constexpr DWORD keys[]={VK_LCONTROL,VK_RCONTROL,VK_LMENU,VK_RMENU,VK_LSHIFT,VK_RSHIFT};
  for(auto key:keys)if(GetAsyncKeyState(key)&0x8000)state_.held|=modifier(key);
  if(state_.held)state_.contaminated=true; // no partial chord at install
  owner_=this;hook_=SetWindowsHookExW(WH_KEYBOARD_LL,callback,GetModuleHandleW(nullptr),0);
  if(!hook_){stop();return false;}return true;
 }
 HWND take(WPARAM token,LPARAM detail,uint64_t now)noexcept{
  if(!hook_||GetCurrentThreadId()!=thread_||detail||!token||token!=queued_)return nullptr;
  queued_=0;auto fg=foreground_;foreground_=nullptr;
  return fg&&now>=queuedAt_&&now-queuedAt_<=750&&GetForegroundWindow()==fg?fg:nullptr;
 }
};
}
