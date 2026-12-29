// COMPILE-ONLY wiring. Never linked or invoked by synthetic tests.
// Preview's current deny-only handler remains production default.
#define NOMINMAX
#include <windows.h>
#include <WebView2.h>
#include <wrl.h>
#include <filesystem>
#include <memory>
#include <vector>
#include <limits>
#include "permission_policy.hpp"
using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;
namespace dotty_official_permission {
enum class Role {official_remote,local_private};
struct Hooks {
 // All callbacks owned by trusted STA native host, not renderer. Snapshot
 // must derive from verified Coordinator and actual OS status, not page input.
 std::function<Context()> snapshot;
 Persist persist;
 std::function<bool(uint64_t)> queue_prompt; // enqueue only, outside COM actual UI prompt
 std::function<void()> queue_stop_or_close;  // enqueue only, no reentrant destruction
};
static wstring take(LPWSTR p){wstring value=p?p:L"";if(p)CoTaskMemFree(p);return value;}
static bool within(std::filesystem::path const& path,std::filesystem::path const& root){
 auto a=path.begin(),b=root.begin();for(;b!=root.end();++b,++a){if(a==path.end()||_wcsicmp(a->c_str(),b->c_str())!=0)return false;}return a!=path.end();
}
static bool force_deny(ICoreWebView2PermissionRequestedEventArgs* args){
 if(!args)return false;
 bool state_ok=SUCCEEDED(args->put_State(COREWEBVIEW2_PERMISSION_STATE_DENY));
 ComPtr<ICoreWebView2PermissionRequestedEventArgs3> a3;BOOL saves=TRUE;COREWEBVIEW2_PERMISSION_STATE state=COREWEBVIEW2_PERMISSION_STATE_DEFAULT;
 bool save_ok=SUCCEEDED(args->QueryInterface(IID_PPV_ARGS(a3.GetAddressOf())))&&a3&&SUCCEEDED(a3->put_SavesInProfile(FALSE))&&
    SUCCEEDED(a3->get_SavesInProfile(&saves))&&!saves;
 return state_ok&&save_ok&&SUCCEEDED(args->get_State(&state))&&state==COREWEBVIEW2_PERMISSION_STATE_DENY;
}
class PermissionEvents : public std::enable_shared_from_this<PermissionEvents> {
 struct Frame {
  ComPtr<ICoreWebView2Frame3> permissions;ComPtr<ICoreWebView2Frame6> screens;
  EventRegistrationToken p{},s{};bool p_added=false,s_added=false;
 };
 struct Pending {
  ComPtr<ICoreWebView2PermissionRequestedEventArgs> args;
  ComPtr<ICoreWebView2Deferral> deferral;
  uint64_t request=0;
 };
 ComPtr<ICoreWebView2> web_;ComPtr<ICoreWebView2_4> frames_;ComPtr<ICoreWebView2_27> screens_;
 Role role_;std::filesystem::path udf_;wstring expected_profile_;Hooks hooks_;
 std::shared_ptr<Policy> policy_;std::optional<Pending> pending_;std::vector<Frame> guarded_;
 EventRegistrationToken permission_token_{},frame_token_{},screen_token_{},nav_token_{},source_token_{};
 bool permission_added_=false,frame_added_=false,screen_added_=false,nav_added_=false,source_added_=false;
 bool attached_=false,profile_audit_ok_=false,frame_coverage_=false,faulted_=false,trial_enabled_=false;
 DWORD thread_=GetCurrentThreadId();uint64_t next_request_=0;
 bool on_thread()const{return GetCurrentThreadId()==thread_;}
 void fail_closed(){
  faulted_=true;frame_coverage_=false;if(policy_)policy_->invalidate();
  try{if(hooks_.queue_stop_or_close)hooks_.queue_stop_or_close();}catch(...){}
 }
 bool deny(ICoreWebView2PermissionRequestedEventArgs* args){return force_deny(args);}
 bool allow(ICoreWebView2PermissionRequestedEventArgs* args){
  // Read back nonpersist on the SAME args before and after the allowed state.
  ComPtr<ICoreWebView2PermissionRequestedEventArgs3> a3;BOOL saves=TRUE;COREWEBVIEW2_PERMISSION_STATE value=COREWEBVIEW2_PERMISSION_STATE_DEFAULT;
  if(!args||FAILED(args->QueryInterface(IID_PPV_ARGS(a3.GetAddressOf())))||!a3||
     FAILED(a3->get_SavesInProfile(&saves))||saves||
     FAILED(args->put_State(COREWEBVIEW2_PERMISSION_STATE_ALLOW))||FAILED(args->get_State(&value))||value!=COREWEBVIEW2_PERMISSION_STATE_ALLOW||
     FAILED(a3->get_SavesInProfile(&saves))||saves){
     deny(args);fail_closed();return false;
  }
  return true;
 }
 bool profile_matches(ComPtr<ICoreWebView2Profile>* out=nullptr){
  try{
   ComPtr<ICoreWebView2_13>w13;ComPtr<ICoreWebView2Profile> p;
   if(!web_||FAILED(web_.As(&w13))||!w13||FAILED(w13->get_Profile(&p))||!p)return false;
   LPWSTR name=nullptr,path=nullptr;BOOL priv=FALSE;
   if(FAILED(p->get_ProfileName(&name))||!name)return false;
   auto n=take(name);if(n!=expected_profile_||FAILED(p->get_IsInPrivateModeEnabled(&priv))||
      ((priv!=FALSE)!=(role_==Role::local_private)))return false;
   if(FAILED(p->get_ProfilePath(&path))||!path)return false;
   auto actual=std::filesystem::path(take(path));
   if(!actual.is_absolute()||!std::filesystem::is_directory(actual)||!within(std::filesystem::weakly_canonical(actual),std::filesystem::weakly_canonical(udf_)))return false;
   if(out)*out=p;return true;
  }catch(...){return false;}
 }
 Context context(){
  Context c;try{if(hooks_.snapshot)c=hooks_.snapshot();}catch(...){return {};}
  LPWSTR p=nullptr;if(web_&&SUCCEEDED(web_->get_Source(&p))&&p)c.source=take(p);else c.source.clear();
  c.profile_verified=c.profile_verified&&profile_matches();
  c.no_saved_permissions=c.no_saved_permissions&&profile_audit_ok_;
  c.frame_coverage=c.frame_coverage&&frame_coverage_;
  c.enabled=c.enabled&&trial_enabled_&&attached_&&!faulted_&&role_==Role::official_remote&&on_thread();
  return c;
 }
 void finish_pending(bool accepted){
  if(!pending_)return;
  Pending p=std::move(*pending_);pending_.reset();
  if(!accepted&&!deny(p.args.Get()))fail_closed();
  if(p.deferral&&FAILED(p.deferral->Complete()))fail_closed();
 }
 void stop_only(){
  finish_pending(false);if(policy_){policy_->invalidate();if(policy_->owner())try{if(hooks_.queue_stop_or_close)hooks_.queue_stop_or_close();}catch(...){}}
 }
 bool frame_created(ICoreWebView2FrameCreatedEventArgs* args){
  if(!on_thread()||!args||guarded_.size()>=128)return false;
  ComPtr<ICoreWebView2Frame> frame;Frame f;
  if(FAILED(args->get_Frame(&frame))||!frame||FAILED(frame.As(&f.permissions))||!f.permissions||FAILED(frame.As(&f.screens))||!f.screens)return false;
  std::weak_ptr<PermissionEvents> weak=shared_from_this();
  auto pd=Callback<ICoreWebView2FramePermissionRequestedEventHandler>([weak](ICoreWebView2Frame*,ICoreWebView2PermissionRequestedEventArgs2* a)->HRESULT{
   // This is synchronous BEFORE ANY deferral: iframe and descendants denied.
   auto self=weak.lock();if(!a)return E_FAIL;
   bool handled=SUCCEEDED(a->put_Handled(TRUE));
   if(!self){force_deny(a);return E_ACCESSDENIED;}
   if(!self->deny(a)||!handled){self->fail_closed();return E_ACCESSDENIED;}
   return S_OK;
  });
  auto sd=Callback<ICoreWebView2FrameScreenCaptureStartingEventHandler>([weak](ICoreWebView2Frame*,ICoreWebView2ScreenCaptureStartingEventArgs* a)->HRESULT{
   auto self=weak.lock();if(!self||!a)return E_FAIL;
   if(FAILED(a->put_Cancel(TRUE))||FAILED(a->put_Handled(TRUE))){self->fail_closed();return E_ACCESSDENIED;}return S_OK;
  });
  if(FAILED(f.permissions->add_PermissionRequested(pd.Get(),&f.p)))return false;
  f.p_added=true;
  if(FAILED(f.screens->add_ScreenCaptureStarting(sd.Get(),&f.s))){f.permissions->remove_PermissionRequested(f.p);return false;}
  f.s_added=true;guarded_.push_back(std::move(f));return true;
 }
 HRESULT event(ICoreWebView2* sender,ICoreWebView2PermissionRequestedEventArgs* args){
  if(!deny(args)){fail_closed();return E_ACCESSDENIED;}
  if(!on_thread()||sender!=web_.Get()||!policy_||role_!=Role::official_remote||!trial_enabled_||faulted_||!profile_audit_ok_||!frame_coverage_)return S_OK;
  COREWEBVIEW2_PERMISSION_KIND kind=COREWEBVIEW2_PERMISSION_KIND_UNKNOWN_PERMISSION;
  LPWSTR raw=nullptr;ComPtr<ICoreWebView2PermissionRequestedEventArgs2>a2;BOOL handled=TRUE;
  if(FAILED(args->get_PermissionKind(&kind))||kind!=COREWEBVIEW2_PERMISSION_KIND_MICROPHONE||
     FAILED(args->QueryInterface(IID_PPV_ARGS(a2.GetAddressOf())))||!a2||FAILED(a2->get_Handled(&handled))||handled||
     FAILED(args->get_Uri(&raw))||!raw)return S_OK;
  auto uri=take(raw);auto c=context();
  // Frame3 child and descendant deny handler marks Handled before root; only
  // under complete pre-navigation coverage may root event be treated top.
  if(next_request_>=9007199254740991ULL)return S_OK;
  Event e{c.controller,c.generation,++next_request_,Kind::microphone,std::move(uri),true,true,true};
  auto decision=policy_->request(c,e);
  if(decision==Decision::allow){if(!allow(args))policy_->stop();return S_OK;}
  if(decision!=Decision::ask)return S_OK;
  ComPtr<ICoreWebView2Deferral> deferral;
  if(pending_||FAILED(args->GetDeferral(&deferral))||!deferral){policy_->stop();return S_OK;}
  pending_=Pending{args,deferral,e.request};
  bool enqueued=false;try{enqueued=hooks_.queue_prompt&&hooks_.queue_prompt(e.request);}catch(...){}
  if(!enqueued){policy_->stop();finish_pending(false);try{if(hooks_.queue_stop_or_close)hooks_.queue_stop_or_close();}catch(...){}}
  return S_OK;
 }
 // Before ANY navigation, including first official sign-in. No audit on a
 // live unrelated profile, no default profile fallback, no cookie access.
 bool install(){
  if(!on_thread()||!web_||udf_.empty()||!udf_.is_absolute()||!safe_key(expected_profile_)||
     !std::filesystem::is_directory(udf_)||!profile_matches())return false;
  LPWSTR src=nullptr;if(FAILED(web_->get_Source(&src)))return false;
  auto source=take(src);if(!source.empty()&&source!=L"about:blank")return false;
  std::weak_ptr<PermissionEvents> weak=shared_from_this();
  auto perm=Callback<ICoreWebView2PermissionRequestedEventHandler>([weak](ICoreWebView2* w,ICoreWebView2PermissionRequestedEventArgs* a)->HRESULT{
   auto self=weak.lock();if(!self){force_deny(a);return E_ACCESSDENIED;}
   try{return self->event(w,a);}catch(...){self->deny(a);self->fail_closed();return E_ACCESSDENIED;}
  });
  if(FAILED(web_->add_PermissionRequested(perm.Get(),&permission_token_)))return false;permission_added_=true;
  auto fc=Callback<ICoreWebView2FrameCreatedEventHandler>([weak](ICoreWebView2* w,ICoreWebView2FrameCreatedEventArgs* a)->HRESULT{
   auto self=weak.lock();if(!self)return E_ACCESSDENIED;
   try{if(w!=self->web_.Get()||!self->frame_created(a)){self->fail_closed();return E_ACCESSDENIED;}}catch(...){self->fail_closed();return E_ACCESSDENIED;}return S_OK;
  });
  if(FAILED(web_.As(&frames_))||!frames_||FAILED(frames_->add_FrameCreated(fc.Get(),&frame_token_)))return false;frame_added_=true;
  auto sd=Callback<ICoreWebView2ScreenCaptureStartingEventHandler>([weak](ICoreWebView2*,ICoreWebView2ScreenCaptureStartingEventArgs* a)->HRESULT{
   auto self=weak.lock();if(!a)return E_ACCESSDENIED;
   if(FAILED(a->put_Cancel(TRUE))||FAILED(a->put_Handled(TRUE))){if(self)self->fail_closed();return E_ACCESSDENIED;}return S_OK;
  });
  if(FAILED(web_.As(&screens_))||!screens_||FAILED(screens_->add_ScreenCaptureStarting(sd.Get(),&screen_token_)))return false;screen_added_=true;
  auto nav=Callback<ICoreWebView2NavigationStartingEventHandler>([weak](ICoreWebView2*,ICoreWebView2NavigationStartingEventArgs* a)->HRESULT{
   auto self=weak.lock();if(!self||!a){if(a)a->put_Cancel(TRUE);return E_ACCESSDENIED;}
   if(!self->ready_for_navigation()){a->put_Cancel(TRUE);return S_OK;}
   self->stop_only();return S_OK;
  });
  if(FAILED(web_->add_NavigationStarting(nav.Get(),&nav_token_)))return false;nav_added_=true;
  // Same-document SPA/source changes also revoke old generation. Do not rely
  // solely on NavigationStarting to invalidate a running call.
  auto source_changed=Callback<ICoreWebView2SourceChangedEventHandler>([weak](ICoreWebView2*,ICoreWebView2SourceChangedEventArgs*)->HRESULT{
   auto self=weak.lock();if(!self)return E_ACCESSDENIED;self->stop_only();return S_OK;
  });
  if(FAILED(web_->add_SourceChanged(source_changed.Get(),&source_token_)))return false;source_added_=true;frame_coverage_=true;attached_=true;
  // Audit before navigation: any existing non-default browser permission
  // could bypass PermissionRequested. Deny navigation if audit missing/nonempty.
  ComPtr<ICoreWebView2Profile> p;ComPtr<ICoreWebView2Profile4> p4;
  if(!profile_matches(&p)||FAILED(p.As(&p4))||!p4)return false;
  auto audit=Callback<ICoreWebView2GetNonDefaultPermissionSettingsCompletedHandler>([weak](HRESULT hr,ICoreWebView2PermissionSettingCollectionView* result)->HRESULT{
   auto self=weak.lock();if(!self)return E_ACCESSDENIED;UINT32 count=1;
   if(!self->on_thread()||FAILED(hr)||!result||FAILED(result->get_Count(&count))||count!=0){self->fail_closed();return E_ACCESSDENIED;}
   self->profile_audit_ok_=true;return S_OK;
  });
  return SUCCEEDED(p4->GetNonDefaultPermissionSettings(audit.Get()));
 }
 explicit PermissionEvents(ICoreWebView2* web,Role role,std::filesystem::path udf,wstring profile,Hooks hooks,bool enable_trial):
  web_(web),role_(role),udf_(std::move(udf)),expected_profile_(std::move(profile)),hooks_(std::move(hooks)),trial_enabled_(enable_trial){}
public:
 static std::shared_ptr<PermissionEvents> attach_before_navigation(ICoreWebView2* web,Role role,std::filesystem::path dedicated_udf,wstring expected_profile,Hooks hooks,bool enable_mic_trial=false){
  auto self=std::shared_ptr<PermissionEvents>(new PermissionEvents(web,role,std::move(dedicated_udf),std::move(expected_profile),std::move(hooks),enable_mic_trial));
  try{if(self->install())return self;}catch(...){}
  self->fail_closed();return self; // caller MUST NOT navigate failed attachment; close exact controller
 }
 bool ready_for_navigation()const{return on_thread()&&attached_&&frame_coverage_&&profile_audit_ok_&&!faulted_;}
 bool bind_verified_route(Binding binding,std::shared_ptr<Policy> combined_policy){
  if(!ready_for_navigation()||role_!=Role::official_remote||!trial_enabled_||(policy_&&policy_->owner())||!combined_policy||combined_policy->owner()||!combined_policy->matches_binding(binding))return false;
  auto c=context();if(!c.enabled||!c.route_verified||!c.profile_verified||c.source!=binding.route||c.controller!=binding.controller||
     c.generation!=binding.generation||c.scope!=binding.scope||c.principal!=binding.principal||c.profile!=binding.profile||c.selected_id!=binding.selected_id||
     !valid_binding(binding))return false;
  policy_=std::move(combined_policy);return true;
 }
 bool trusted_arm_call(uint64_t gesture,bool verified_desktop_gesture){
  return policy_&&policy_->arm(context(),gesture,verified_desktop_gesture);
 }
 bool trusted_prompt_result(uint64_t request,bool accepted,bool remember,bool verified_desktop_prompt){
  if(!on_thread()||!pending_||pending_->request!=request||!policy_)return false;
  // Same args default-denied and nonpersistent, revalidate current context.
  if(!deny(pending_->args.Get())){policy_->stop();finish_pending(false);fail_closed();return false;}
  auto d=policy_->resolve(context(),request,accepted,remember,verified_desktop_prompt);
  bool ok=d==Decision::allow&&allow(pending_->args.Get());
  if(!ok&&d==Decision::allow)policy_->stop();
  finish_pending(ok);if(!ok&&policy_->owner())try{if(hooks_.queue_stop_or_close)hooks_.queue_stop_or_close();}catch(...){}return ok;
 }
 void stop_call(){if(!on_thread())return;finish_pending(false);if(policy_){policy_->stop();if(policy_->owner())try{if(hooks_.queue_stop_or_close)hooks_.queue_stop_or_close();}catch(...){}}}
 bool revoke(){if(!on_thread()||!policy_)return false;stop_call();return policy_->revoke();}
 bool confirmed_call_closed(uint64_t ticket,bool actual_track_or_controller_closed,uint64_t now){return on_thread()&&policy_&&policy_->confirm_closed(ticket,actual_track_or_controller_closed,now);}
 uint64_t owned_ticket()const{return policy_?policy_->owner():0;}
 // Owner must call on its STA, with controller actually being closed. No
 // detach while real capture ownership remains unconfirmed.
 bool detach_after_controller_closed(){
  if(!on_thread()||owned_ticket()!=0)return false;
  finish_pending(false);bool ok=true;
  for(auto& f:guarded_){if(f.p_added&&FAILED(f.permissions->remove_PermissionRequested(f.p)))ok=false;if(f.s_added&&FAILED(f.screens->remove_ScreenCaptureStarting(f.s)))ok=false;}guarded_.clear();
  if(source_added_&&FAILED(web_->remove_SourceChanged(source_token_)))ok=false;
  if(nav_added_&&FAILED(web_->remove_NavigationStarting(nav_token_)))ok=false;
  if(screen_added_&&FAILED(screens_->remove_ScreenCaptureStarting(screen_token_)))ok=false;
  if(frame_added_&&FAILED(frames_->remove_FrameCreated(frame_token_)))ok=false;
  if(permission_added_&&FAILED(web_->remove_PermissionRequested(permission_token_)))ok=false;
  attached_=false;profile_audit_ok_=false;frame_coverage_=false;policy_.reset();
  screens_.Reset();frames_.Reset();web_.Reset();return ok;
 }
};
// Explicit named profile options for future official login. The caller must
// create a dedicated verified UDF, not browse or copy existing browser data.
// Same normal name+UDF across launches preserves only its own login session;
// local UI is a different named InPrivate profile or a separate environment.
HRESULT make_preview_profile_options(ICoreWebView2Environment* environment,Role role,ICoreWebView2ControllerOptions** options){
 if(!environment||!options)return E_POINTER;*options=nullptr;
 ComPtr<ICoreWebView2Environment10> env;ComPtr<ICoreWebView2ControllerOptions> result;
 HRESULT hr=environment->QueryInterface(IID_PPV_ARGS(env.GetAddressOf()));if(FAILED(hr)||!env)return E_NOINTERFACE;
 hr=env->CreateCoreWebView2ControllerOptions(&result);if(FAILED(hr)||!result)return E_FAIL;
 hr=result->put_ProfileName(role==Role::official_remote?L"DottyOfficial":L"DottyLocalPreview");if(FAILED(hr))return hr;
 hr=result->put_IsInPrivateModeEnabled(role==Role::local_private?TRUE:FALSE);if(FAILED(hr))return hr;
 *options=result.Detach();return S_OK;
}
// Compile-only public preview entry deliberately never enables microphone.
// Future interactive trial is separately authorized and not part of this ABI.
std::shared_ptr<PermissionEvents> attach_preview_default_deny(ICoreWebView2* web,Role role,std::filesystem::path dedicated_udf,Hooks hooks){
 return PermissionEvents::attach_before_navigation(web,role,std::move(dedicated_udf),
      role==Role::official_remote?L"DottyOfficial":L"DottyLocalPreview",std::move(hooks),false);
}
} // namespace
