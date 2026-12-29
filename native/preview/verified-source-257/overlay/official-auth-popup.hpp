#pragma once
// Include AFTER webview_permission.cpp (canonical same-TU class definitions).
#include "auth-popup-policy.hpp"
#include "auth-popup-retirement.hpp"
#include <vector>
#include "navigation-diagnostic.hpp"
#include <wrl.h>
#include <WebView2.h>
#include <filesystem>
#include <functional>
#include <memory>
#include <thread>
namespace dotty_auth_popup {
using Microsoft::WRL::ComPtr;
using Microsoft::WRL::Callback;
inline bool same_identity(IUnknown* a,IUnknown* b){if(!a||!b)return false;ComPtr<IUnknown>x,y;return SUCCEEDED(a->QueryInterface(IID_PPV_ARGS(x.GetAddressOf())))&&SUCCEEDED(b->QueryInterface(IID_PPV_ARGS(y.GetAddressOf())))&&x.Get()==y.Get();}
inline std::wstring take(LPWSTR p){if(!p)return {};std::wstring x(p);CoTaskMemFree(p);return x;}
inline bool source(ICoreWebView2* w,std::wstring& result){LPWSTR p=nullptr;if(!w||FAILED(w->get_Source(&p))){if(p)CoTaskMemFree(p);return false;}result=take(p);return true;}
struct Context {
 bool native_setup_authorized{},visible_setup{};uint64_t setup_epoch{};
};
// Host owns top-level HWND creation/destruction and calls tick on existing STA
// timer. make_blank_host returns newly created dedicated hidden window, never
// local mascot, never source HWND, never browser tab. show is explicit setup UI
// only; NO automatic login, script execution, credential inspection or transfer.
struct PopupHooks {
 std::function<Context()> current;
 std::function<HWND()> make_blank_host;
 std::function<bool(HWND)> show;
 std::function<bool(HWND)> close_window; // exact native window disappearance receipt
 std::function<void(dotty_nav_diagnostic::Destination,dotty_nav_diagnostic::Provider)> blocked;
 std::function<void(bool definitive)> google_unavailable; // warning always; true only exact successful refusal
 std::function<void()> unavailable; // generic status only, no URI/error payload
};
class OfficialAuthPopup final:public std::enable_shared_from_this<OfficialAuthPopup> {
 using Permission=dotty_official_permission::PermissionEvents;
 std::thread::id thread_=std::this_thread::get_id();
 ComPtr<ICoreWebView2Environment> env_;ComPtr<ICoreWebView2> opener_,target_;ComPtr<ICoreWebView2Controller> controller_;
 ComPtr<ICoreWebView2NewWindowRequestedEventArgs> args_;ComPtr<ICoreWebView2Deferral> deferral_;ComPtr<ICoreWebView2_4> target4_;ComPtr<ICoreWebView2_18> target18_;
 std::shared_ptr<Permission> deny_;std::filesystem::path udf_;PopupHooks hooks_;HWND hwnd_{};
 EventRegistrationToken nav_{},changed_{},nested_{},download_{},close_{},failed_{},scheme_{};bool nav_added_{},changed_added_{},nested_added_{},download_added_{},close_added_{},failed_added_{},scheme_added_{};
 uint64_t epoch_{},pending_until_{},active_until_{};bool requested_{},creating_{},assigned_{},close_requested_{},dead_{},blank_pending_{},seen_remote_{};
 Retirement retirement_;std::vector<ComPtr<ICoreWebView2Controller>> unexpected_controllers_;bool closing_{},cleaning_{},shutdown_requested_{},retirement_notified_{};unsigned close_attempts_{};uint64_t retry_at_{};
 bool on_thread()const{return std::this_thread::get_id()==thread_;}
 Context context()const{try{return hooks_.current?hooks_.current():Context{};}catch(...){return {};}}
 bool fresh()const{const auto c=context();return !dead_&&!closing_&&!shutdown_requested_&&c.native_setup_authorized&&c.visible_setup&&c.setup_epoch&&c.setup_epoch==epoch_;}
 bool notify(){try{if(hooks_.unavailable)hooks_.unavailable();}catch(...){}return false;}
 bool profile(ICoreWebView2* web,std::wstring* path=nullptr)const{ComPtr<ICoreWebView2_13> w13;ComPtr<ICoreWebView2Profile> p;ComPtr<ICoreWebView2_2> w2;ComPtr<ICoreWebView2Environment> env;
  if(!web||FAILED(web->QueryInterface(IID_PPV_ARGS(w13.GetAddressOf())))||FAILED(w13->get_Profile(p.GetAddressOf()))||!p||FAILED(web->QueryInterface(IID_PPV_ARGS(w2.GetAddressOf())))||FAILED(w2->get_Environment(env.GetAddressOf()))||!same_identity(env.Get(),env_.Get()))return false;
  LPWSTR n=nullptr,where=nullptr;BOOL priv=TRUE;if(FAILED(p->get_ProfileName(&n))){if(n)CoTaskMemFree(n);return false;}auto name=take(n);
  if(name!=L"DottyOfficial"||FAILED(p->get_IsInPrivateModeEnabled(&priv))||priv||FAILED(p->get_ProfilePath(&where))){if(where)CoTaskMemFree(where);return false;}auto actual=take(where);
  if(actual.empty())return false;if(path)*path=std::move(actual);return true;
 }
 bool same_profile()const{std::wstring a,b;return profile(opener_.Get(),&a)&&profile(target_.Get(),&b)&&a==b;}
 bool finish_deferral(bool allow){bool ok=true;if(args_){if(!allow&&FAILED(args_->put_Handled(TRUE)))ok=false;args_.Reset();}if(deferral_){const auto hr=deferral_->Complete();ok=ok&&SUCCEEDED(hr);retirement_.settle_deferral(ok);deferral_.Reset();}else if(retirement_.deferral_pending())retirement_.fault();if(!ok)retirement_.fault();return ok;}
 // Keep exact target/deny handlers until actual Close succeeds. A pending
 // controller creation callback is not retired even if deferral was canceled.
 // No new popup, automatic reset, official release or auth return while the
 // owner is closing or any receipt is uncertain.
 bool cleanup(){if(!on_thread()||cleaning_||close_attempts_!=0)return false;closing_=true;cleaning_=true;struct Guard{bool& x;~Guard(){x=false;}}guard{cleaning_};close_requested_=true;
  finish_deferral(false);if(hwnd_&&IsWindow(hwnd_))ShowWindow(hwnd_,SW_HIDE);if(controller_)controller_->put_IsVisible(FALSE);
  if(retirement_.creation_pending())return false;
  if(controller_){if(close_attempts_>=1)return false;const auto hr=controller_->Close();retirement_.close_controller(SUCCEEDED(hr));if(FAILED(hr)){++close_attempts_;retry_at_=GetTickCount64()+1000;if(!retirement_notified_){retirement_notified_=true;notify();}return false;}}
  if(retirement_.controller_pending()){retirement_.fault();return false;}
  // Only here is actual controller closure proved. Removal after successful
  // Close may itself report a closed-object HRESULT; it cannot re-open it.
  if(target_){if(nav_added_)target_->remove_NavigationStarting(nav_);if(changed_added_)target_->remove_SourceChanged(changed_);if(nested_added_)target_->remove_NewWindowRequested(nested_);if(download_added_&&target4_)target4_->remove_DownloadStarting(download_);if(close_added_)target_->remove_WindowCloseRequested(close_);if(failed_added_)target_->remove_ProcessFailed(failed_);if(scheme_added_&&target18_)target18_->remove_LaunchingExternalUriScheme(scheme_);}
  nav_added_=changed_added_=nested_added_=download_added_=close_added_=failed_added_=scheme_added_=false;blank_pending_=seen_remote_=false;
  if(deny_){deny_->detach_after_controller_closed();deny_.reset();}target18_.Reset();target4_.Reset();target_.Reset();controller_.Reset();
  if(hwnd_){bool closed=!IsWindow(hwnd_);if(!closed)try{closed=hooks_.close_window&&hooks_.close_window(hwnd_)&&!IsWindow(hwnd_);}catch(...){}retirement_.close_window(closed);if(!closed){close_attempts_=1;retry_at_=GetTickCount64()+1000;if(!retirement_notified_){retirement_notified_=true;notify();}return false;}hwnd_=nullptr;}
  if(!retirement_.retired()){close_attempts_=1;if(!retirement_notified_){retirement_notified_=true;notify();}return false;}
  creating_=assigned_=close_requested_=closing_=false;pending_until_=active_until_=retry_at_=0;close_attempts_=0;retirement_notified_=false;
  if(shutdown_requested_){dead_=true;opener_.Reset();env_.Reset();}return true;
 }
 bool install_target(){if(!on_thread()||!target_||!same_profile())return false;std::wstring uri;if(!source(target_.Get(),uri)||(!uri.empty()&&uri!=L"about:blank"))return false;
  ComPtr<ICoreWebView2Settings> settings;if(FAILED(target_->get_Settings(settings.GetAddressOf()))||!settings||FAILED(settings->put_IsWebMessageEnabled(FALSE))||FAILED(settings->put_AreHostObjectsAllowed(FALSE))||FAILED(settings->put_AreDevToolsEnabled(FALSE))||FAILED(settings->put_AreDefaultContextMenusEnabled(FALSE)))return false;
  auto w=weak_from_this();dotty_official_permission::Hooks permission_hooks;permission_hooks.queue_stop_or_close=[w](){if(auto self=w.lock())self->close_requested_=true;};
  deny_=dotty_official_permission::attach_preview_default_deny(target_.Get(),dotty_official_permission::Role::official_remote,udf_,std::move(permission_hooks));if(!deny_)return false;
  auto nav=Callback<ICoreWebView2NavigationStartingEventHandler>([w](ICoreWebView2* sender,ICoreWebView2NavigationStartingEventArgs* e)->HRESULT{
   auto s=w.lock();LPWSTR u=nullptr;if(!e)return E_POINTER;bool scoped=s&&s->on_thread()&&same_identity(sender,s->target_.Get())&&s->assigned_&&s->fresh();bool ok=scoped&&SUCCEEDED(e->get_Uri(&u))&&u;auto count=u?wcsnlen_s(u,8193):0;auto category=!ok?dotty_nav_diagnostic::Destination::uri_missing:count>8192?dotty_nav_diagnostic::Destination::length:dotty_nav_diagnostic::blocked(std::wstring_view(u,count));std::wstring url;if(ok&&count<=8192)url.assign(u,count);if(u)CoTaskMemFree(u);if(count>8192)ok=false;if(ok&&url==L"about:blank"&&s->blank_pending_&&!s->seen_remote_){s->blank_pending_=false;return S_OK;}if(!ok||!allowed(url)){auto canceled=e->put_Cancel(TRUE);if(s){s->close_requested_=true;if(scoped&&dotty_nav_diagnostic::provider(url)==dotty_nav_diagnostic::Provider::google){if(s->hooks_.google_unavailable)s->hooks_.google_unavailable(SUCCEEDED(canceled));}else if(scoped&&s->hooks_.blocked)s->hooks_.blocked(category,s->current_provider());}return canceled;}s->seen_remote_=true;s->blank_pending_=false;return S_OK;});
  if(FAILED(target_->add_NavigationStarting(nav.Get(),&nav_)))return false;nav_added_=true;
  auto ch=Callback<ICoreWebView2SourceChangedEventHandler>([w](ICoreWebView2* sender,ICoreWebView2SourceChangedEventArgs*)->HRESULT{if(auto s=w.lock()){std::wstring u;if(!same_identity(sender,s->target_.Get())||!source(sender,u)||(!u.empty()&&!allowed(u)&&(u!=L"about:blank"||s->seen_remote_)))s->close_requested_=true;}return S_OK;});
  if(FAILED(target_->add_SourceChanged(ch.Get(),&changed_)))return false;changed_added_=true;
  auto nest=Callback<ICoreWebView2NewWindowRequestedEventHandler>([](ICoreWebView2*,ICoreWebView2NewWindowRequestedEventArgs* e)->HRESULT{return e?e->put_Handled(TRUE):E_POINTER;});
  if(FAILED(target_->add_NewWindowRequested(nest.Get(),&nested_)))return false;nested_added_=true;
  auto dl=Callback<ICoreWebView2DownloadStartingEventHandler>([](ICoreWebView2*,ICoreWebView2DownloadStartingEventArgs* e)->HRESULT{if(!e)return E_POINTER;e->put_Handled(TRUE);return e->put_Cancel(TRUE);});
  if(FAILED(target_.As(&target4_))||FAILED(target4_->add_DownloadStarting(dl.Get(),&download_)))return false;download_added_=true;
  auto cls=Callback<ICoreWebView2WindowCloseRequestedEventHandler>([w](ICoreWebView2*,IUnknown*)->HRESULT{if(auto s=w.lock())s->close_requested_=true;return S_OK;});
  if(FAILED(target_->add_WindowCloseRequested(cls.Get(),&close_)))return false;close_added_=true;
  auto fail=Callback<ICoreWebView2ProcessFailedEventHandler>([w](ICoreWebView2*,ICoreWebView2ProcessFailedEventArgs*)->HRESULT{if(auto s=w.lock())s->close_requested_=true;return S_OK;});
  if(FAILED(target_->add_ProcessFailed(fail.Get(),&failed_)))return false;failed_added_=true;auto ext=Callback<ICoreWebView2LaunchingExternalUriSchemeEventHandler>([](ICoreWebView2*,ICoreWebView2LaunchingExternalUriSchemeEventArgs* e)->HRESULT{return e?e->put_Cancel(TRUE):E_POINTER;});if(FAILED(target_.As(&target18_))||FAILED(target18_->add_LaunchingExternalUriScheme(ext.Get(),&scheme_)))return false;scheme_added_=true;return true;
 }
 bool fit(){RECT rc{};return controller_&&hwnd_&&GetClientRect(hwnd_,&rc)&&rc.right>rc.left&&rc.bottom>rc.top&&SUCCEEDED(controller_->put_Bounds(rc));}
 void created(HRESULT hr,ICoreWebView2Controller* value,uint64_t epoch){if(epoch!=epoch_||!retirement_.creation_pending()){retirement_.fault();if(value&&!same_identity(value,controller_.Get())){value->put_IsVisible(FALSE);if(FAILED(value->Close()))unexpected_controllers_.emplace_back(value);}close_requested_=true;return;}
  retirement_.creation_finished(value!=nullptr);if(value)controller_=value;
  if(!creating_||!fresh()||FAILED(hr)||!value){close_requested_=true;return;}
  if(FAILED(value->put_IsVisible(FALSE))||!fit()||FAILED(value->get_CoreWebView2(target_.GetAddressOf()))||!target_||!install_target())close_requested_=true;
 }
public:
 OfficialAuthPopup(ICoreWebView2Environment* env,ICoreWebView2* opener,std::filesystem::path udf,PopupHooks hooks):env_(env),opener_(opener),udf_(std::move(udf)),hooks_(std::move(hooks)){}
 ~OfficialAuthPopup(){shutdown();}
 bool retired_proven()const{return retirement_.retired()&&!creating_&&!assigned_&&!closing_&&!controller_&&!target_&&!deferral_&&!args_&&!hwnd_&&unexpected_controllers_.empty();}
 bool active()const{return !retired_proven();}
 bool quarantined()const{return retirement_.uncertain()||close_attempts_!=0||!unexpected_controllers_.empty();}
 dotty_nav_diagnostic::Provider current_provider()const{if(!on_thread()||!assigned_||!fresh()||!hwnd_||!IsWindowVisible(hwnd_)||!target_)return dotty_nav_diagnostic::Provider::none;LPWSTR u=nullptr;if(FAILED(target_->get_Source(&u))||!u){if(u)CoTaskMemFree(u);return dotty_nav_diagnostic::Provider::none;}auto count=wcsnlen_s(u,8193);auto result=count<=8192?dotty_nav_diagnostic::provider(std::wstring_view(u,count)):dotty_nav_diagnostic::Provider::none;CoTaskMemFree(u);return result;}
 // This is the opener's sole NewWindowRequested handler (replace default deny
 // handler, not add a competing listener). Always first mark handled. Only
 // actual browser user initiation + actual main source + native setup scope.
 HRESULT requested(ICoreWebView2* sender,ICoreWebView2NewWindowRequestedEventArgs* e){if(!e)return E_POINTER;if(FAILED(e->put_Handled(TRUE)))return E_ACCESSDENIED;
  if(!on_thread()||dead_||shutdown_requested_||active()||!same_identity(sender,opener_.Get())||!env_||!profile(opener_.Get()))return S_OK;
  const auto c=context();if(!c.native_setup_authorized||!c.visible_setup||!c.setup_epoch||(requested_&&c.setup_epoch==epoch_))return S_OK;
  BOOL user=FALSE;LPWSTR raw=nullptr;ComPtr<ICoreWebView2NewWindowRequestedEventArgs3> e3;ComPtr<ICoreWebView2FrameInfo> frame;ComPtr<ICoreWebView2FrameInfo2> frame2;COREWEBVIEW2_FRAME_KIND kind=COREWEBVIEW2_FRAME_KIND_UNKNOWN;
  if(FAILED(e->get_IsUserInitiated(&user))||!user||FAILED(e->get_Uri(&raw))){if(raw)CoTaskMemFree(raw);return S_OK;}auto destination=take(raw);const bool unsupportedGoogle=dotty_nav_diagnostic::provider(destination)==dotty_nav_diagnostic::Provider::google;if(!allowed_initial(destination)&&!unsupportedGoogle)return S_OK;
  std::wstring actual;if(!source(opener_.Get(),actual)||!allowed(actual)||FAILED(e->QueryInterface(IID_PPV_ARGS(e3.GetAddressOf())))||FAILED(e3->get_OriginalSourceFrameInfo(frame.GetAddressOf()))||!frame||FAILED(frame.As(&frame2))||FAILED(frame2->get_FrameKind(&kind))||kind!=COREWEBVIEW2_FRAME_KIND_MAIN_FRAME)return S_OK;
  raw=nullptr;if(FAILED(frame->get_Source(&raw))){if(raw)CoTaskMemFree(raw);return S_OK;}if(take(raw)!=actual)return S_OK;
  if(unsupportedGoogle){if(hooks_.google_unavailable)hooks_.google_unavailable(true);return S_OK;}
  if(!accept({c.visible_setup,c.native_setup_authorized,user!=FALSE,true,true,true,true}))return S_OK;
  epoch_=c.setup_epoch;requested_=true;creating_=true;blank_pending_=destination==L"about:blank";seen_remote_=false;pending_until_=GetTickCount64()+15000;args_=e;auto dg=e->GetDeferral(deferral_.GetAddressOf());if(FAILED(dg)||!deferral_){if(deferral_){retirement_.acquire_deferral();retirement_.fault();}cleanup();notify();return S_OK;}if(!retirement_.acquire_deferral()){cleanup();notify();return S_OK;}
  try{hwnd_=hooks_.make_blank_host?hooks_.make_blank_host():nullptr;}catch(...){}if(hwnd_&&IsWindow(hwnd_)){if(!retirement_.acquire_window()){cleanup();notify();return S_OK;}}else{hwnd_=nullptr;cleanup();notify();return S_OK;}if(IsWindowVisible(hwnd_)){cleanup();notify();return S_OK;}
  ComPtr<ICoreWebView2Environment10> e10;ComPtr<ICoreWebView2ControllerOptions> options;auto w=weak_from_this();auto cb=Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>([w,epoch=epoch_](HRESULT hr,ICoreWebView2Controller* v)->HRESULT{if(auto s=w.lock())s->created(hr,v,epoch);else if(v)v->Close();return S_OK;});
  if(FAILED(env_.As(&e10))||FAILED(dotty_official_permission::make_preview_profile_options(env_.Get(),dotty_official_permission::Role::official_remote,options.GetAddressOf()))||!retirement_.queue_creation()){cleanup();notify();return S_OK;}auto createdHr=e10->CreateCoreWebView2ControllerWithOptions(hwnd_,options.Get(),cb.Get());if(FAILED(createdHr)){if(retirement_.creation_pending())retirement_.creation_finished(false);cleanup();notify();}return S_OK;
 }
 void tick(){if(!on_thread()||dead_||!active())return;const auto now=GetTickCount64();if(close_requested_||closing_||!fresh()||!hwnd_||!IsWindow(hwnd_)||(creating_&&now>=pending_until_)||(assigned_&&now>=active_until_)){if(close_attempts_<1&&now>=retry_at_)cleanup();return;}
  if(assigned_){if(!IsWindowVisible(hwnd_)||!fit())cleanup();return;}if(!creating_||!target_||!deny_||!deny_->ready_for_navigation())return;
  std::wstring blank;if(!same_profile()||!source(target_.Get(),blank)||(!blank.empty()&&blank!=L"about:blank")||!args_||!deferral_){cleanup();notify();return;}
  // Assign exact audited blank target, let WebView2 preserve real opener and
  // navigate browser-supplied request. Never Navigate or scrape auth URI.
  assigned_=true;creating_=false;active_until_=now+5*60*1000;
  if(FAILED(args_->put_NewWindow(target_.Get()))){assigned_=false;cleanup();notify();return;}
  bool shown=false;try{shown=hooks_.show&&hooks_.show(hwnd_);}catch(...){}if(!shown||!IsWindowVisible(hwnd_)||!fit()||FAILED(controller_->put_IsVisible(TRUE))){args_->put_NewWindow(nullptr);assigned_=false;cleanup();notify();return;}
  if(!finish_deferral(true)){closing_=close_requested_=true;notify();}
 }
 bool cancel(){return on_thread()&&cleanup();}
 bool shutdown(){if(!on_thread())return false;shutdown_requested_=true;return cleanup();}
};
}
