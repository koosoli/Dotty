#pragma once
#include "runtime-preferences.hpp"
namespace dotty_runtime_prefs {
inline geom::Size panel_raw_default(std::wstring_view panel){
 if(panel==L"chat")return {385,350};if(panel==L"reply")return {410,545};if(panel==L"peek")return {310,325};
 if(panel==L"brain")return {420,550};if(panel==L"coding")return {430,510};if(panel==L"history")return {420,610};if(panel==L"settings")return {440,625};return {};
}
inline std::optional<geom::Size> resize_override(std::wstring_view panel,geom::Size old_raw,int dx,int dy,unsigned size,unsigned dpi,geom::Rect work){
 auto min=geom::minimumPanel(panel);if(!min.w||!geom::validWork(work)||dpi<48||dpi>768||size<50||size>150)return {};
 if(old_raw.w<=0||old_raw.h<=0)old_raw=panel_raw_default(panel);
 auto a=geom::base(size,96);auto maxw=std::max(min.w,int(std::min<int64_t>(1100,(int64_t(work.right)-work.left)*96/int(dpi))));
 auto maxh=std::max(min.h,int(std::min<int64_t>(1100,(int64_t(work.bottom)-work.top)*96/int(dpi)-a.h+106)));
 return geom::Size{std::clamp(old_raw.w-std::clamp(dx,-100,100),min.w,maxw),
                   std::clamp(old_raw.h-std::clamp(dy,-100,100),min.h,maxh)};
}
class GeometryDebounce{
 std::optional<Geometry> pending_;uint64_t deadline_=0,generation_=0;
 public:
 bool stage(Geometry observed,uint64_t generation,uint64_t now,bool local_verified_gesture){
  if(!local_verified_gesture||!generation||now>UINT64_MAX-350)return false;pending_=std::move(observed);generation_=generation;deadline_=now+350;return true;
 }
 std::optional<Geometry> take(uint64_t generation,uint64_t now){
  if(!pending_)return {};if(generation!=generation_){pending_.reset();return {};}
  if(now<deadline_)return {};auto r=std::move(pending_);pending_.reset();return r;
 }
 void cancel(){pending_.reset();}
};
enum class ShortcutKind{disabled,chord,registered_key};
struct Shortcut{ShortcutKind kind=ShortcutKind::disabled;UINT modifiers=0,key=0;Text canonical;bool operator==(Shortcut const&)const=default;};
inline std::optional<Shortcut> shortcut_plan(Text raw,bool chat){
 auto normalized=ds::shortcut(std::move(raw),chat);if(!normalized)return {};
 if(normalized->empty())return Shortcut{};
 if(*normalized==L"Control+Alt+Shift")return chat?std::optional<Shortcut>(Shortcut{ShortcutKind::chord,0,0,*normalized}):std::nullopt;
 UINT modifiers=MOD_NOREPEAT;size_t p=0;Text key;
 for(;;){
  auto end=normalized->find(L'+',p);auto token=normalized->substr(p,end==Text::npos?end:end-p);
  if(end==Text::npos){key=token;break;}
  if(token==L"Control")modifiers|=MOD_CONTROL;else if(token==L"Alt")modifiers|=MOD_ALT;else if(token==L"Shift")modifiers|=MOD_SHIFT;else if(token==L"Super")modifiers|=MOD_WIN;else return {};
  p=end+1;
 }
 UINT vk=0;if(key.size()==1)vk=UINT(key[0]);else if(key.starts_with(L"F")){auto n=std::stoul(key.substr(1));if(n<1||n>24)return {};vk=VK_F1+UINT(n-1);}else return {};
 return Shortcut{ShortcutKind::registered_key,modifiers,vk,*normalized};
}
using ShortcutPair=std::array<Shortcut,2>;
inline std::optional<ShortcutPair> shortcut_pair(Text chat,Text voice){
 auto a=shortcut_plan(std::move(chat),true),b=shortcut_plan(std::move(voice),false);
 if(!a||!b||(a->kind!=ShortcutKind::disabled&&a->canonical==b->canonical))return {};
 return ShortcutPair{*a,*b};
}
// Exact privileged host HWND/thread context and known two fixed action IDs.
// Bridge supplies actual RegisterHotKey/UnregisterHotKey and verified
// modifier-chord implementation. Test fake API only, no global interception.
struct ShortcutApi{std::function<bool(uint32_t,UINT,UINT)> add;std::function<bool(uint32_t)> remove;std::function<bool(bool)> chord;};
struct ShortcutReceipt{bool applied=false,restored=false,diverged=false;};
inline bool exact_shortcut_owner(HWND window){
 DWORD pid=0;return window&&IsWindow(window)&&GetWindowThreadProcessId(window,&pid)==GetCurrentThreadId()&&pid==GetCurrentProcessId();
}
// Production seam: trusted host owner HWND and same-thread verified chord
// adapter only. Fixture never calls these actual global registration APIs.
inline ShortcutApi win32_shortcut_api(HWND owner,std::function<bool(bool)> trusted_chord){
 return {
  [owner](uint32_t id,UINT modifiers,UINT key){return exact_shortcut_owner(owner)&&(id==0x4440||id==0x4441)&&RegisterHotKey(owner,int(id),modifiers,key)!=FALSE;},
  [owner](uint32_t id){return exact_shortcut_owner(owner)&&(id==0x4440||id==0x4441)&&UnregisterHotKey(owner,int(id))!=FALSE;},
  [owner,chord=std::move(trusted_chord)](bool enable){return exact_shortcut_owner(owner)&&chord&&chord(enable);}
 };
}
class ShortcutRegistry{
 ShortcutApi api_;ShortcutPair active_{};bool known_=true;DWORD thread_=GetCurrentThreadId();
 bool remove(size_t i,Shortcut const& s){if(s.kind==ShortcutKind::disabled)return true;if(s.kind==ShortcutKind::chord)return api_.chord(false);return api_.remove(uint32_t(0x4440+i));}
 bool add(size_t i,Shortcut const& s){if(s.kind==ShortcutKind::disabled)return true;if(s.kind==ShortcutKind::chord)return api_.chord(true);return api_.add(uint32_t(0x4440+i),s.modifiers,s.key);}
 public:
 ShortcutRegistry(ShortcutApi api):api_(std::move(api)){if(!api_.add||!api_.remove||!api_.chord)known_=false;}
 ShortcutRegistry(ShortcutRegistry const&)=delete;ShortcutRegistry& operator=(ShortcutRegistry const&)=delete;
 bool known()const{return known_;}ShortcutPair current()const{return active_;}
 ShortcutReceipt close(bool exact_host_owner_verified){return apply(ShortcutPair{},exact_host_owner_verified);}
 ShortcutReceipt apply(ShortcutPair const& next,bool exact_host_owner_verified){
  ShortcutReceipt r;
  if(!exact_host_owner_verified||GetCurrentThreadId()!=thread_||!known_)return r;
  if(next==active_){r.applied=true;return r;}
  auto old=active_;std::array<bool,2> removed{},added{};bool removal_uncertain=false;
  try{
   for(size_t i=0;i<2;++i)if(!(old[i]==next[i])){removal_uncertain=true;if(!remove(i,old[i]))throw std::runtime_error("remove");removal_uncertain=false;removed[i]=true;}
   for(size_t i=0;i<2;++i)if(removed[i]){if(!add(i,next[i]))throw std::runtime_error("conflict");added[i]=true;}
   active_=next;r.applied=true;return r;
  }catch(...){
   bool restored=!removal_uncertain;
   // Reverse only exact changed members, retain unchanged registration.
   for(size_t i=0;i<2;++i)if(added[i])try{restored=remove(i,next[i])&&restored;}catch(...){restored=false;}
   for(size_t i=0;i<2;++i)if(removed[i])try{restored=add(i,old[i])&&restored;}catch(...){restored=false;}
   r.restored=restored;r.diverged=!restored;known_=restored;return r;
  }
 }
};
}
