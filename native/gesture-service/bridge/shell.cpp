// Native shell lifecycle stage. No avatar/pixel renderer, real profile, or
// network connection. Explicit app-owned intents only; Windows shell events
// may toggle local panels, never directly send chat or authorize actions.
#include "coordinator.cpp"
#include <sddl.h>
#include <shellapi.h>
#include <array>
namespace dotty_shell {
using namespace dotty_controller;
using std::wstring;using std::wstring_view;
enum class InstanceRole{blocked,primary,secondary};
struct Handle {
 HANDLE h=nullptr;
 Handle()=default;explicit Handle(HANDLE value):h(value){}
 Handle(Handle const&)=delete;Handle& operator=(Handle const&)=delete;
 Handle(Handle&& o)noexcept:h(o.h){o.h=nullptr;}
 Handle& operator=(Handle&& o)noexcept{if(this!=&o){reset();h=o.h;o.h=nullptr;}return *this;}
 ~Handle(){reset();}
 void reset(HANDLE value=nullptr){if(h&&h!=INVALID_HANDLE_VALUE)CloseHandle(h);h=value;}
 explicit operator bool()const{return h&&h!=INVALID_HANDLE_VALUE;}
};
std::optional<wstring> current_owner_sid(){
 Handle token;HANDLE h=nullptr;if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&h))return {};token.reset(h);
 DWORD n=0;GetTokenInformation(token.h,TokenUser,nullptr,0,&n);if(!n||n>65536)return {};
 vector<uint8_t> bytes(n);if(!GetTokenInformation(token.h,TokenUser,bytes.data(),n,&n))return {};
 auto user=reinterpret_cast<TOKEN_USER*>(bytes.data());if(!IsValidSid(user->User.Sid))return {};
 LPWSTR p=nullptr;if(!ConvertSidToStringSidW(user->User.Sid,&p)||!p)return {};
 wstring sid(p);LocalFree(p);return sid;
}
bool scope_ok(wstring_view scope){
 return scope.size()>=8&&scope.size()<=80&&scope.find_first_not_of(L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._-")==wstring_view::npos;
}
struct OwnerSecurity {
 PSECURITY_DESCRIPTOR descriptor=nullptr;SECURITY_ATTRIBUTES attrs{};
 OwnerSecurity()=default;OwnerSecurity(OwnerSecurity const&)=delete;OwnerSecurity& operator=(OwnerSecurity const&)=delete;
 ~OwnerSecurity(){if(descriptor)LocalFree(descriptor);}
 bool create(wstring const& sid){
  wstring sddl=L"D:P(A;;GA;;;SY)(A;;GA;;;"+sid+L")";
  if(!ConvertStringSecurityDescriptorToSecurityDescriptorW(sddl.c_str(),SDDL_REVISION_1,&descriptor,nullptr))return false;
  attrs={sizeof attrs,descriptor,FALSE};return true;
 }
};
class OwnerInstance {
 Handle mutex_,event_;
 InstanceRole role_=InstanceRole::blocked;
 wstring event_name_;
 public:
 InstanceRole role()const{return role_;}
 HANDLE wait_handle()const{return role_==InstanceRole::primary?event_.h:nullptr;}
 InstanceRole acquire(wstring_view scope,bool authorized_launch){
  // Scope is a fixed app-owned namespace (fixture supplies a fresh isolated
  // token). Local namespace is session scoped; the DACL permits only this
  // Windows user and SYSTEM. Same-user processes are not individually trusted.
  if(role_!=InstanceRole::blocked||!authorized_launch||!scope_ok(scope))return InstanceRole::blocked;
  auto sid=current_owner_sid();if(!sid)return InstanceRole::blocked;
  OwnerSecurity security;if(!security.create(*sid))return InstanceRole::blocked;
  wstring base=L"Local\\DottyNative."+*sid+L"."+wstring(scope);
  event_name_=base+L".wake";
  HANDLE mutex=CreateMutexW(&security.attrs,FALSE,(base+L".instance").c_str());
  if(!mutex)return InstanceRole::blocked;
  auto existed=GetLastError()==ERROR_ALREADY_EXISTS;
  if(existed){
   CloseHandle(mutex); // failed/secondary process never keeps singleton alive
   role_=InstanceRole::secondary;return role_;
  }
  mutex_.reset(mutex);
  HANDLE event=CreateEventW(&security.attrs,FALSE,FALSE,event_name_.c_str());
  auto event_existed=GetLastError()==ERROR_ALREADY_EXISTS;
  if(!event||event_existed){if(event)CloseHandle(event);mutex_.reset();return InstanceRole::blocked;}
  event_.reset(event);role_=InstanceRole::primary;return role_;
 }
 bool request_primary(bool explicit_local_launch){
  if(role_!=InstanceRole::secondary||!explicit_local_launch)return false;
  Handle event(OpenEventW(EVENT_MODIFY_STATE,FALSE,event_name_.c_str()));
  // Payload-free wake only; never send a command, route, text, file or consent.
  // If the original is still initializing or already exited, fail closed.
  return event&&SetEvent(event.h);
 }
 bool consume_wake(){return role_==InstanceRole::primary&&event_&&WaitForSingleObject(event_.h,0)==WAIT_OBJECT_0;}
};
// Production wrappers compile; hidden fixtures deliberately do not create a
// real notification icon or register a global shortcut on the user's desktop.
enum class PanelEvent{none,toggle_noactivate,menu};
constexpr UINT TrayMessage=WM_APP+0x71;
class TrayPort {
 NOTIFYICONDATAW data_{};bool registered_=false;
 public:
 ~TrayPort(){remove();}
 bool add(HWND hwnd,UINT id,HICON icon,bool primary,bool owner_enabled){
  if(registered_||!primary||!owner_enabled||!hwnd||!IsWindow(hwnd)||!id||id>0xffff||!icon)return false;
  data_={};data_.cbSize=sizeof data_;data_.hWnd=hwnd;data_.uID=id;data_.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP;
  data_.uCallbackMessage=TrayMessage;data_.hIcon=icon;wcscpy_s(data_.szTip,L"Dotty Native");
  if(!Shell_NotifyIconW(NIM_ADD,&data_))return false;
  data_.uVersion=NOTIFYICON_VERSION_4;
  if(!Shell_NotifyIconW(NIM_SETVERSION,&data_)){Shell_NotifyIconW(NIM_DELETE,&data_);return false;}
  registered_=true;return true;
 }
 void remove(){if(registered_){Shell_NotifyIconW(NIM_DELETE,&data_);registered_=false;}}
 static PanelEvent classify(UINT expected_id,WPARAM,LPARAM value,bool registered){
  if(!registered||HIWORD(value)!=expected_id)return PanelEvent::none;
  switch(LOWORD(value)){
   case NIN_SELECT:case NIN_KEYSELECT:case WM_LBUTTONUP:return PanelEvent::toggle_noactivate;
   case WM_CONTEXTMENU:return PanelEvent::menu;
   default:return PanelEvent::none;
  }
 }
 PanelEvent event(WPARAM w,LPARAM l)const{return classify(data_.uID,w,l,registered_);}
};
class HotkeyPort {
 HWND hwnd_=nullptr;int id_=0;UINT mods_=0,key_=0;
 public:
 ~HotkeyPort(){remove();}
 static bool safe(UINT mods,UINT key){
  constexpr UINT accepted=MOD_ALT|MOD_CONTROL|MOD_SHIFT|MOD_WIN|MOD_NOREPEAT;
  return !(mods&~accepted)&&(mods&(MOD_ALT|MOD_CONTROL|MOD_SHIFT|MOD_WIN))&&
     ((key>=VK_F1&&key<=VK_F24)||(key>=L'A'&&key<=L'Z')||(key>=L'0'&&key<=L'9'));
 }
 bool add(HWND hwnd,int id,UINT mods,UINT key,bool primary,bool owner_enabled){
  if(hwnd_||!hwnd||!IsWindow(hwnd)||id<1||id>0xbfff||!primary||!owner_enabled||!safe(mods,key))return false;
  if(!RegisterHotKey(hwnd,id,mods|MOD_NOREPEAT,key))return false;
  hwnd_=hwnd;id_=id;mods_=mods&~MOD_NOREPEAT;key_=key;return true;
 }
 void remove(){if(hwnd_){UnregisterHotKey(hwnd_,id_);hwnd_=nullptr;}}
 static bool matches(int id,UINT mods,UINT key,WPARAM w,LPARAM l,bool registered){
  return registered&&safe(mods,key)&&w==WPARAM(id)&&(LOWORD(l)&~MOD_NOREPEAT)==(mods&~MOD_NOREPEAT)&&HIWORD(l)==key;
 }
 bool event(WPARAM w,LPARAM l)const{return matches(id_,mods_,key_,w,l,hwnd_!=nullptr);}
};
// Shell never makes browser actions on tray/hotkey/wake. An explicit local
// Connect or Send intent can request lazy controller construction; actual
// sending still requires coordinator status and the original user draft.
enum class State{not_primary,dormant,opening,connected,closing,failed,quitting};
enum class Intent{hover,settings,second_instance,tray_toggle,hotkey_toggle,owner_connect,owner_send,owner_full_chat,restore_opt_in,sleep,quit};
enum class Effect{none,show_panel_noactivate,hide_panel,show_settings_noactivate,start_hidden_controller,show_original,review_required,close_controller,quit};
struct LocalFacts{bool trusted=false,owner_gesture=false,official_visible=false,draft=false,attachments=false,dialog=false;};
struct ShellSnapshot{State state=State::not_primary;bool panel=false,selected=false,opt_in=false;};
class ShellLifecycle {
 Coordinator& coordinator_;
 State state_=State::not_primary;
 bool panel_=false,selected_=false,opt_in_=false;
 uint64_t controller_=0;
 bool protected_state(LocalFacts f)const{
  auto snap=coordinator_.snapshot();
  if(f.official_visible||f.draft||f.attachments||f.dialog||snap.pending||snap.review_required||snap.marker_cleanup||
     (snap.transfer!=TransferPhase::empty&&snap.transfer!=TransferPhase::blocked))return true;
  if(state_==State::opening)return true;
  if(state_!=State::connected)return false;
  auto const& s=coordinator_.last_status();
  return !s||!s->connected||s->call!=Call::inactive||s->busy||s->draft||s->attachments||s->pending||s->working;
 }
 public:
 explicit ShellLifecycle(Coordinator& c):coordinator_(c){}
 ShellSnapshot snapshot()const{return {state_,panel_,selected_,opt_in_};}
 bool start(bool primary,bool owner_authorized){
  if(state_!=State::not_primary||!primary||!owner_authorized)return false;
  state_=State::dormant;return true;
 }
 bool select(wstring id,bool trusted_owner_settings,bool persisted_autoconnect){
  if((state_!=State::dormant&&state_!=State::failed)||!trusted_owner_settings||!coordinator_.select(std::move(id),true))return false;
  selected_=true;opt_in_=persisted_autoconnect;return true;
 }
 Effect event(Intent intent,LocalFacts f){
  if(state_==State::not_primary||state_==State::quitting||!f.trusted)return Effect::none;
  switch(intent){
   case Intent::hover:return Effect::none;
   case Intent::settings:
    if(!f.owner_gesture)return Effect::none;return Effect::show_settings_noactivate;
   case Intent::second_instance: // same-owner payload-free wake; not a chat action
    panel_=true;return Effect::show_panel_noactivate;
   case Intent::tray_toggle:case Intent::hotkey_toggle:
    if(!f.owner_gesture)return Effect::none;
    panel_=!panel_;return panel_?Effect::show_panel_noactivate:Effect::hide_panel;
   case Intent::restore_opt_in:
    if(!opt_in_||!selected_||state_!=State::dormant)return Effect::none;
    state_=State::opening;return Effect::start_hidden_controller;
   case Intent::owner_connect:case Intent::owner_send:case Intent::owner_full_chat:
    if(!f.owner_gesture)return Effect::none;
    if(!selected_)return Effect::show_original; // official UI selection, not implicit login
    if(state_==State::dormant||state_==State::failed){state_=State::opening;return Effect::start_hidden_controller;}
    if(state_==State::connected&&intent==Intent::owner_full_chat)return Effect::show_original;
    return Effect::none; // no retry, no automatic send when controller starts
   case Intent::sleep:
    if(!f.owner_gesture||state_!=State::connected)return Effect::none;
    if(protected_state(f))return Effect::review_required;
    state_=State::closing;return Effect::close_controller;
   case Intent::quit:
    if(!f.owner_gesture)return Effect::none;
    if(protected_state(f))return Effect::review_required;
    state_=State::quitting;return Effect::quit; // caller closes controller and singleton
  }
  return Effect::none;
 }
 bool controller_opened(uint64_t id,wstring nonce){
  if(state_!=State::opening||!selected_||!coordinator_.attach(id,std::move(nonce)))return false;
  controller_=id;state_=State::connected;return true;
 }
 void controller_failed(){
  if(state_==State::opening){state_=State::failed;controller_=0;}
 }
 bool controller_lost(uint64_t id,bool crash){
  if(!controller_||id!=controller_||!coordinator_.lost(id,crash))return false;
  controller_=0;if(state_!=State::quitting)state_=crash?State::failed:State::dormant;return true;
 }
};
}
