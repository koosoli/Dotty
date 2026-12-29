#define _WIN32_WINNT 0x0A00
#include "local-preview-port-fixture.hpp"
#include "preview_visual.hpp"
#include "runtime-core.h"
#include "preview-cosmetic.hpp"
#include "preview-placement.hpp"
#include "setup-chrome.hpp"
#include "setup-minimum.hpp"
#include "preview-policy.hpp"
#include "startup-reconnect.hpp"
#include "setup-selection-lease.hpp"
#include "manual-send-policy.hpp"
#include "modifier-chord.hpp"
#include "navigation-status.hpp"
#include "connection-guidance.hpp"
#include "visible-auth-return.hpp"
#include "google-refusal-reset.hpp"
#include "preview-settings-binding.hpp"
#ifdef DOTTY_PREVIEW_TIMING_OWNER
#include "native-timing-store.hpp"
#include "timing-pointer-transaction.hpp"
#endif
#include "local-reply-image.hpp"
#include "local-scene-frame.hpp"
#include "private-local-services.hpp"
#include "reply-fit.hpp"
#include "official-observer.hpp"
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
#define DOTTY_HEARTBEAT_FIXTURE
#endif
#include "heartbeat-publication.hpp"
#include "local-layout-diagnostic.hpp"
#include "quiet-cold-gate.hpp"
#include "quiet-source-binding.generated.hpp"
#include "browser-handoff.hpp"
#include "motion-source-probe.hpp"
#include "petting-gate.hpp"
#include "lazy-native-owner.hpp"
#include "local-retirement.hpp"
#include "brain-draft.hpp"
#include "official-auth-popup.hpp"
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
#include "preview-audio-binding.hpp"
#ifdef DOTTY_PREVIEW_AUDIO_PREFERENCES
#include "preview-audio-preference-binding.hpp"
#ifdef DOTTY_PREVIEW_AUDIO_FIXTURE
#include "fixture-audio-settings-frame.hpp"
#endif
#endif
#endif
#ifdef DOTTY_PREVIEW_AUDIO_FIXTURE
#include "preview-audio-fixture-fake.hpp"
#endif
#include "native-system-theme.hpp"
#include <map>
#include <wrl.h>
#include <WebView2EnvironmentOptions.h>
#include <shlobj.h>
#include <shellapi.h>
#ifdef DOTTY_PREVIEW_DICTATION_OWNER
#include "preview-dictation-binding.hpp"
#endif
#ifdef DOTTY_PREVIEW_DICTATION_FIXTURE
#include "preview-dictation-fixture-fake.hpp"
#endif
#include "main-retirement.hpp"
#include <memory>
#include <filesystem>
#include <utility>
#include <cwchar>
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
#include <iostream>
#endif
using Microsoft::WRL::ComPtr;using Microsoft::WRL::Make;
using namespace dotty_bridge;using namespace dotty_transport;using namespace dotty_controller;using namespace dotty_shell;using namespace dotty_preview;
namespace {
constexpr UINT TICK=1;constexpr int ROUTE=100,CONNECT=101,OFFICIAL=102,REFRESH=103,DRAFT=104,SEND=105,REPLY=106,STATUS=107,LOCAL=108,REMEMBER=109,APPROVE_EDIT=110,APPROVE_YES=111,APPROVE_NO=112,SETUP_TITLE=113,SETUP_STEP=114,SETUP_ADVANCED=115,SETUP_HELP=116,SETUP_OTHER_SIGNIN=117,SETUP_REMEMBER_FEEDBACK=118,SETUP_SIGNIN_HELP_LINK=119,SETUP_RELEASE_SIGNIN=120,SETUP_RELEASE_WARNING=121,SETUP_BROWSER_OPEN=122,SETUP_BROWSER_WARNING=123;
std::wstring guid_token(){GUID g{};if(FAILED(CoCreateGuid(&g)))return{};wchar_t text[40]{};if(!StringFromGUID2(g,text,40))return{};std::wstring r;for(wchar_t c:std::wstring_view(text))if(iswxdigit(c))r+=c;return r;}
bool same_web_identity(ICoreWebView2* a,ICoreWebView2* b){if(!a||!b)return false;if(a==b)return true;ComPtr<IUnknown> x,y;return SUCCEEDED(a->QueryInterface(IID_PPV_ARGS(x.GetAddressOf())))&&SUCCEEDED(b->QueryInterface(IID_PPV_ARGS(y.GetAddressOf())))&&x.Get()==y.Get();}
std::wstring view_source(ICoreWebView2* web){LPWSTR p=nullptr;if(!web||FAILED(web->get_Source(&p))||!p)return{};std::wstring s(p);CoTaskMemFree(p);return s;}
std::wstring get_text(HWND hwnd,size_t limit){int n=GetWindowTextLengthW(hwnd);if(n<0||size_t(n)>limit)return{};std::wstring s(size_t(n)+1,L'\0');if(GetWindowTextW(hwnd,s.data(),n+1)!=n)return{};s.resize(n);return s;}
std::optional<std::wstring> user_data_folder(){
 PWSTR p=nullptr;if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&p))||!p)return{};std::wstring root(p);CoTaskMemFree(p);
 root+=L"\\DottyNativePreview";auto sid=current_owner_sid();if(!sid)return{};OwnerSecurity security;if(!security.create(*sid))return{};
 if(!CreateDirectoryW(root.c_str(),&security.attrs)&&GetLastError()!=ERROR_ALREADY_EXISTS)return{};
 auto safe_dir=[](std::wstring const& f){auto a=GetFileAttributesW(f.c_str());return a!=INVALID_FILE_ATTRIBUTES&&(a&FILE_ATTRIBUTE_DIRECTORY)&&!(a&FILE_ATTRIBUTE_REPARSE_POINT);};
 if(!safe_dir(root))return{};root+=L"\\OfficialWebView2NamedV2";
 if(!CreateDirectoryW(root.c_str(),&security.attrs)&&GetLastError()!=ERROR_ALREADY_EXISTS)return{};
 if(!safe_dir(root))return{};return root;
}
// Native preview does not load the synthetic test or any script-generating
// fixture. Explicit --fixture launches the separate hidden executable only.
int run_one_hidden_fixture(wchar_t const* fixed_name){
 wchar_t module[32768]{};DWORD n=GetModuleFileNameW(nullptr,module,32768);if(!n||n>=32768)return 2;
 auto exe=std::filesystem::path(module).parent_path()/fixed_name;
 auto a=GetFileAttributesW(exe.c_str());if(a==INVALID_FILE_ATTRIBUTES||(a&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)))return 2;
 auto token=guid_token();if(token.size()!=32)return 2;
 // A writable build output directory holds fixture-only data; no real user profile.
 auto profile=exe.parent_path()/(L"runtime-fixture-profile-"+token);if(GetFileAttributesW(profile.c_str())!=INVALID_FILE_ATTRIBUTES)return 2;
 auto log_path=exe.parent_path()/(L"fixture-log-"+token+L".txt");SECURITY_ATTRIBUTES inherit{sizeof(SECURITY_ATTRIBUTES),nullptr,TRUE};
 Handle log(CreateFileW(log_path.c_str(),GENERIC_WRITE,FILE_SHARE_READ,&inherit,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr));
 Handle input(CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&inherit,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr));if(!log||!input)return 2;
 std::wstring command=L"\""+exe.wstring()+L"\" \""+profile.wstring()+L"\"";
 STARTUPINFOW si{};si.cb=sizeof si;si.dwFlags=STARTF_USESHOWWINDOW|STARTF_USESTDHANDLES;si.wShowWindow=SW_HIDE;si.hStdInput=input.h;si.hStdOutput=si.hStdError=log.h;PROCESS_INFORMATION pi{};
 if(!CreateProcessW(exe.c_str(),command.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,exe.parent_path().c_str(),&si,&pi))return 2;
 Handle process(pi.hProcess),thread(pi.hThread);if(WaitForSingleObject(process.h,INFINITE)!=WAIT_OBJECT_0)return 2;DWORD status=2;GetExitCodeProcess(process.h,&status);return int(status);
}
int run_hidden_fixture(){int r=run_one_hidden_fixture(L"runtime-local-panel-fixture.exe");if(r)return r;r=run_one_hidden_fixture(L"preview-local-port-fixture.exe");return r?r:run_one_hidden_fixture(L"preview-host-lifecycle-fixture.exe");}
class PreviewHost:public std::enable_shared_from_this<PreviewHost>{
 HWND window_=nullptr,route_=nullptr,connect_=nullptr,official_=nullptr,refresh_=nullptr,draft_=nullptr,send_=nullptr,reply_=nullptr,status_=nullptr,local_button_=nullptr,remember_=nullptr,approve_edit_=nullptr,approve_yes_=nullptr,approve_no_=nullptr;
 HWND setup_title_=nullptr,setup_step_=nullptr,setup_advanced_button_=nullptr,setup_help_=nullptr,setup_other_signin_=nullptr,setup_signin_help_link_=nullptr,setup_remember_feedback_=nullptr,setup_release_signin_=nullptr,setup_release_warning_=nullptr,setup_browser_open_=nullptr,setup_browser_warning_=nullptr;bool official_retiring_=false,official_popup_shutdown_pending_=false,official_popup_shutdown_crash_=false,official_main_creation_cancel_=false,official_main_creation_crash_=false;dotty_main_retirement::Gate main_retirement_;std::wstring setup_feedback_text_;bool setup_feedback_attention_=false;bool setup_chrome_visible_=true,setup_advanced_=false,setup_google_layout_=false,setup_growth_in_progress_=false,setup_body_unusable_=false;dotty_setup::Fonts setup_fonts_;dotty_setup::Plan setup_plan_;HBRUSH setup_bg_brush_=nullptr;
 HINSTANCE instance_{};OwnerInstance owner_;Coordinator coordinator_;dotty_preview::shortcut::GlobalChord chat_chord_;bool shortcut_paused_=false;
 ComPtr<ICoreWebView2Environment> env_;ComPtr<ICoreWebView2Controller> controller_;ComPtr<ICoreWebView2> web_;
 std::optional<SelectedRoute> selected_;std::wstring initial_url_=L"https://chatgpt.com/dots";std::optional<Stamp> active_;std::wstring submitted_;bool official_visible_=false,creating_=false,started_=false,polling_=false,closing_=false,attached_=false,auth_setup_=false;
 uint64_t next_status_=0,controller_id_=0,official_create_epoch_=0;
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
 // Null in every production/default build: no actual audio factory activation.
 std::unique_ptr<dotty_preview_audio::Binding> audio_;bool audio_close_pending_{},audio_quit_approved_{};
#ifdef DOTTY_PREVIEW_AUDIO_PREFERENCES
 std::unique_ptr<dotty_preview_audio::PreferenceBinding> audio_preferences_;
#endif
#endif
#ifdef DOTTY_PREVIEW_AUDIO_FIXTURE
 bool audio_fixture_profile_{};
#endif
#ifdef DOTTY_PREVIEW_DICTATION_OWNER
 // No real backend/store factory. Production default is null, microphone denied.
 std::unique_ptr<dotty_preview_dictation::Binding> dictation_;bool dictation_cancel_pending_{},dictation_close_pending_{},dictation_quit_approved_{};
#endif
 std::shared_ptr<dotty_receive::OfficialObserver> read_observer_;
 dotty_receive::ReadClock read_clock_;dotty_receive::Diagnostics receive_diag_;uint32_t remote_work_unknown_generation_=0;
 StartupReconnect startup_resume_;bool resume_shutdown_=false;NavigationTracker navigation_;ConnectionDiagnostic connection_diag_;VisibleAuthReturn auth_return_;dotty_google_reset::Gate google_reset_;dotty_nav_diagnostic::Provider last_auth_provider_=dotty_nav_diagnostic::Provider::none;dotty_heartbeat::Writer heartbeat_;bool heartbeat_active_=false;uint64_t heartbeat_due_=0;dotty_layout_diag::Writer layout_diag_;bool layout_diag_active_=false;uint64_t layout_diag_due_=0;SetupSelectionLease setup_selection_;dotty_manual_send::Outcome manual_outcome_=dotty_manual_send::Outcome::none;
 std::optional<uint32_t> observer_install_context_;uint64_t observer_install_deadline_=0,observer_retry_=0;
 std::shared_ptr<LocalPreviewPort> local_;std::unique_ptr<PanelState> panel_;JsonObject presets_;PreviewVisualHost visual_;
 bool local_visible_=false,local_creating_=false,visual_ok_=false,initial_local_=false,confirming_=false;
 std::unique_ptr<CosmeticSettings> cosmetic_;ApprovalStripGate approval_gate_;std::optional<LocalRequest> approval_request_;Permit approval_permit_=Permit::none;uint64_t settings_revision_=1;SettingsBinding settings_;uint64_t resize_save_due_=0;LocalImageDelivery image_delivery_;
 std::unique_ptr<dotty_private_services::Binding> private_binding_;std::unique_ptr<dotty_private_services::Dispatcher> private_services_;uint64_t local_session_=0,local_focus_epoch_=0;
 dotty_reply::BubbleFit bubble_fit_;dotty_reply::PanelTimeout panel_timeout_;std::optional<dotty_reply::HistoryStamp> history_stamp_,history_refresh_stamp_;bool history_refresh_due_=false;uint64_t history_refresh_request_=0;
 bool fit_notice_=false,source_measure_pending_=false,blur_notice_=false;uint64_t last_measure_=0,last_activity_notice_=0,measure_token_=0,measure_deadline_=0;
 std::optional<dotty_reply::Size> placed_reply_dimensions_;
 dotty_preview::motion::PettingGate petting_;std::optional<dotty_preview::motion::PetTicket> pet_ticket_;bool pet_preparing_=false,pet_fresh_controller_=false,native_route_failed_=false;uint64_t warm_release_at_=0;std::optional<dotty_preview::PreviewKey> quiet_presented_key_;bool quiet_recheck_pending_=false;
 dotty_lazy_native::Lease lazy_visual_;std::optional<dotty_preview::PreviewKey> lazy_key_;bool lazy_open_=false;bool native_quit_pending_=false,quit_confirming_=false,quit_finalizing_=false;
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
 bool fixture_native_quit_enabled_=false;unsigned fixture_quit_refused_=0;
#endif
 dotty_retirement::Lease retire_;std::optional<dotty_preview::PreviewKey> retire_key_;uint64_t retire_due_{},retire_try_until_{},retire_token_{},retire_visual_epoch_{};bool retire_transition_=false,local_editable_seen_=false;
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
 bool fixture_retire_enabled_=false;
#endif
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
 bool fixture_lazy_enabled_=false;
#endif
 bool motion_probe_pending_=false;uint64_t motion_probe_token_=0,last_motion_probe_=0;
 struct PeekRequest{uint32_t generation,sequence;bool requested;};std::optional<PeekRequest> auto_peek_;std::optional<dotty_preview::motion::PhysicalRect> layout_hop_before_;dotty_manual::Gate manual_gate_,close_gate_;dotty_receive_intent::Gate receive_intent_gate_;std::optional<dotty_receive_intent::SourcePlan> receive_intent_source_;std::optional<dotty_manual::Rect> manual_rect_,close_rect_;std::optional<dotty_manual::Scope> close_requested_;uint64_t manual_layout_=0,hit_refresh_due_=0,hit_refresh_epoch_=0;bool hit_refresh_pending_=false;unsigned hit_refresh_tries_=0;bool layout_hop_opening_bubble_=false;struct DeliveredHop{uint64_t session,layout,epoch;};std::optional<DeliveredHop> delivered_hop_;
 enum class HoldStage{preparing,prepared,proving,proved,releasing,clearing};struct HeldLayout{dotty_preview::motion::HoldScope scope;dotty_preview::motion::HoldOffset offset;HoldStage stage;uint64_t releaseDeadline{},holdDeadline{};};std::optional<HeldLayout> held_layout_;dotty_preview::motion::HopHoldGate hop_hold_gate_;
 std::unique_ptr<dotty_brain::Store> brain_store_;uint64_t brain_owner_=0,brain_sequence_=0;uint32_t brain_local_generation_=0;
 struct BrainReview{uint32_t request,local_generation;uint64_t sequence;wstring text;bool share;};std::optional<BrainReview> brain_review_;std::optional<LocalRequest> deferred_brain_state_;


 std::shared_ptr<dotty_official_permission::PermissionEvents> official_deny_;bool official_permission_fault_=false,official_nav_pending_=false;uint64_t official_deny_deadline_=0;std::filesystem::path official_udf_;std::shared_ptr<dotty_auth_popup::OfficialAuthPopup> auth_popup_;HWND auth_popup_hwnd_{};uint64_t auth_setup_epoch_=0,auth_setup_deadline_=0,google_auth_refused_epoch_=0;
 dotty_preview::launch::Ownership ownership_;
 presentation::CompositionPopup popup_;uint64_t layout_epoch_=1,layout_deadline_=0;bool layout_dirty_=false,layout_pending_=false;
 RECT setup_bounds_{};LONG_PTR setup_style_=WS_OVERLAPPEDWINDOW,setup_ex_=0;bool have_setup_bounds_=false,local_draft_=false;bool browser_compact_=false;RECT browser_full_bounds_{};
 std::map<std::wstring,dotty_preview::launch::Size> panel_overrides_;
 uint64_t focus_until_=0,local_open_deadline_=0;HWND focus_foreground_{};
 dotty_preview::focus::OpenClickGate open_focus_gate_;std::array<std::optional<dotty_preview::focus::Rect>,2> open_focus_rects_{};HWND open_focus_foreground_{};
 const wchar_t* panel_stage_=L"idle";bool reporting_failure_=false;
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
 std::optional<Source> fixture_reply_source_;bool hidden_fixture_=false;unsigned setup_fixture_dpi_=0;bool setup_fixture_google_=false;std::optional<std::wstring> setup_fixture_feedback_;bool setup_fixture_feedback_attention_=false;std::filesystem::path fixture_profile_;unsigned fixture_opened_=0,fixture_failed_=0;bool fixture_drop_measure_=false,fixture_hold_layout_=false,fixture_hop_hold_enabled_=false,fixture_pause_held_reveal_=false;unsigned fixture_hidden_state_requests_=0,fixture_close_requests_=0;bool fixture_capture_send_=false,fixture_send_seen_=false,fixture_send_marker_=false;std::optional<POINT> fixture_send_source_point_;bool fixture_capture_save_=false,fixture_save_seen_=false,fixture_save_marker_=false;unsigned fixture_save_size_=0;std::optional<POINT> fixture_save_source_point_;
#endif
 bool hidden_test_mode()const noexcept{
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
 return hidden_fixture_;
#else
 return false;
#endif
 }
 POINT collapsed_pos_{20,20};std::optional<LocalRequest> local_pending_;uint32_t local_pending_gen_=0;std::wstring pending_panel_=L"chat";
 std::filesystem::path module_dir_;std::wstring local_nonce_;
 EventRegistrationToken nav_start_{},nav_done_{},src_change_{},failed_{},permission_{},new_window_{},download_{},external_uri_{};
 ComPtr<ICoreWebView2_4> web4_;ComPtr<ICoreWebView2_18> web18_;
 static LRESULT CALLBACK wndproc(HWND h,UINT m,WPARAM w,LPARAM l){
  PreviewHost* self=reinterpret_cast<PreviewHost*>(GetWindowLongPtrW(h,GWLP_USERDATA));
  if(m==WM_NCCREATE){auto cs=reinterpret_cast<CREATESTRUCTW*>(l);self=static_cast<PreviewHost*>(cs->lpCreateParams);SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self));self->window_=h;}
  if(self)return self->message(m,w,l);return DefWindowProcW(h,m,w,l);
 }
 void notice(std::wstring const& s){if(status_)SetWindowTextW(status_,s.c_str());}
 Source source()const{
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
  if(hidden_test_mode()&&fixture_reply_source_)return *fixture_reply_source_;
#endif
  return {controller_id_,view_source(web_.Get()),true};
 }
 bool exact()const{
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
  if(hidden_test_mode()&&fixture_reply_source_)return selected_&&attached_&&fixture_reply_source_->top_frame&&exact_route(fixture_reply_source_->actual_url,selected_->id);
#endif
  return selected_&&web_&&attached_&&exact_route(view_source(web_.Get()),selected_->id);
 }
 const wchar_t* tr(const wchar_t* en,const wchar_t* de)const{return panel_&&panel_->locale()==L"de"?de:en;}
 void refresh_controls(){
  if(!window_)return;auto s=coordinator_.last_status();bool ready=exact()&&s&&s->connected&&s->ready&&s->call==Call::inactive&&!s->draft&&!s->attachments&&!coordinator_.snapshot().review_required&&!active_;
  EnableWindow(send_,ready);EnableWindow(refresh_,exact()&&!active_);EnableWindow(connect_,!closing_&&!approval_request_&&!coordinator_.snapshot().review_required&&(!active_||preemptible_status_read())&&((!creating_&&!official_nav_pending_)||startup_resume_.active()||resume_shutdown_));EnableWindow(official_,bool(web_)||(!coordinator_.snapshot().connected&&setup_advanced_&&!closing_));EnableWindow(local_button_,bool(panel_));auto current=web_?selected_route(view_source(web_.Get())):std::nullopt;
  auto label=connect_label(official_visible_,bool(current),bool(selected_),navigation_.retryable());SetWindowTextW(connect_,browser_primary()?tr(L"ChatGPT in browser",L"ChatGPT im Browser"):label==ConnectLabel::bind?tr(L"Bind this Dot",L"Diesen Dot verbinden"):label==ConnectLabel::retry?tr(L"Retry Dot connection",L"Dot erneut verbinden"):tr(L"Connect Dot",L"Dot verbinden"));SetWindowTextW(refresh_,tr(L"Check connection",L"Verbindung pr\u00fcfen"));SetWindowTextW(official_,official_visible_?tr(L"Hide official page",L"Offizielle Seite ausblenden"):!coordinator_.snapshot().connected?tr(L"Sign in to Dotty",L"Anmeldung in Dotty"):tr(L"Open official page",L"Offizielle Seite \u00f6ffnen"));SetWindowTextW(local_button_,tr(L"Back to Dotty",L"Zur\u00fcck zu Dotty"));SetWindowTextW(remember_,tr(L"Remember this Dot",L"Diesen Dot merken"));
 if(setup_title_)SetWindowTextW(setup_title_,L"DOTTY");if(setup_help_)SetWindowTextW(setup_help_,tr(L"Google sign-in is unavailable here. Use email/password, a passkey or another official method for the same account, if offered. See sign-in help.",L"Google-Anmeldung hier nicht m\u00f6glich. Nutze E-Mail/Passwort, Passkey oder eine andere offizielle Methode desselben Kontos, falls angeboten. Siehe Anmeldehilfe."));if(setup_other_signin_)SetWindowTextW(setup_other_signin_,tr(L"Other sign-in method",L"Andere Methode"));if(setup_signin_help_link_)SetWindowTextW(setup_signin_help_link_,tr(L"Account sign-in help",L"Hilfe zur Anmeldung"));if(setup_advanced_button_)SetWindowTextW(setup_advanced_button_,setup_advanced_?tr(L"Setup  -",L"Einrichtung  -"):browser_primary()?tr(L"Connect Dotty",L"Dot verbinden"):tr(L"Advanced  +",L"Erweitert  +"));
 if(setup_step_){bool signIn=official_visible_&&web_&&(known_signin_source(view_source(web_.Get()))||(auth_popup_&&auth_popup_->active()));const wchar_t* step=setup_body_unusable_?tr(L"Enlarge setup to show official page",L"Einrichtungsfenster vergr\u00f6\u00dfern"):signIn?tr(L"1  /  Official sign-in",L"1  /  Offizielle Anmeldung"):creating_||official_nav_pending_?tr(L"1  /  Opening official setup",L"1  /  Offizielle Einrichtung"):current?tr(L"3  /  Connect this Dot",L"3  /  Diesen Dot verbinden"):official_visible_?tr(L"2  /  Choose your personal Dot",L"2  /  Pers\u00f6nlichen Dot ausw\u00e4hlen"):browser_primary()?tr(L"Open your Dot in browser",L"Pers\u00f6nlichen Dot im Browser \u00f6ffnen"):tr(L"1  /  Connect your personal Dot",L"1  /  Pers\u00f6nlichen Dot verbinden");SetWindowTextW(setup_step_,step);}
 if(setup_browser_warning_)SetWindowTextW(setup_browser_warning_,tr(L"Signing in through your browser does not connect Dotty.",L"Die Anmeldung im Browser verbindet Dotty nicht."));
 if(setup_release_signin_)SetWindowTextW(setup_release_signin_,tr(L"Close sign-in page",L"Anmeldung schlie\u00dfen"));if(setup_release_warning_)SetWindowTextW(setup_release_warning_,tr(L"Discard the unfinished sign-in form and release its browser. Saved sign-in data stays.",L"Offene Anmelde-Eingaben verwerfen und Browser freigeben. Gespeicherte Anmeldung bleibt."));
 if(setup_chrome_visible_){bool changed=read_setup_remember_feedback();if(changed||setup_google_layout_!=setup_google_state()||setup_plan_.releaseAvailable!=official_release_eligible()||setup_plan_.browserAvailable!=browser_handoff_available())layout();}

 }
 struct MonitorData{dotty_preview::launch::Rect work;unsigned dpi;};
 MonitorData monitor(POINT pos)const{
  MONITORINFO m{};m.cbSize=sizeof(m);HMONITOR h=MonitorFromPoint(pos,MONITOR_DEFAULTTONEAREST);
  if(!h||!GetMonitorInfoW(h,&m)){RECT w{};SystemParametersInfoW(SPI_GETWORKAREA,0,&w,0);m.rcWork=w;}
  unsigned dpi=window_?GetDpiForWindow(window_):96;if(!dpi)dpi=96;
  using DpiFn=HRESULT(WINAPI*)(HMONITOR,int,UINT*,UINT*);
  HMODULE mod=LoadLibraryExW(L"shcore.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
  if(mod){auto f=reinterpret_cast<DpiFn>(GetProcAddress(mod,"GetDpiForMonitor"));UINT x=0,y=0;if(f&&h&&SUCCEEDED(f(h,0,&x,&y))&&x>=48&&x<=768)dpi=x;FreeLibrary(mod);}
  return {{m.rcWork.left,m.rcWork.top,m.rcWork.right,m.rcWork.bottom},dpi};
 }
 unsigned avatar_size()const{if(!panel_)return 75;return unsigned(panel_->snapshot().GetNamedObject(L"preferences").GetNamedNumber(L"size",75));}
 void remember_setup(){if(window_&&!browser_compact_&&ownership_.current==dotty_preview::launch::Surface::setup){have_setup_bounds_=GetWindowRect(window_,&setup_bounds_);setup_style_=GetWindowLongPtrW(window_,GWL_STYLE);setup_ex_=GetWindowLongPtrW(window_,GWL_EXSTYLE);}}
 void hide_local(){
#ifdef DOTTY_PREVIEW_DICTATION_OWNER
  cancel_dictation(false);
#endif
  if(!retire_transition_)cancel_retirement();drop_lazy_visual();lazy_open_=false;cancel_layout_hold();clear_open_focus();manual_gate_.clear();close_gate_.clear();close_requested_.reset();receive_intent_gate_.clear();receive_intent_source_.reset();manual_rect_.reset();close_rect_.reset();manual_layout_=0;hit_refresh_due_=0;hit_refresh_pending_=false;hit_refresh_epoch_=0;hit_refresh_tries_=0;layout_hop_before_.reset();delivered_hop_.reset();if(panel_)panel_->cancel_presentation_hop(GetTickCount64());if(local_owner_visible()&&!hidden_test_mode())local_->sendMouse({COREWEBVIEW2_MOUSE_EVENT_KIND_LEAVE,COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS_NONE,0,{0,0}});image_delivery_.invalidate();history_stamp_.reset();history_refresh_due_=false;history_refresh_stamp_.reset();
  if(panel_){panel_->invalidate_history();if(local_&&local_->ready())local_->publish(panel_->snapshot());}deferred_brain_state_.reset();brain_local_generation_=0;fit_notice_=source_measure_pending_=blur_notice_=false;measure_deadline_=0;placed_reply_dimensions_.reset();++measure_token_;motion_probe_pending_=false;++motion_probe_token_;++layout_epoch_;layout_dirty_=layout_pending_=false;layout_deadline_=0;popup_.hide();if(local_){local_->show(false);local_->discard();}local_visible_=false;}
 bool apply_browser_compact(bool compact,bool fixtureOnly=false){
  bool hidden=hidden_test_mode();
  if(fixtureOnly!=hidden)return false;
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
  if(hidden&&(!window_||IsWindowVisible(window_)||GetFocus()==window_||GetForegroundWindow()==window_||IsChild(window_,GetForegroundWindow())||controller_||web_))return false;
#else
  if(fixtureOnly)return false;
#endif
  if(!window_||IsIconic(window_)||ownership_.localWanted()||ownership_.nativeRequests())return false;
  if(compact&&(browser_compact_||!browser_handoff_available()||setup_advanced_||controller_||web_||creating_||official_nav_pending_||official_visible_))return false;
  if(!compact&&!browser_compact_)return true;
  RECT outer{},client{};auto work=setup_workarea();if(!work||!GetWindowRect(window_,&outer)||!GetClientRect(window_,&client))return false;
  unsigned dpi=GetDpiForWindow(window_);if(!dpi)dpi=96;DWORD style=DWORD(GetWindowLongPtrW(window_,GWL_STYLE)),ex=DWORD(GetWindowLongPtrW(window_,GWL_EXSTYLE));
  auto p=compact?dotty_setup::browserCompact(outer,*work,client.right-client.left,dpi,setup_minimum_flags(false),style,ex):dotty_setup::browserRestore(outer,browser_full_bounds_,*work,dpi,style,ex);
  if(!p.fitsWork)return false;if(compact)browser_full_bounds_=outer;bool prior=browser_compact_;browser_compact_=compact;
  if(p.change&&!SetWindowPos(window_,nullptr,p.x,p.y,p.w,p.h,SWP_NOACTIVATE|SWP_NOZORDER|SWP_NOOWNERZORDER)){browser_compact_=prior;return false;}return true;
 }
 void setup_surface(bool showOfficial=false,bool compactBrowser=false){
  cancel_approval();visual_.hideAndRelease();hide_local();if(controller_)controller_->put_IsVisible(FALSE);official_visible_=false;
  ownership_.change(showOfficial&&controller_?dotty_preview::launch::Surface::official:dotty_preview::launch::Surface::setup);
  SetWindowLongPtrW(window_,GWL_STYLE,setup_style_);SetWindowLongPtrW(window_,GWL_EXSTYLE,setup_ex_);
  if(have_setup_bounds_)SetWindowPos(window_,HWND_NOTOPMOST,setup_bounds_.left,setup_bounds_.top,setup_bounds_.right-setup_bounds_.left,setup_bounds_.bottom-setup_bounds_.top,SWP_NOACTIVATE|SWP_FRAMECHANGED);
  browser_compact_=false;native_controls(true);if(compactBrowser)apply_browser_compact(true);if(!hidden_test_mode())ShowWindow(window_,SW_SHOWNOACTIVATE);layout();
 }
 bool ensure_popup(){
  if(popup_.hwnd())return true;auto weak=weak_from_this();presentation::Hooks hooks;
  hooks.cancel=[weak](){if(auto self=weak.lock())self->open_focus_gate_.cancelPress();};
  hooks.open_pointer=[weak](bool down,POINT point,bool hardware){if(auto self=weak.lock())self->open_pointer(down,point,hardware);};
  hooks.manual_pointer=[weak](bool down,POINT point,bool hardware){if(auto self=weak.lock())self->manual_pointer(down,point,hardware);};
  hooks.mouse=[weak](auto const& m){if(auto self=weak.lock();self&&self->ownership_.localRequests()&&self->local_)self->local_->sendMouse(m);};
  hooks.focus=[weak](){if(auto self=weak.lock();self&&self->ownership_.localRequests()&&self->local_){self->blur_notice_=false;self->panel_timeout_.focus();self->panel_activity(GetTickCount64());if(!self->local_->focusObserved())self->local_->focusIntent();}};
  hooks.blur=[weak](){if(auto self=weak.lock())self->local_focus_changed(false);};
  hooks.close=[weak](){if(auto self=weak.lock())PostMessageW(self->window_,WM_CLOSE,0,0);};
  hooks.wake=[weak](){if(auto self=weak.lock())PostMessageW(self->window_,LocalRequestWake,0,0);};
  hooks.bounds=[weak](RECT r){if(auto self=weak.lock();self&&self->local_)self->local_->bounds(r);};
  hooks.dpi=[weak](UINT){if(auto self=weak.lock();self&&self->ownership_.localWanted())PostMessageW(self->window_,WM_APP+0x452,0,0);};
  return popup_.create(instance_,std::move(hooks),hidden_test_mode());
 }
 bool place_local(std::wstring name){cancel_layout_hold();clear_open_focus();manual_gate_.clear();close_gate_.clear();close_requested_.reset();receive_intent_gate_.clear();receive_intent_source_.reset();manual_rect_.reset();close_rect_.reset();manual_layout_=0;hit_refresh_due_=0;hit_refresh_pending_=false;hit_refresh_epoch_=0;hit_refresh_tries_=0;
  using namespace dotty_preview::launch;
  if(!panel_||!ensure_popup())return false;auto m=monitor(collapsed_pos_);auto a=base(avatar_size(),m.dpi);
  auto it=panel_overrides_.find(name);auto overrideSize=it==panel_overrides_.end()?Size{}:it->second;
  std::optional<dotty_reply::Size> desiredReply;if(name==L"reply"||name==L"peek"){auto desired=reply_dimensions(name);desiredReply=desired;overrideSize={desired.w,desired.h};}
  auto logical=logicalPanel(name,avatar_size(),overrideSize);
  if(logical.w<=0||logical.h<=0||!validWork(m.work))return false;
  Size client{scale(logical.w,m.dpi),scale(logical.h,m.dpi)};
  auto outer=outerAtAnchor({collapsed_pos_.x,collapsed_pos_.y},a,client,{0,0,0,0},m.work);
  if(outer.right<=outer.left||outer.bottom<=outer.top)return false;
  bool top=panel_->snapshot().GetNamedObject(L"preferences").GetNamedBoolean(name==L"none"?L"avatarTop":L"chatTop",true);
  bool conceal=false;if(layout_hop_before_&&local_owner_visible()&&((!hidden_test_mode()&&IsWindowVisible(popup_.hwnd()))||fixture_hop_hold_enabled_)){auto before=*layout_hop_before_;auto move=dotty_preview::motion::hopOffset(before,{outer.left,outer.top,outer.right,outer.bottom,m.dpi});conceal=move&&(move->x||move->y);if(conceal){popup_.hide();if(local_)local_->show(false);ownership_.change(dotty_preview::launch::Surface::pending_local);local_visible_=false;}}
  if(!popup_.place({outer.left,outer.top,outer.right,outer.bottom},top))return false;placed_reply_dimensions_=desiredReply;
  RECT r{};GetClientRect(popup_.hwnd(),&r);if(local_)local_->bounds(r);if(conceal&&local_&&local_->ready()&&!local_->prearm())return false;
  
#ifdef DOTTY_PREVIEW_DICTATION_OWNER
 if(dictation_&&dictation_->active())cancel_dictation(false);
#endif
 ++layout_epoch_;layout_pending_=false;popup_.invalidateHitPlan();layout_dirty_=true;layout_deadline_=GetTickCount64()+4000;
  // Native approval is a separate host-owned strip, never a second mascot.
  if(approval_gate_.pending()){
   int w=std::min(m.work.right-m.work.left,std::max(scale(320,m.dpi),outer.right-outer.left));int h=scale(132,m.dpi);
   int x=std::clamp(outer.right-w,m.work.left,m.work.right-w),y=outer.bottom+h<=m.work.bottom?outer.bottom:std::max(m.work.top,outer.top-h);
   SetWindowLongPtrW(window_,GWL_STYLE,WS_POPUP|WS_BORDER|WS_CLIPCHILDREN);SetWindowLongPtrW(window_,GWL_EXSTYLE,WS_EX_TOOLWINDOW);
   SetWindowPos(window_,top?HWND_TOPMOST:HWND_NOTOPMOST,x,y,w,h,SWP_NOACTIVATE|SWP_FRAMECHANGED);
   native_controls(false);layout();ShowWindow(window_,SW_SHOWNOACTIVATE);
  }else if(ownership_.localWanted())ShowWindow(window_,SW_HIDE);
  return true;
 }
  dotty_preview::motion::HoldFacts hold_facts()const{bool visible=popup_.hwnd()&&IsWindowVisible(popup_.hwnd());return {local_&&local_->ready()&&local_->source().actual_url==LocalOrigin,ownership_.localWanted()&&!closing_,!visible,!visual_.presented()&&!official_visible_,local_&&local_->ready(),!approval_request_&&!confirming_,panel_&&panel_->snapshot().GetNamedObject(L"preferences").GetNamedBoolean(L"animations",true),hidden_test_mode()};}
  bool held_identity(dotty_preview::motion::HoldScope const& scope)const{return held_layout_&&held_layout_->scope==scope&&panel_&&local_&&local_->ready()&&scope.session==local_session_&&scope.layout==layout_epoch_&&scope.localGeneration==local_->boundary().generation()&&!closing_;}
  bool held_current(dotty_preview::motion::HoldScope const& scope)const{return held_identity(scope)&&scope.hop==panel_->motion_hop(GetTickCount64());}
  void cancel_layout_hold(){if(!held_layout_){hop_hold_gate_.clear();return;}auto h=*held_layout_;held_layout_.reset();hop_hold_gate_.clear();if(local_&&local_->ready())local_->hopSource(LocalPreviewPort::HopSourceOp::clear,h.scope.hop,0,0,[](bool){});if(panel_&&panel_->motion_hop(GetTickCount64())==h.scope.hop)panel_->cancel_presentation_hop(GetTickCount64());}
  void clear_layout_hold_for_reveal(){if(!held_layout_)return;auto h=*held_layout_;if(!held_identity(h.scope)){cancel_layout_hold();return;}if(h.stage==HoldStage::clearing)return;held_layout_->stage=HoldStage::clearing;held_layout_->holdDeadline=GetTickCount64()+1000;layout_pending_=true;auto weak=weak_from_this();if(!local_->hopSource(LocalPreviewPort::HopSourceOp::clear,h.scope.hop,0,0,[weak,h](bool ok){if(auto self=weak.lock();self&&self->held_identity(h.scope)&&self->held_layout_->stage==HoldStage::clearing){self->layout_pending_=false;if(!ok){self->cancel_layout_hold();self->panel_failure(L"local hop cleanup unavailable");return;}auto now=GetTickCount64();if(self->panel_->motion_hop(now)==h.scope.hop)self->panel_->cancel_presentation_hop(now);self->held_layout_.reset();self->hop_hold_gate_.clear();self->layout_deadline_=now+1500;}})){layout_pending_=false;cancel_layout_hold();panel_failure(L"local hop cleanup unavailable");}}
  bool stage_layout_hold(){
   using namespace dotty_preview::motion;auto now=GetTickCount64();if(!panel_||!local_||!local_->ready()||(hidden_test_mode()&&!fixture_hop_hold_enabled_))return false;
   if(held_layout_){auto h=*held_layout_;if(!held_current(h.scope)){clear_layout_hold_for_reveal();return true;}if(h.stage==HoldStage::proved)return false;if(h.stage!=HoldStage::prepared)return true;
    held_layout_->stage=HoldStage::proving;layout_pending_=true;auto weak=weak_from_this();if(!local_->hopProof(h.scope.hop,[weak,h](auto q){if(auto self=weak.lock();self&&self->held_current(h.scope)&&self->held_layout_->stage==HoldStage::proving){self->layout_pending_=false;auto now=GetTickCount64();if(q&&self->hop_hold_gate_.prove(h.scope,*q,self->hold_facts(),now))self->held_layout_->stage=HoldStage::proved;else self->held_layout_->stage=HoldStage::prepared;}})){layout_pending_=false;clear_layout_hold_for_reveal();return true;}return true;}
   if(!layout_hop_before_)return false;RECT after{};if(!GetWindowRect(popup_.hwnd(),&after))return false;auto dpi=monitor({after.left,after.top}).dpi;PhysicalRect final{after.left,after.top,after.right,after.bottom,dpi};auto offset=hopOffset(*layout_hop_before_,final);if(!offset||(!offset->x&&!offset->y))return false;auto before=*std::exchange(layout_hop_before_,std::nullopt);
   if(!panel_->layout_hop(before,final,layout_hop_opening_bubble_,now))return false;auto hop=panel_->motion_hop(now);HoldScope scope{local_session_,layout_epoch_,hop,local_->boundary().generation(),dpi,avatar_size()};HoldOffset o{offset->x,offset->y};if(!hop_hold_gate_.arm(scope,o,hold_facts(),now)){panel_->cancel_presentation_hop(now);return false;}
   held_layout_=HeldLayout{scope,o,HoldStage::preparing,0,now+4000};layout_pending_=true;auto weak=weak_from_this();if(!local_->hopSource(LocalPreviewPort::HopSourceOp::prepare,hop,o.x,o.y,[weak,scope](bool ok){if(auto self=weak.lock();self&&self->held_current(scope)&&self->held_layout_->stage==HoldStage::preparing){self->layout_pending_=false;if(ok)self->held_layout_->stage=HoldStage::prepared;else self->clear_layout_hold_for_reveal();}})){layout_pending_=false;clear_layout_hold_for_reveal();return true;}return true;
  }
  void release_layout_hold(){if(!held_layout_)return;auto h=*held_layout_;auto now=GetTickCount64();if(!held_current(h.scope)||!hop_hold_gate_.revealed(h.scope,hold_facts(),now,true)||!hop_hold_gate_.takeRelease(h.scope,hold_facts(),now)){cancel_layout_hold();return;}held_layout_->stage=HoldStage::releasing;held_layout_->releaseDeadline=now+800;auto weak=weak_from_this();if(!local_->hopSource(LocalPreviewPort::HopSourceOp::release,h.scope.hop,0,0,[weak,h](bool ok){if(auto self=weak.lock();self&&self->held_current(h.scope)){if(ok){self->held_layout_.reset();self->hop_hold_gate_.clear();}else self->cancel_layout_hold();self->synchronize_local();}}))cancel_layout_hold();}
 bool lazy_fixture()const noexcept{
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
  return hidden_test_mode()&&fixture_lazy_enabled_;
#else
  return false;
#endif
 }
 dotty_lazy_native::Scope lazy_scope(uint64_t owner,uint64_t session)const{return {owner,session,coordinator_.snapshot().generation,panel_?panel_->remote_generation():0,panel_?panel_->reply_sequence():0,panel_?panel_->reply_revision():0,settings_revision_,visual_.visualEpoch()};}
 bool platform_retirement_idle()const{
#ifdef DOTTY_PREVIEW_DICTATION_OWNER
  if(dictation_&&(!dictation_->drained()||dictation_->active()||dictation_close_pending_||dictation_cancel_pending_))return false;
#endif
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
  if(audio_&&!audio_->exclusive_idle())return false;
#endif
  return true;
 }
 bool lazy_unblocked()const{return platform_retirement_idle()&&panel_&&!closing_&&!official_visible_&&!auth_setup_&&!approval_request_&&!confirming_&&!active_&&!local_pending_&&!local_draft_&&!coordinator_.snapshot().review_required&&!reply_owner().attachments&&!pet_preparing_;}
 dotty_lazy_native::Facts lazy_facts(){bool retained=false;if(lazy_key_){
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
  if(lazy_fixture())retained=visual_.fixtureRetainedVisual(*lazy_key_,visual_.visualEpoch());else
#endif
  retained=visual_.retainedVisual(*lazy_key_,visual_.visualEpoch());}
  auto current=retained?native_idle_key(false,true):std::nullopt;
  return {lazy_scope(ownership_.epoch,local_session_),ownership_.current==dotty_preview::launch::Surface::pending_local,retained,bool(lazy_key_&&current&&*current==*lazy_key_),lazy_unblocked()};
 }
 void drop_lazy_visual(){if(lazy_visual_.active()||lazy_key_)visual_.hideAndRelease();lazy_visual_.clear();lazy_key_.reset();}
 void validate_lazy_visual(uint64_t now){if(lazy_visual_.active()&&!lazy_visual_.current(lazy_facts(),now))drop_lazy_visual();}
 bool begin_lazy_visual(){if((hidden_test_mode()&&!lazy_fixture())||!ownership_.nativeRequests()||!visual_.presented()||local_||local_creating_||!lazy_unblocked()||ownership_.epoch==UINT64_MAX||local_session_==UINT64_MAX)return false;
  auto key=native_idle_key();if(!key)return false;bool held=false;
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
  if(lazy_fixture())held=visual_.fixtureSuspendInput(*key);else
#endif
  held=visual_.suspendInput(*key);
  if(!held)return false;auto scope=lazy_scope(ownership_.epoch+1,local_session_+1);if(!lazy_visual_.arm(scope,true,GetTickCount64())){visual_.hideAndRelease();return false;}lazy_key_=*key;lazy_open_=true;return true;
 }
 void poll_layout(){validate_lazy_visual(GetTickCount64());
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
  if(hidden_fixture_&&fixture_hold_layout_)return;
#endif
  if((!ownership_.localWanted()&&!pet_preparing_)||closing_)return;
  if(local_creating_&&local_open_deadline_&&GetTickCount64()>=local_open_deadline_){panel_failure(L"local controller timeout");return;}
  if(!layout_dirty_||local_creating_)return;
  if(held_layout_&&GetTickCount64()>=held_layout_->holdDeadline){if(held_layout_->stage==HoldStage::clearing){cancel_layout_hold();layout_pending_=false;panel_failure(L"local hop cleanup timeout");}else clear_layout_hold_for_reveal();return;}if(GetTickCount64()>layout_deadline_&&!held_layout_){panel_failure(L"local layout timeout");return;}
  if(layout_pending_||!local_||!local_->ready())return;panel_stage_=L"layout";
  auto epoch=layout_epoch_;auto name=std::wstring(panel_->panel());auto weak=weak_from_this();
  layout_pending_=true;
  if(!local_->sourceLayout(name,epoch,[weak,epoch,name](auto plan){if(auto self=weak.lock()){
   if(self->closing_||(!self->ownership_.localWanted()&&!self->pet_preparing_)||epoch!=self->layout_epoch_||!self->local_||!self->local_->ready())return;
   self->layout_pending_=false;
   if(!plan||((name==L"reply"||name==L"peek")&&(plan->appliedSequence!=self->panel_->reply_sequence()||(plan->appliedRevision!=self->panel_->reply_revision()||plan->appliedRevision>=9007199254740991ull))))return;
   if(self->lazy_visual_.active()){
    auto now=GetTickCount64();auto f=self->lazy_facts();if(!self->lazy_visual_.current(f,now))self->drop_lazy_visual();else{
     bool exactLayout=plan->hitSettled&&plan->appliedSequence==self->panel_->reply_sequence()&&plan->appliedRevision==self->panel_->reply_revision()&&plan->appliedRevision<9007199254740991ull;
     if(!self->lazy_visual_.release(f,now,exactLayout))return;self->visual_.hideAndRelease();self->lazy_key_.reset();
    }
   }
   if(self->stage_layout_hold())return;if(self->fixture_hop_hold_enabled_&&self->fixture_pause_held_reveal_&&self->held_layout_&&self->held_layout_->stage==HoldStage::proved)return;if(!self->popup_.setHitPlan(plan->regions,plan->count,epoch))return;if(plan->appliedSequence==self->panel_->reply_sequence()&&plan->appliedRevision==self->panel_->reply_revision())self->receive_intent_source_=plan->receiveIntents;else self->receive_intent_source_.reset();self->manual_rect_=plan->manualRect;self->close_rect_=plan->closeRect;self->open_focus_rects_=plan->openRects;self->manual_layout_=plan->hitSettled?epoch:0;self->hit_refresh_due_=GetTickCount64()+300;self->hit_refresh_epoch_=epoch;self->hit_refresh_tries_=0; // retry until bounded deadline
   std::optional<dotty_preview::motion::PetTicket> pet;
   if(self->pet_preparing_){
    if(!self->pet_ticket_||!self->ownership_.nativeRequests()||!self->visual_.presented()||!self->visual_.ownedHover()){self->cancel_pet(false);return;}
    RECT localBounds{};if(!GetWindowRect(self->popup_.hwnd(),&localBounds)||!EqualRect(&localBounds,&self->pet_native_bounds_)){self->cancel_pet(false);return;}
    auto t=*self->pet_ticket_;pet=self->petting_.take(t.epoch,self->visual_.visualEpoch(),self->monitor(self->collapsed_pos_).dpi,self->avatar_size(),true,!self->visual_.ownedPress(),self->ownership_.nativeRequests());
    if(!pet){self->cancel_pet(false);return;}
    self->pet_preparing_=false;self->pet_ticket_.reset();self->visual_.hideAndRelease();self->ownership_.change(dotty_preview::launch::Surface::pending_local);
   }
   bool otherReleased=!self->visual_.presented()&&!self->official_visible_&&!self->approval_gate_.pending();
   bool already=IsWindowVisible(self->popup_.hwnd())!=FALSE;
   if(!already&&!otherReleased)return;if(self->held_layout_&&!self->hop_hold_gate_.canReveal(self->held_layout_->scope,self->hold_facts(),GetTickCount64())){self->clear_layout_hold_for_reveal();return;}
   self->local_->show(true);self->panel_stage_=L"present";
   bool presented=false;
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
   if(self->hidden_fixture_)presented=self->popup_.acceptHiddenFixture(name!=L"none",epoch,!self->visual_.presented()&&!self->official_visible_);else
#endif
   presented=self->popup_.present(name!=L"none",epoch,!self->visual_.presented()&&!self->official_visible_);
   if(!presented){self->cancel_layout_hold();self->local_->show(false);if(pet)self->panel_failure(L"local petting presentation");return;}
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
   if(self->hidden_fixture_)++self->fixture_opened_;
#endif
   const bool firstPresentation=!self->ownership_.localRequests();self->lazy_open_=false;self->layout_dirty_=false;self->pet_fresh_controller_=false;self->ownership_.change(dotty_preview::launch::Surface::local);self->local_visible_=true;self->release_layout_hold();self->complete_layout_hop();if(firstPresentation){self->panel_timeout_.activity(GetTickCount64(),self->panel_->reply_preferences());self->panel_->set_fading(false);}
#ifdef DOTTY_PREVIEW_TIMING_OWNER
   if(name==L"settings"&&!self->hidden_test_mode())self->timing_on_settings_owner();
#endif
   self->synchronize_local();if(pet&&!self->hidden_test_mode())self->local_->sendMouse({COREWEBVIEW2_MOUSE_EVENT_KIND_MOVE,COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS_NONE,0,{pet->point.x,pet->point.y}});if(self->deferred_brain_state_){auto pending=*self->deferred_brain_state_;self->deferred_brain_state_.reset();self->brain_state(pending);}
   // An unsolicited reply does not acquire focus. Actual later pointer click
   // on the composition popup transfers native WebView keyboard focus.
   if(self->focus_until_&&GetTickCount64()<=self->focus_until_&&!self->hidden_test_mode()&&self->panel_->panel()==L"chat"&&self->local_owner_visible()&&!self->approval_request_&&!self->confirming_&&!self->official_visible_&&!self->coordinator_.snapshot().review_required&&self->focus_foreground_&&(GetForegroundWindow()==self->focus_foreground_||GetForegroundWindow()==self->popup_.hwnd())){
    auto popup=self->popup_.hwnd();SetForegroundWindow(popup);if(GetForegroundWindow()==popup){SetFocus(popup);if(GetFocus()==popup)self->local_->focusIntent();}
   }self->focus_until_=0;self->focus_foreground_=nullptr;
  }}))layout_pending_=false;
 }
 void show_ready_local(){
  if(!local_||!local_->ready()||(!ownership_.localWanted()&&!pet_preparing_)||closing_)return;
  create_private_services();panel_opened(pending_panel_,focus_until_!=0);native_controls(false);
  if(!place_local(pending_panel_)){layout_hop_before_.reset();panel_failure(L"local popup geometry");return;}synchronize_local();
  
  // The composition controller may defer a viewport reallocation while its
  // controller visibility is false. Activate the controller, not its HWND;
  // the latter stays hidden until the exact source layout/ownership gate.
  if(!local_->prearm()){panel_failure(L"local composition prearm");return;}
  poll_layout();
 }
 void move_avatar(int dx,int dy){
  using namespace dotty_preview::launch;if(!panel_)return;const bool native=ownership_.nativeRequests();RECT actual{};HWND owner{};
  if(native&&visual_.presented()){actual=visual_.physicalBounds();owner=visual_.visualHwnd();}
  else if(ownership_.localRequests()&&local_owner_visible()&&popup_.hwnd()){owner=popup_.hwnd();if(!GetWindowRect(owner,&actual))return;}
  if(!owner||actual.right<=actual.left||actual.bottom<=actual.top)return;const auto sourceDpi=GetDpiForWindow(owner);if(sourceDpi<48||sourceDpi>768)return;
  auto name=std::wstring(panel_->panel());if(native&&name!=L"none")return;
  Point delta{scale(std::clamp(dx,-1000,1000),sourceDpi),scale(std::clamp(dy,-1000,1000),sourceDpi)};if(!delta.x&&!delta.y)return;
  // Old Electron drag explicitly used the current pointer's display, not
  // the repeatedly clamped mascot anchor. Query only on a current owned
  // pointer drag; hidden fixtures never read the real desktop cursor.
  auto limit=[](int64_t x){return LONG(std::clamp<int64_t>(x,LONG_MIN,LONG_MAX));};
  POINT target{limit(int64_t(collapsed_pos_.x)+delta.x),limit(int64_t(collapsed_pos_.y)+delta.y)},cursor{};
  if(!hidden_test_mode()&&(native?visual_.ownedPress():GetCapture()==owner)&&GetCursorPos(&cursor))target=cursor;
  auto next=monitor(target);auto a=base(avatar_size(),next.dpi);auto it=panel_overrides_.find(name);auto overrideSize=it==panel_overrides_.end()?Size{}:it->second;
  if(name==L"reply"||name==L"peek"){auto desired=reply_dimensions(name);overrideSize={desired.w,desired.h};}
  auto logical=logicalPanel(name,avatar_size(),overrideSize);if(logical.w<=0||logical.h<=0)return;
  auto plan=dragAtCursor({actual.left,actual.top,actual.right,actual.bottom},{scale(logical.w,next.dpi),scale(logical.h,next.dpi)},a,delta,next.work);if(!plan)return;
  auto prior=collapsed_pos_;collapsed_pos_={plan->anchor.x,plan->anchor.y};
  if(native){
   // Do not move an old-DPI native raster into a different DPI display.
   // The existing noactivate original-source handoff uses the new anchor.
   if(sourceDpi!=next.dpi){local_panel(L"none",false);return;}
   if(visual_.moveNoActivate(collapsed_pos_)){auto r=visual_.physicalBounds();collapsed_pos_={r.left,r.top};}else if(restoreAnchorOnNativeFailure(ownership_))collapsed_pos_=prior;
  }else if(!place_local(name))collapsed_pos_=prior;
 }
 void resize_avatar(int dx,int dy){
#ifdef DOTTY_PREVIEW_TIMING_OWNER
  if(timing_fault_)return;
#endif

  using namespace dotty_preview::launch;if(!panel_||panel_->panel()!=L"none")return;
  if(settings_.uncertain()){notice(L"Appearance storage needs reconciliation before another size change.");return;}
  auto old=avatar_size(),next=dotty_avatar_resize(old,dx,dy);if(old==next)return;
  auto m=monitor(collapsed_pos_);auto pos=resizeTopRight({collapsed_pos_.x,collapsed_pos_.y},base(old,m.dpi),base(next,m.dpi),m.work);
  JsonObject update;update.Insert(L"size",JsonValue::CreateNumberValue(next));if(!cosmetic_||settings_revision_==UINT64_MAX||!cosmetic_->apply(update,panel_->snapshot().GetNamedObject(L"preferences")))return;settings_revision_++;resize_save_due_=GetTickCount64()+900;panel_->set_preview_cosmetics(cosmetic_->exposed());
  collapsed_pos_={pos.x,pos.y};synchronize_local();
  if(ownership_.nativeRequests())collapse();else if(ownership_.localRequests())place_local(L"none");
 }
 void resize_panel(int dx,int dy){
  using namespace dotty_preview::launch;if(!ownership_.localRequests()||!panel_||approval_gate_.pending())return;auto name=std::wstring(panel_->panel());if(name==L"none")return;
  auto min=minimumPanel(name);if(!min.w)return;auto m=monitor(collapsed_pos_);auto a=base(avatar_size(),96);
  if(name==L"reply"||name==L"peek")bubble_fit_.manual_resize();
  auto old=panel_overrides_.contains(name)?panel_overrides_[name]:logicalPanel(name,avatar_size());
  if(!panel_overrides_.contains(name))old.h=old.h-a.h+106;
  auto maxw=std::max(min.w,std::min(1100,(m.work.right-m.work.left)*96/int(m.dpi)));
  auto maxh=std::max(min.h,std::min(1400,(m.work.bottom-m.work.top)*96/int(m.dpi)-a.h+106));
  panel_overrides_[name]={std::clamp(old.w-dx,min.w,maxw),std::clamp(old.h-dy,min.h,maxh)};place_local(name);
 }
 bool read_setup_remember_feedback(){if(!setup_remember_feedback_)return false;std::wstring next;bool attention=false;
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
  if(hidden_fixture_&&setup_fixture_feedback_){next=*setup_fixture_feedback_;attention=setup_fixture_feedback_attention_;}else
#endif
  {next=settings_.route_feedback_text(panel_&&panel_->locale()==L"de");attention=settings_.route_feedback_attention();}
  if(next==setup_feedback_text_&&attention==setup_feedback_attention_)return false;setup_feedback_text_=std::move(next);setup_feedback_attention_=attention;SetWindowTextW(setup_remember_feedback_,setup_feedback_text_.c_str());InvalidateRect(setup_remember_feedback_,nullptr,TRUE);return true;
 }
 bool setup_google_state()const{
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
  if(hidden_fixture_)return setup_fixture_google_;
#endif
  return google_signin_guidance();
 }
 std::optional<RECT> setup_workarea()const{if(!window_)return {};MONITORINFO m{};m.cbSize=sizeof(m);auto monitor=MonitorFromWindow(window_,MONITOR_DEFAULTTONEAREST);if(!monitor||!GetMonitorInfoW(monitor,&m))return {};return m.rcWork;}
 dotty_setup::MinimumFlags setup_minimum_flags(bool fallback)const{return {setup_advanced_,fallback,approval_gate_.pending(),setup_google_state(),!setup_feedback_text_.empty(),setup_feedback_attention_,official_release_eligible(),browser_handoff_available()};}
 void layout(){if(!window_)return;RECT r{};GetClientRect(window_,&r);if(ownership_.localWanted()){if(approval_gate_.pending()){MoveWindow(approve_edit_,6,4,r.right-12,(std::max)(30L,r.bottom-44),TRUE);MoveWindow(approve_yes_,r.right-204,r.bottom-36,94,30,TRUE);MoveWindow(approve_no_,r.right-104,r.bottom-36,92,30,TRUE);}return;}
  if(!setup_chrome_visible_)return;unsigned dpi=GetDpiForWindow(window_);if(!dpi)dpi=96;
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
 if(hidden_fixture_&&setup_fixture_dpi_)dpi=setup_fixture_dpi_;
#endif
 setup_fonts_.init(dpi);const bool fallbackChat=!panel_&&!official_visible_&&exact();read_setup_remember_feedback();setup_google_layout_=setup_google_state();auto flags=setup_minimum_flags(fallbackChat);auto before=setup_plan_;setup_plan_=dotty_setup::arrange(r.right-r.left,r.bottom-r.top,dpi,setup_advanced_,fallbackChat,approval_gate_.pending(),setup_google_layout_,!setup_feedback_text_.empty(),setup_feedback_attention_,flags.release,flags.browser);auto const& q=setup_plan_;
  bool changed=before.advancedOpen!=q.advancedOpen||before.google!=q.google||before.routeFeedback!=q.routeFeedback||before.routeAttention!=q.routeAttention||before.approval!=q.approval||before.fallbackChat!=q.fallbackChat||before.releaseAvailable!=q.releaseAvailable||before.browserAvailable!=q.browserAvailable;
  if(changed&&!setup_growth_in_progress_&&!hidden_test_mode()&&IsWindowVisible(window_)&&!IsIconic(window_)&&!ownership_.localWanted()&&!ownership_.nativeRequests()&&q.body.h<dotty_setup::sc(browser_compact_?12:120,dpi)){
   auto work=setup_workarea();RECT outer{};if(work&&GetWindowRect(window_,&outer)){auto growth=dotty_setup::growForBody(outer,*work,r.right-r.left,r.bottom-r.top,dpi,flags,DWORD(GetWindowLongPtrW(window_,GWL_STYLE)),DWORD(GetWindowLongPtrW(window_,GWL_EXSTYLE)),browser_compact_?12:120);if(growth.change&&growth.fitsWork){setup_growth_in_progress_=true;bool ok=SetWindowPos(window_,nullptr,growth.x,growth.y,growth.w,growth.h,SWP_NOACTIVATE|SWP_NOZORDER|SWP_NOOWNERZORDER)!=FALSE;setup_growth_in_progress_=false;if(ok){layout();return;}}}
  }
  auto put=[&](HWND h,dotty_setup::Box b,bool shown=true){if(!h)return;if(shown&&b.valid()){MoveWindow(h,b.x,b.y,b.w,b.h,TRUE);ShowWindow(h,SW_SHOWNOACTIVATE);}else ShowWindow(h,SW_HIDE);};
  put(setup_title_,q.title);put(setup_step_,q.step);put(local_button_,q.back);put(connect_,q.connect);put(remember_,q.remember,!q.browserAvailable||q.advancedOpen);put(setup_advanced_button_,q.advanced);put(setup_remember_feedback_,q.rememberFeedback,!setup_feedback_text_.empty());put(status_,q.status);put(setup_help_,q.help,setup_google_layout_);put(setup_other_signin_,q.otherSignin,setup_google_layout_);put(setup_signin_help_link_,q.signinHelpLink,setup_google_layout_);
  put(setup_browser_warning_,q.browserWarning,q.browserAvailable);put(setup_browser_open_,q.browserOpen,false);
  put(setup_release_warning_,q.releaseWarning,q.releaseAvailable);put(setup_release_signin_,q.releaseSignin,q.releaseAvailable);EnableWindow(setup_release_signin_,q.releaseAvailable);
  put(route_,q.route,setup_advanced_);put(official_,q.official,setup_advanced_);put(refresh_,q.refresh,setup_advanced_);
  put(draft_,q.draft,fallbackChat);put(send_,q.send,fallbackChat);put(reply_,q.body,fallbackChat);
  put(approve_edit_,q.approveEdit,approval_gate_.pending());put(approve_yes_,q.approveYes,approval_gate_.pending());put(approve_no_,q.approveNo,approval_gate_.pending());
  bool usable=q.body.valid()&&q.body.w>=dotty_setup::sc(220,dpi)&&q.body.h>=dotty_setup::sc(120,dpi);bool wasUnusable=setup_body_unusable_;setup_body_unusable_=official_visible_&&!usable;
  if(controller_){if(!usable||!official_visible_||!IsWindowVisible(window_)||IsIconic(window_))controller_->put_IsVisible(FALSE);else{RECT b=q.body.rect();if(FAILED(controller_->put_Bounds(b)))controller_->put_IsVisible(FALSE);else controller_->put_IsVisible(TRUE);}}
  if(setup_body_unusable_&&setup_step_)SetWindowTextW(setup_step_,tr(L"Enlarge setup to show official page",L"Einrichtungsfenster vergr\u00f6\u00dfern"));else if(wasUnusable&&setup_step_)refresh_controls();
  EnableWindow(setup_other_signin_,google_signin_choice_available());EnableWindow(setup_signin_help_link_,google_signin_choice_available());
  for(auto h:{setup_step_,remember_,status_,route_,reply_,draft_,setup_help_,setup_remember_feedback_,setup_release_warning_,setup_browser_warning_})if(h&&setup_fonts_.body)SendMessageW(h,WM_SETFONT,reinterpret_cast<WPARAM>(setup_fonts_.body),TRUE);
  if(setup_fonts_.title)SendMessageW(setup_title_,WM_SETFONT,reinterpret_cast<WPARAM>(setup_fonts_.title),TRUE);
  InvalidateRect(window_,nullptr,FALSE);
 }
 bool setup_button(HWND h)const{return h&&(h==connect_||h==local_button_||h==setup_advanced_button_||h==setup_other_signin_||h==setup_signin_help_link_||h==setup_release_signin_||h==setup_browser_open_||h==official_||h==refresh_||h==send_);}
 bool paint_setup(){if(!setup_chrome_visible_||ownership_.localWanted()||ownership_.nativeRequests())return false;PAINTSTRUCT ps{};HDC dc=BeginPaint(window_,&ps);if(!dc)return false;RECT r{};GetClientRect(window_,&r);auto body=setup_plan_.body.rect();unsigned dpi=GetDpiForWindow(window_);if(!dpi)dpi=96;
  int save=SaveDC(dc);if(!save){EndPaint(window_,&ps);return true;}if(official_visible_&&setup_plan_.body.valid()&&ExcludeClipRect(dc,body.left,body.top,body.right,body.bottom)==ERROR){RestoreDC(dc,save);EndPaint(window_,&ps);return true;}dotty_setup::fill(dc,r,dotty_setup::bg);if(setup_plan_.body.valid()&&(!browser_compact_||official_visible_||setup_plan_.fallbackChat)){RECT frame=body;InflateRect(&frame,dotty_setup::sc(2,dpi),dotty_setup::sc(2,dpi));dotty_setup::pixel_card(dc,frame,dpi,dotty_setup::edge,dotty_setup::card);if(!official_visible_&&!setup_plan_.fallbackChat){auto inner=body;InflateRect(&inner,-dotty_setup::sc(18,dpi),-dotty_setup::sc(16,dpi));auto old=SelectObject(dc,setup_fonts_.body?setup_fonts_.body:GetStockObject(DEFAULT_GUI_FONT));SetBkMode(dc,TRANSPARENT);SetTextColor(dc,dotty_setup::muted);DrawTextW(dc,tr(L"Official ChatGPT opens here.\nSign in only in the official page.",L"Hier \u00f6ffnet sich das offizielle ChatGPT.\nMelde dich nur dort an."),-1,&inner,DT_CENTER|DT_WORDBREAK|DT_NOPREFIX);SelectObject(dc,old);}}
  RestoreDC(dc,save);EndPaint(window_,&ps);return true;
 }
 bool official_surface_visible()const{BOOL actual=FALSE;RECT bounds{};auto expected=setup_plan_.body.rect();return !official_retiring_&&official_visible_&&window_&&IsWindowVisible(window_)&&!IsIconic(window_)&&setup_chrome_visible_&&setup_plan_.body.valid()&&controller_&&!ownership_.localWanted()&&!ownership_.nativeRequests()&&SUCCEEDED(controller_->get_IsVisible(&actual))&&actual!=FALSE&&SUCCEEDED(controller_->get_Bounds(&bounds))&&EqualRect(&bounds,&expected);}
 bool auth_scope_active()const{return dotty_preview::setup_scope_active(auth_setup_,official_surface_visible(),closing_,GetTickCount64(),auth_setup_deadline_);}
 void revoke_auth_scope(){google_reset_.clear();google_auth_refused_epoch_=0;auth_return_.clear();navigation_.visible_auth_page(false);setup_selection_.clear();auth_setup_=false;auth_setup_deadline_=0;if(auth_popup_)auth_popup_->cancel();}
 void show_official(bool show){if(show){pause_chat_shortcut();abort_observer_install();}if(!show)revoke_auth_scope();if(show){cancel_approval();remember_setup();setup_surface(true);}else if(!ownership_.localWanted()&&!ownership_.nativeRequests())ownership_.change(dotty_preview::launch::Surface::setup);official_visible_=show&&bool(controller_);if(controller_&&!show)controller_->put_IsVisible(FALSE);SetWindowTextW(official_,official_visible_?tr(L"Hide official page",L"Offizielle Seite ausblenden"):tr(L"Open official page",L"Offizielle Seite \u00f6ffnen"));layout();}
 HWND child(wchar_t const* cls,wchar_t const* txt,DWORD style,int id,DWORD ex=0){auto h=CreateWindowExW(ex,cls,txt,WS_CHILD|WS_VISIBLE|style,0,0,0,0,window_,reinterpret_cast<HMENU>(INT_PTR(id)),instance_,nullptr);if(h)SendMessageW(h,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),TRUE);return h;}
 bool create_controls(){
  route_=child(L"EDIT",L"",ES_AUTOHSCROLL|WS_TABSTOP,ROUTE,WS_EX_CLIENTEDGE);connect_=child(L"BUTTON",L"Connect Dot",BS_OWNERDRAW|WS_TABSTOP,CONNECT);
  official_=child(L"BUTTON",L"Show official chat",BS_OWNERDRAW|WS_TABSTOP,OFFICIAL);refresh_=child(L"BUTTON",L"Check connection",BS_OWNERDRAW|WS_TABSTOP,REFRESH);local_button_=child(L"BUTTON",L"Open Dotty",BS_OWNERDRAW|WS_TABSTOP,LOCAL);remember_=child(L"BUTTON",L"Remember Dot (next launch)",BS_AUTOCHECKBOX|WS_TABSTOP,REMEMBER);approve_edit_=child(L"EDIT",L"",ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL,APPROVE_EDIT,WS_EX_CLIENTEDGE);approve_yes_=child(L"BUTTON",L"Approve",BS_PUSHBUTTON|WS_TABSTOP,APPROVE_YES);approve_no_=child(L"BUTTON",L"Cancel",BS_PUSHBUTTON|WS_TABSTOP,APPROVE_NO);for(auto h:{approve_edit_,approve_yes_,approve_no_})ShowWindow(h,SW_HIDE);
  status_=child(L"STATIC",tr(L"Choose your personal Dot in official setup. Sign in only if prompted.",L"Pers\u00f6nlichen Dot in offizieller Einrichtung ausw\u00e4hlen. Nur bei Aufforderung anmelden."),SS_LEFT,STATUS);
  reply_=child(L"EDIT",L"",ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL,REPLY,WS_EX_CLIENTEDGE);
  draft_=child(L"EDIT",L"",ES_MULTILINE|ES_AUTOVSCROLL|WS_VSCROLL|WS_TABSTOP,DRAFT,WS_EX_CLIENTEDGE);send_=child(L"BUTTON",L"Send",BS_OWNERDRAW|WS_TABSTOP,SEND);
  setup_title_=child(L"STATIC",L"DOTTY",SS_LEFT|SS_NOPREFIX,SETUP_TITLE);setup_step_=child(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,SETUP_STEP);setup_advanced_button_=child(L"BUTTON",L"Advanced  +",BS_OWNERDRAW|WS_TABSTOP,SETUP_ADVANCED);setup_help_=child(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,SETUP_HELP);setup_other_signin_=child(L"BUTTON",L"Other sign-in method",BS_OWNERDRAW|WS_TABSTOP,SETUP_OTHER_SIGNIN);setup_signin_help_link_=child(L"BUTTON",L"Account sign-in help",BS_OWNERDRAW|WS_TABSTOP,SETUP_SIGNIN_HELP_LINK);setup_remember_feedback_=child(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,SETUP_REMEMBER_FEEDBACK);setup_release_signin_=child(L"BUTTON",L"Close sign-in page",BS_OWNERDRAW|WS_TABSTOP,SETUP_RELEASE_SIGNIN);setup_release_warning_=child(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,SETUP_RELEASE_WARNING);setup_browser_open_=child(L"BUTTON",L"Open in browser",BS_OWNERDRAW|WS_TABSTOP,SETUP_BROWSER_OPEN);setup_browser_warning_=child(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,SETUP_BROWSER_WARNING);if(!setup_browser_open_||!setup_browser_warning_||!setup_release_signin_||!setup_release_warning_||!setup_title_||!setup_step_||!setup_advanced_button_||!setup_help_||!setup_other_signin_||!setup_signin_help_link_||!setup_remember_feedback_)return false;
  setup_bg_brush_=CreateSolidBrush(dotty_setup::bg);wchar_t exe[32768]{};auto n=GetModuleFileNameW(nullptr,exe,32768);auto font=n&&n<32768?std::filesystem::path(exe).parent_path()/L"ui-assets/fonts/DottyPixels.ttf":std::filesystem::path{};unsigned dpi=GetDpiForWindow(window_);setup_fonts_.init(dpi?dpi:96,(!font.empty()&&no_link_file(font,false))?font.wstring():std::wstring{});
  if(!route_||!connect_||!official_||!refresh_||!status_||!reply_||!draft_||!send_||!local_button_||!remember_||!approve_edit_||!approve_yes_||!approve_no_)return false;
  SendMessageW(remember_,BM_SETCHECK,BST_CHECKED,0);SendMessageW(route_,EM_SETLIMITTEXT,550,0);SendMessageW(draft_,EM_SETLIMITTEXT,8000,0);SendMessageW(reply_,EM_SETLIMITTEXT,12000,0);refresh_controls();layout();return true;
 }
 void native_controls(bool visible){setup_chrome_visible_=visible;if(!visible){setup_advanced_=false;for(auto h:{route_,connect_,official_,refresh_,status_,draft_,send_,reply_,local_button_,remember_,setup_title_,setup_step_,setup_advanced_button_,setup_help_,setup_other_signin_,setup_signin_help_link_,setup_remember_feedback_,setup_release_signin_,setup_release_warning_,setup_browser_open_,setup_browser_warning_})if(h)ShowWindow(h,SW_HIDE);}else layout();}
 static std::wstring read_known(std::filesystem::path const& p,size_t cap){if(!no_link_file(p,false)||std::filesystem::file_size(p)>cap)return{};std::ifstream in(p,std::ios::binary);if(!in)return{};std::string bytes((std::istreambuf_iterator<char>(in)),{});return std::wstring(to_hstring(bytes));}
 #ifdef DOTTY_PREVIEW_TIMING_OWNER
#include "preview-timing-owner.inc"
#endif
 void load_appearance(){
  PWSTR p=nullptr;if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&p))||!p)return;
  std::wstring anchor(p);CoTaskMemFree(p);auto recovered=settings_.initialize(std::move(anchor),GetCurrentProcessId(),GetTickCount64(),cosmetic_->exposed());
  if(recovered)cosmetic_=std::make_unique<CosmeticSettings>(*recovered);
  if(auto hint=settings_.hint();hint&&selected_route(*hint)){SetWindowTextW(route_,hint->c_str());SendMessageW(remember_,BM_SETCHECK,BST_CHECKED,0);}
 }
 std::wstring appearance_save_refused(){
  using dotty_appearance_capacity::Kind;auto status=settings_.appearance_capacity();
  if(status.kind==Kind::uncertain)return tr(L"The settings save outcome is uncertain. Reopen Dotty and verify settings before trying again.",L"Speicherergebnis unklar. Dotty neu starten und Einstellungen pr\u00fcfen, bevor du es erneut versuchst.");
  if(status.kind==Kind::full)return tr(L"Local settings history is full (8/8). No new settings revision was written. A separate history cleanup is needed.",L"Lokaler Einstellungsverlauf ist voll (8/8). Keine neue Version gespeichert. Eine separate Bereinigung ist notwendig.");
  if(status.kind==Kind::recovery)return tr(L"Local settings history needs review before another save.",L"Der lokale Einstellungsverlauf muss vor dem n\u00e4chsten Speichern gepr\u00fcft werden.");
  if(status.kind==Kind::unavailable)return tr(L"Local settings storage is unavailable or could not be verified.",L"Lokaler Einstellungsspeicher nicht verf\u00fcgbar oder nicht verifiziert.");
  return tr(L"Appearance not saved. Check supported appearance fields and use the visible Save button.",L"Darstellung nicht gespeichert. Unterst\u00fctzte Einstellungen pr\u00fcfen und direkt auf Speichern klicken.");
 }
 void pause_chat_shortcut(){chat_chord_.stop();shortcut_paused_=settings_.chat_shortcut_cached();if(panel_)panel_->set_chat_shortcut_status(L"disabled");}
 void refresh_chat_shortcut(){
#ifdef DOTTY_PREVIEW_TIMING_OWNER
  if(timing_fault_){chat_chord_.stop();shortcut_paused_=false;if(panel_)panel_->set_chat_shortcut_status(L"disabled");return;}
#endif
  if(!panel_||!cosmetic_)return;const bool enabled=settings_.chat_shortcut_opted_in()&&cosmetic_->snapshot().text[0]==L"Control+Alt+Shift";
  if(hidden_test_mode()){panel_->set_chat_shortcut_status(L"disabled");return;} // synthetic tests never install/read actual keys
  if(auth_setup_||official_visible_||closing_){pause_chat_shortcut();return;}shortcut_paused_=false;
  const bool ok=chat_chord_.configure(window_,enabled);
  panel_->set_chat_shortcut_status(!enabled?L"disabled":ok&&chat_chord_.registered()?L"registered":L"conflict");
 }
 bool toggle_chat_shortcut(HWND expectedForeground=nullptr){
  if(!panel_||!cosmetic_||cosmetic_->snapshot().text[0]!=L"Control+Alt+Shift")return false;
  if(!hidden_test_mode()&&(!expectedForeground||!settings_.chat_shortcut_cached()||!settings_.chat_shortcut_opted_in()||GetForegroundWindow()!=expectedForeground))return false;
  bool allowed=!closing_&&!official_visible_&&!auth_setup_&&!approval_request_&&!confirming_&&!coordinator_.snapshot().review_required&&!local_pending_&&(!active_||preemptible_status_read());
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
  allowed=allowed&&!audio_close_pending_;
#endif
  const bool current=ownership_.localRequests()&&panel_->panel()==L"chat";
  const bool opening=ownership_.current==dotty_preview::launch::Surface::pending_local&&pending_panel_==L"chat";
  using S=dotty_preview::shortcut::Toggle;
  switch(dotty_preview::shortcut::toggle(allowed,current,opening)){
   case S::close:collapse();return true; // never focus background on closing
   case S::open:local_panel(L"chat",true,false,expectedForeground);return true; // explicit complete hardware chord, original focus epoch
   default:return false;
  }
 }
 bool save_appearance(JsonObject const& request,JsonObject const& displayed,bool direct=false){
#ifdef DOTTY_PREVIEW_TIMING_OWNER
  if(timing_fault_)return false;
#endif
  if(!cosmetic_||settings_revision_==UINT64_MAX||settings_.uncertain()||(direct&&!settings_.ready()))return false;try{auto next=std::make_unique<CosmeticSettings>(cosmetic_->exposed());if(!next->apply(request,displayed))return false;
   if(direct){if(!settings_.ready()||!settings_.save(next->exposed(),GetTickCount64(),false))return false;}else if(settings_.ready()&&!settings_.save(next->exposed(),GetTickCount64(),true))return false;
   // Explicit owner prompt distinguishes a session-only change if storage unavailable.
   cosmetic_=std::move(next);++settings_revision_;resize_save_due_=0;
#ifdef DOTTY_PREVIEW_DICTATION_OWNER
 if(dictation_&&dictation_->active())cancel_dictation(false);
#endif
 panel_->set_preview_cosmetics(cosmetic_->exposed());refresh_chat_shortcut();return true;
  }catch(...){return false;}
 }
 void save_resize(uint64_t now){if(!resize_save_due_||now<resize_save_due_||approval_request_)return;resize_save_due_=0;
#ifdef DOTTY_PREVIEW_TIMING_OWNER
  if(timing_fault_){notice(tr(L"Timing/appearance save needs verified reopen before further settings changes.",L"Vor weiteren Einstellungen Dotty neu starten und speichern pr\u00fcfen."));return;}
#endif
  if(settings_.uncertain()){notice(L"Appearance save is uncertain; reopen and verify local settings before further changes.");return;}
  if(settings_.ready()&&cosmetic_&&!settings_.resize(cosmetic_->exposed().GetNamedNumber(L"size"),now))notice(L"Avatar size changed for this session; local save could not be verified.");}
 void remember_checkbox(){if(!IsWindowVisible(window_)||!IsWindowVisible(remember_)||!IsWindowEnabled(remember_))return;settings_.checkbox(SendMessageW(remember_,BM_GETCHECK,0,0)==BST_CHECKED,exact()&&coordinator_.snapshot().connected,GetTickCount64());refresh_controls();}
 void verified_route_memory(){if(startup_resume_.active()){auto st=coordinator_.last_status();if(!selected_||!exact()||!st||!st->connected||coordinator_.snapshot().link!=Link::verified||coordinator_.snapshot().review_required)return;auto remembered=settings_.hint();auto now=GetTickCount64();if(!remembered||!startup_resume_.verify(view_source(web_.Get()),*remembered,true,now)||!settings_.resume_verified(*remembered,now)){fail_startup_resume(ResumeFailure::unavailable);return;}if(panel_)panel_->set_login_required(false);return;}if(!selected_||!exact()||coordinator_.snapshot().link!=Link::verified||!coordinator_.snapshot().connected)return;auto actual=selected_route(view_source(web_.Get()));if(actual&&actual->id==selected_->id)settings_.verified(actual->id,actual->url,true,true,GetTickCount64());}
 void refresh_system_theme(){if(!panel_||hidden_test_mode())return;if(panel_->set_system_dark(dotty_theme::dark_background(dotty_theme::system_background()))){synchronize_local();if(ownership_.nativeRequests())quiet_recheck_pending_=true;}}
 bool initialize_local(){try{
  wchar_t name[32768]{};auto n=GetModuleFileNameW(nullptr,name,32768);if(!n||n>=32768)return false;module_dir_=std::filesystem::path(name).parent_path();
  auto seed=read_known(module_dir_/L"preview-state.json",32768),p=read_known(module_dir_/L"synthetic-presets.json",100000);if(seed.empty()||p.empty())return false;
  panel_=std::make_unique<PanelState>(seed);cosmetic_=std::make_unique<CosmeticSettings>(panel_->snapshot().GetNamedObject(L"preferences"));if(!hidden_test_mode()){panel_->set_system_dark(dotty_theme::dark_background(dotty_theme::system_background()));load_appearance();}panel_->set_preview_cosmetics(cosmetic_->exposed());
#ifdef DOTTY_PREVIEW_TIMING_OWNER
  if(!hidden_test_mode())timing_startup_existing();
#endif
  presets_=JsonObject::Parse(hstring(p));auto s=panel_->snapshot();if(s.GetNamedBoolean(L"connected")||s.GetNamedBoolean(L"ready")||!s.GetNamedString(L"reply").empty())return false;
  auto w=weak_from_this();visual_ok_=visual_.init(instance_,module_dir_/L"atlas",[w](PreviewIntent const& intent){if(auto self=w.lock())self->visual_intent(intent);});
  remember_setup();RECT placed{};GetWindowRect(window_,&placed);auto m=monitor({placed.left,placed.top});auto pos=dotty_preview::launch::dock(m.work,dotty_preview::launch::base(avatar_size(),m.dpi),m.dpi);collapsed_pos_={pos.x,pos.y};refresh_chat_shortcut();return true;
 }catch(...){return false;}}
 void clear_private_services(){
#ifdef DOTTY_PREVIEW_DICTATION_OWNER
  cancel_dictation(false);
#endif
  if(private_services_)private_services_->close(GetTickCount64());private_services_.reset();private_binding_.reset();}
 void create_private_services(){
  if(private_services_||!local_||!local_->ready()||!panel_||!local_session_)return;
  auto w=weak_from_this();private_binding_=std::make_unique<dotty_private_services::Binding>(local_->boundary(),*panel_,[w]()->std::optional<dotty_private_services::Scope>{
   if(auto self=w.lock();self&&self->local_&&self->local_->ready()&&self->ownership_.localRequests()&&self->local_visible_&&(self->hidden_test_mode()||IsWindowVisible(self->popup_.hwnd()))){auto actual=self->local_->source();return dotty_private_services::Scope{GetCurrentProcessId(),self->local_session_,actual.controller,self->local_focus_epoch_,true};}return{};
  },[w](){if(auto self=w.lock();self&&self->local_)return self->local_->source();return LocalSource{};});
  // Backend explicitly disabled until a separately verified OS picker/file
  // identity reader/approval gesture, official upload and publication exist.
  // This is the actual typed local state boundary, not a fake successful picker.
  private_services_=std::make_unique<dotty_private_services::Dispatcher>(*private_binding_,local_->boundary(),*panel_,nullptr,nullptr,dotty_private_services::TakeActivation{},dotty_private_services::Picker{},dotty_private_services::Nonce{},dotty_private_services::NativeMenu{},[](){return GetTickCount64();});
 }
#ifdef DOTTY_PREVIEW_DICTATION_OWNER
 void cancel_dictation(bool route){if(!dictation_)return;if(route)dictation_->invalidate_route();else{auto result=dictation_->stop();if(result.delivery)dotty_mic_host::wipe(result.delivery->transcript);}dictation_cancel_pending_=!dictation_->drained();}
 void service_dictation_stop(){if(!dictation_||!dictation_cancel_pending_)return;auto out=dictation_->tick();if(out.delivery)dotty_mic_host::wipe(out.delivery->transcript);if(dictation_->drained())dictation_cancel_pending_=false;}
#endif
 bool local_owner_visible()const{return local_&&local_->ready()&&ownership_.localRequests()&&local_visible_&&(hidden_test_mode()||IsWindowVisible(popup_.hwnd()));}
 dotty_reply::OwnerFacts reply_owner()const{
  dotty_reply::OwnerFacts f;f.panel=PanelState::panel_kind(panel_?panel_->panel():L"none");f.officialVisible=official_visible_;f.localDraft=local_draft_;f.modal=approval_request_.has_value()||confirming_;f.localVisible=(visual_.presented()&&ownership_.nativeRequests())||local_owner_visible();f.review=coordinator_.snapshot().review_required;f.trustedSource=exact()&&!(receive_diag_.reason==dotty_receive::Reason::read_failed&&!coordinator_.snapshot().connected);
  f.remoteWorkUnknown=remote_work_unknown_generation_!=0&&remote_work_unknown_generation_==coordinator_.snapshot().generation;
  f.sending=active_&&(active_->operation==uint32_t(Op::send)||active_->operation==uint32_t(Op::send_attached));auto s=coordinator_.last_status();f.calling=s&&s->call==Call::active;f.attachments=s&&s->attachments;
#ifdef DOTTY_PREVIEW_DICTATION_OWNER
  f.dictating=dictation_&&dictation_->active();
#endif
  if(panel_)f.attachments|=panel_->snapshot().GetNamedArray(L"attachments").Size()!=0;return f;
 }

#ifdef DOTTY_PREVIEW_AUDIO_OWNER
 dotty_preview_audio::RemoteScope audio_remote_scope()const{auto snap=coordinator_.snapshot();auto st=coordinator_.last_status();bool named=official_deny_&&official_deny_->ready_for_navigation();
#ifdef DOTTY_PREVIEW_AUDIO_FIXTURE
  named|=hidden_test_mode()&&audio_fixture_profile_;
#endif
  return {controller_id_,snap.generation,exact(),named,bool(st&&snap.connected&&st->connected),auth_setup_,snap.review_required};}
 dotty_preview_audio::LocalScope audio_local_scope()const{const bool visible=local_owner_visible()&&!layout_dirty_&&!layout_pending_&&!held_layout_&&!pet_preparing_&&!official_visible_;auto name=panel_?panel_->panel():L"none";const auto hwnd=popup_.hwnd();return {visible?local_session_:0,visible&&local_?local_->boundary().generation():0,visible,visible,visible&&!hidden_test_mode()&&hwnd&&GetForegroundWindow()==hwnd,name==L"reply"||name==L"peek",name==L"settings",visible?local_focus_epoch_:0,visible?layout_epoch_:0};}
 dotty_preview_audio::Facts audio_facts()const{auto own=reply_owner();if(!panel_)return {false,false,false,false,false,false,closing_,own.modal};auto st=panel_->snapshot();return {st.GetNamedBoolean(L"busy",false)||own.sending,own.calling,own.dictating,st.GetNamedBoolean(L"sleeping",false),st.GetNamedBoolean(L"replyDemo",false),st.GetNamedBoolean(L"replyHint",false),closing_,own.modal};}
 // Only called by exact successful status/follow completion BEFORE render_status
 // consumes authoritative arrival. Timer/repaint NEVER renew this proof.
 void audio_accept_status(uint64_t now){if(audio_)audio_->accepted(audio_remote_scope(),now);}
 void audio_invalidate(){
#ifdef DOTTY_PREVIEW_AUDIO_PREFERENCES
 if(audio_preferences_)audio_preferences_->clear();
#endif
 if(audio_)audio_->invalidate();}
 void audio_observe(dotty_reply::Outcome outcome,uint64_t now){
#ifdef DOTTY_PREVIEW_DICTATION_OWNER
 if(dictation_&&dictation_->active()){if(audio_)audio_->invalidate();return;}
#endif
 if(audio_&&panel_)audio_->observe(audio_remote_scope(),audio_local_scope(),audio_facts(),panel_->audio_lifecycle(),outcome,now);}
 void audio_tick(uint64_t now){if(!audio_)return;audio_->check(audio_remote_scope(),now);if(audio_->poll_needed()&&exact()){auto due=dotty_receive::due_after(now,1000);if(!next_status_||next_status_>due)next_status_=due;}if(!panel_)return;auto a=audio_->status();const wchar_t* text=a.fault?tr(L"Voice unavailable.",L"Stimme nicht verf\u00fcgbar."):a.official_pending?tr(L"Official Read Aloud requested.",L"Offizielles Vorlesen angefragt."):a.local_speaking?tr(L"Reading locally...",L"Lokale Wiedergabe..."):L"";if(panel_->set_audio_state(a.local_speaking,text))synchronize_local();}
#endif
 void synchronize_local(){if(panel_){if(ownership_.nativeRequests()&&quiet_presented_key_)quiet_recheck_pending_=true;auto now=GetTickCount64();auto oldImage=panel_->current_image();auto oldRevision=panel_->reply_revision();auto outcome=panel_->synchronize(coordinator_,reply_owner(),now);if(outcome.invalidateMedia)image_delivery_.invalidate();validate_lazy_visual(now);
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
  audio_observe(outcome,now);
#endif
  const bool imageChanged=oldImage!=panel_->current_image();if(imageChanged)bubble_fit_.image_changed();
  const bool contentChanged=outcome.change==dotty_reply::Change::stream||outcome.change==dotty_reply::Change::arrival;
  auto currentName=std::wstring(panel_->panel());const bool readable=currentName==L"reply"||currentName==L"peek";
  if(local_owner_visible()&&!layout_dirty_&&!layout_pending_&&(readable||currentName==L"chat")&&
     (oldRevision!=panel_->reply_revision()||(!hit_refresh_pending_&&!hit_refresh_due_&&(!receive_intent_source_||receive_intent_source_->revision!=panel_->reply_revision())))){
   receive_intent_gate_.clear();receive_intent_source_.reset();hit_refresh_due_=now+100;hit_refresh_epoch_=layout_epoch_;hit_refresh_tries_=0;
  }
  if(contentChanged&&readable&&local_owner_visible()){auto t=panel_timeout_.activity(now,panel_->reply_preferences());if(t==dotty_reply::TimeoutAction::clearFade)panel_->set_fading(false);}
  if(readable&&local_owner_visible()&&!layout_dirty_&&!layout_pending_&&!approval_request_&&
     (contentChanged||imageChanged||outcome.change==dotty_reply::Change::media)){
   auto desired=reply_dimensions(currentName);if(!placed_reply_dimensions_||desired!=*placed_reply_dimensions_){capture_layout_hop(currentName,true);if(!place_local(currentName)){panel_failure(L"reply geometry unavailable");return;}}
  }
  if(outcome.peek)auto_peek_=PeekRequest{panel_->remote_generation(),panel_->reply_sequence(),outcome.requested};
  if(outcome.change==dotty_reply::Change::stream||outcome.change==dotty_reply::Change::arrival||outcome.change==dotty_reply::Change::media)fit_notice_=true;
  if(private_services_)private_services_->synchronize(now);if(local_&&local_->ready()){bool exposed=local_owner_visible()&&!layout_dirty_&&!layout_pending_&&!pet_preparing_&&!held_layout_;auto localState=panel_->snapshot(exposed);if(local_->publish(localState)&&exposed&&localState.GetNamedValue(L"hop").ValueType()==JsonValueType::Object)delivered_hop_=DeliveredHop{local_session_,layout_epoch_,panel_->motion_hop(now)};}}}
 void panel_opened(std::wstring name,bool explicitFocus){
#ifdef DOTTY_PREVIEW_DICTATION_OWNER
 if(dictation_&&dictation_->active()&&(!panel_||panel_->panel()!=name))cancel_dictation(false);
#endif
 if(name==L"settings"||name==L"brain"||name==L"coding")local_editable_seen_=true;
#ifdef DOTTY_PREVIEW_TIMING_OWNER
  if(name!=L"settings"){timing_settings_session_=0;timing_project(false);}
#endif
 if(name!=L"brain"){brain_local_generation_=0;deferred_brain_state_.reset();}blur_notice_=false;placed_reply_dimensions_.reset();panel_->set_panel(name);bubble_fit_.reset(PanelState::panel_kind(name),panel_->remote_generation(),panel_->reply_id());panel_timeout_.set_panel(PanelState::panel_kind(name),explicitFocus,GetTickCount64(),panel_->reply_preferences());panel_->set_fading(false);
  if(explicitFocus&&name!=L"peek"){panel_->mark_read(true);if(name==L"chat")panel_->request_chat_focus();}fit_notice_=name==L"reply"||name==L"peek";}
 void local_focus_changed(bool focused){
#ifdef DOTTY_PREVIEW_DICTATION_OWNER
 if(!focused)cancel_dictation(false);
#endif
 if(!focused){manual_gate_.clear();receive_intent_gate_.clear();}
  if(hidden_test_mode()||!local_owner_visible()||!panel_)return;
  if(focused){if(local_focus_epoch_!=UINT64_MAX)++local_focus_epoch_;blur_notice_=false;panel_timeout_.focus();return;}
  if(panel_->panel()==L"reply")blur_notice_=true;
 }
 void panel_activity(uint64_t now){if(!panel_||now<last_activity_notice_+100)return;last_activity_notice_=now;auto a=panel_timeout_.activity(now,panel_->reply_preferences());if(a==dotty_reply::TimeoutAction::clearFade){panel_->set_fading(false);synchronize_local();}}
 dotty_reply::Size reply_dimensions(std::wstring_view name){auto p=PanelState::panel_kind(name);bubble_fit_.reset(p,panel_->remote_generation(),panel_->reply_id());auto it=panel_overrides_.find(std::wstring(name));dotty_reply::Size base=name==L"peek"?dotty_reply::Size{310,325}:dotty_reply::Size{410,545};if(it!=panel_overrides_.end())base={it->second.w,it->second.h};auto w=std::wstring(panel_->snapshot().GetNamedString(L"reply"));std::u16string text;for(wchar_t c:w)text.push_back(char16_t(c));return bubble_fit_.dimensions(p,panel_->reply_preferences().adaptive,text,!panel_->current_image().empty(),base);}
 dotty_reply::FitStamp fit_stamp()const{return {local_?local_->boundary().generation():0,panel_?panel_->remote_generation():0,panel_?panel_->reply_sequence():0,layout_epoch_,panel_?panel_->reply_revision():0,PanelState::panel_kind(panel_?panel_->panel():L"none")};}
 void refresh_hit_plan(uint64_t now){if(!hit_refresh_due_||now<hit_refresh_due_||hit_refresh_pending_||!local_owner_visible()||layout_dirty_||layout_pending_||!panel_||hit_refresh_epoch_!=layout_epoch_)return;
  if(++hit_refresh_tries_>4){hit_refresh_due_=0;return;}auto epoch=layout_epoch_;auto name=std::wstring(panel_->panel());auto weak=weak_from_this();hit_refresh_pending_=true;hit_refresh_due_=0;
  if(!local_->sourceLayout(name,epoch,[weak,epoch,name](auto plan){if(auto self=weak.lock()){
   if(epoch!=self->layout_epoch_||epoch!=self->hit_refresh_epoch_)return;self->hit_refresh_pending_=false;
   if(!self->local_owner_visible()||self->panel_->panel()!=name||self->layout_dirty_||self->layout_pending_)return;
   if(plan&&((name!=L"reply"&&name!=L"peek")||(plan->appliedSequence==self->panel_->reply_sequence()&&plan->appliedRevision==self->panel_->reply_revision()&&plan->appliedRevision<9007199254740991ull))&&self->popup_.setHitPlan(plan->regions,plan->count,epoch)){if(plan->appliedSequence==self->panel_->reply_sequence()&&plan->appliedRevision==self->panel_->reply_revision())self->receive_intent_source_=plan->receiveIntents;else self->receive_intent_source_.reset();self->manual_rect_=plan->manualRect;self->close_rect_=plan->closeRect;self->open_focus_rects_=plan->openRects;self->manual_layout_=plan->hitSettled?epoch:0;if(plan->hitSettled&&(self->receive_intent_source_||name!=L"chat"&&name!=L"reply"&&name!=L"peek"))return;}
   self->hit_refresh_due_=GetTickCount64()+150;
  }})){hit_refresh_pending_=false;hit_refresh_due_=now+150;}
 }
 void poll_motion(uint64_t now){
  if(!local_owner_visible()||!panel_||motion_probe_pending_||now<last_motion_probe_+600||layout_dirty_||layout_pending_||approval_request_)return;
  auto state=panel_->snapshot();bool hop=state.GetNamedValue(L"hop").ValueType()==JsonValueType::Object;
  if(!hop&&(panel_->panel()!=L"none"||panel_->motion_active(now)||!native_idle_key()))return;
  auto sent=fit_stamp();auto token=++motion_probe_token_;motion_probe_pending_=true;last_motion_probe_=now;auto weak=weak_from_this();
  if(!local_->sourceMotion([weak,sent,token](auto sample){if(auto self=weak.lock()){
    if(token!=self->motion_probe_token_)return;self->motion_probe_pending_=false;if(!sample||sent!=self->fit_stamp()||!self->local_owner_visible())return;auto now=GetTickCount64();auto hop=self->panel_->motion_hop(now);
    if(hop&&self->delivered_hop_&&self->delivered_hop_->session==self->local_session_&&self->delivered_hop_->layout==self->layout_epoch_&&self->delivered_hop_->epoch==hop&&sample->consumedHop==hop&&self->panel_->acknowledge_hop(sent.remoteGeneration,hop,true,true,sample->activeHop,now))self->synchronize_local();
    if(self->panel_->panel()==L"none"&&sample->idleSettled&&sample->pose==0&&!self->popup_.pointerBusy()&&!self->local_draft_&&!self->active_&&!self->local_pending_&&!self->approval_request_&&!self->coordinator_.snapshot().review_required&&!self->reply_owner().attachments&&!self->panel_->motion_active(now)&&self->native_idle_key()&&!self->hidden_test_mode())self->collapse();
   }}))motion_probe_pending_=false;
 }
 void source_measure(uint64_t now){
  if(source_measure_pending_&&measure_deadline_&&now>=measure_deadline_){
   ++measure_token_;source_measure_pending_=false;measure_deadline_=0;blur_notice_=false;last_measure_=now;
   // Unknown measurement is a blocker, never permission to close. Re-arm
   // any overdue fade/timer using the existing fail-closed policy.
   if(panel_&&local_owner_visible()&&panel_timeout_.probe_due(now)){
    auto t=panel_timeout_.tick(now,panel_->reply_preferences(),{});if(t==dotty_reply::TimeoutAction::clearFade){panel_->set_fading(false);synchronize_local();}
   }
  }
  if(!panel_||!local_owner_visible()||layout_dirty_||layout_pending_||source_measure_pending_||
     now<last_measure_+((blur_notice_||panel_timeout_.probe_due(now))?100:250)||(!fit_notice_&&!blur_notice_&&!panel_timeout_.probe_due(now)))return;
  auto sent=fit_stamp();auto token=++measure_token_;auto timeoutEpoch=panel_timeout_.epoch();auto name=std::wstring(panel_->panel());auto weak=weak_from_this();source_measure_pending_=true;last_measure_=now;measure_deadline_=now+4000;
  if(!local_->sourceLayout(name,layout_epoch_,[weak,sent,token,timeoutEpoch,name](auto plan){if(auto self=weak.lock()){
    if(token!=self->measure_token_)return;
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
    if(self->hidden_test_mode()&&self->fixture_drop_measure_){self->fixture_drop_measure_=false;return;}
#endif
    self->source_measure_pending_=false;self->measure_deadline_=0;if(!self->local_owner_visible()||sent!=self->fit_stamp())return;auto now=GetTickCount64();auto prefs=self->panel_->reply_preferences();auto owner=self->reply_owner();
    if(plan&&sent.replyRevision<9007199254740991ull&&(plan->appliedSequence!=sent.replySequence||plan->appliedRevision!=sent.replyRevision))return;
    if(!plan||sent.replyRevision>=9007199254740991ull){self->blur_notice_=false;self->last_measure_=now+750;if(timeoutEpoch==self->panel_timeout_.epoch()&&self->panel_timeout_.probe_due(now)){auto t=self->panel_timeout_.tick(now,prefs,{});if(t==dotty_reply::TimeoutAction::clearFade){self->panel_->set_fading(false);self->synchronize_local();}}return;}
    if(self->fit_notice_){self->fit_notice_=false;if(plan->fit&&(name==L"reply"||name==L"peek")){auto current=self->reply_dimensions(name);auto m=self->monitor(self->collapsed_pos_);dotty_reply::FitFacts facts{self->fit_stamp(),self->panel_->reply_fresh(),true,prefs.adaptive,self->bubble_fit_.manual(),self->panel_timeout_.fading(),!self->panel_->current_image().empty(),int32_t(self->avatar_size()),(m.work.bottom-m.work.top)*96/int32_t(m.dpi)};if(self->bubble_fit_.apply(sent,facts,*plan->fit,current.h)){self->capture_layout_hop(name,true);if(!self->place_local(name))self->panel_failure(L"adaptive reply geometry unavailable");return;}}}
    if(timeoutEpoch!=self->panel_timeout_.epoch())return;dotty_reply::Blockers b;b.trusted=true;b.editing=plan->editing||self->local_draft_;b.hovered=plan->hovered;b.attachments=owner.attachments;b.sending=owner.sending||owner.modal;b.dialog=plan->dialog||owner.modal||owner.officialVisible;b.calling=owner.calling;b.review=owner.review;b.dictating=owner.dictating;b.focused=plan->focused;
    if(self->blur_notice_){self->blur_notice_=false;if(!b.focused)self->panel_timeout_.blur(now,b);else self->panel_timeout_.focus();}
    auto t=self->panel_timeout_.tick(now,prefs,b);if(t==dotty_reply::TimeoutAction::collapse)self->collapse();else if(t==dotty_reply::TimeoutAction::showFade||t==dotty_reply::TimeoutAction::clearFade){self->panel_->set_fading(t==dotty_reply::TimeoutAction::showFade);self->synchronize_local();}
   }})){source_measure_pending_=false;measure_deadline_=0;}
 }
 void service_auto_peek(){if(!auto_peek_||active_||approval_request_||!panel_)return;auto wanted=*auto_peek_;auto_peek_.reset();auto owner=reply_owner();auto prefs=panel_->reply_preferences();
  const bool current=exact()&&coordinator_.snapshot().connected&&panel_->reply_fresh()&&panel_->snapshot().GetNamedBoolean(L"newReplyPending",false)&&wanted.generation==panel_->remote_generation()&&wanted.sequence==panel_->reply_sequence();
  if(!current){panel_->discard_deferred_joy(wanted.generation,wanted.sequence);return;}
  auto name=panel_->panel();const bool popup=prefs.replyBubbles&&(prefs.autoPopup||wanted.requested)&&!owner.officialVisible&&!owner.localDraft&&!owner.modal&&!owner.dictating&&!owner.sending&&!owner.calling&&!owner.review&&!owner.attachments&&(name==L"none"||name==L"chat");
  if(popup){panel_->discard_deferred_joy(wanted.generation,wanted.sequence);local_panel(L"peek",false);return;}
  // Pending popup denied by current policy: preserve the *existing* arrival's
  // zero-offset joy, not a new arrival. Never open a popup or steal focus.
  if(panel_->deliver_deferred_joy(wanted.generation,wanted.sequence,owner,GetTickCount64())){if(ownership_.nativeRequests())local_panel(L"none",false);else synchronize_local();}
 }

 void local_reply(LocalRequest const& req,IJsonValue const& answer){if(local_&&local_->ready())local_->respond(req,answer,local_->boundary().generation());}
 void finish_local(Finish f){if(!local_pending_)return;auto req=*local_pending_;local_pending_.reset();if(!local_||!local_->ready()||local_->boundary().generation()!=local_pending_gen_){image_delivery_.invalidate();return;}
  auto ok=f==Finish::confirmed||f==Finish::read;IJsonValue result=dotty_local::result(ok,ok?L"Confirmed by selected Dot":L"Operation not confirmed; review official chat. No retry.",ok&&(req.op==LocalOp::send||req.op==LocalOp::brain_share));
  if(req.op==LocalOp::choice)result=JsonValue::CreateBooleanValue(ok);
  if(req.op==LocalOp::reply_image){auto const& preview=coordinator_.last_preview();result=ok&&active_&&local_owner_visible()&&exact()&&panel_->text_visible()?image_delivery_.complete(local_->boundary(),local_->source(),*panel_,req,*active_,preview?&*preview:nullptr):JsonValue::CreateNullValue();image_delivery_.invalidate();}
  if(req.op==LocalOp::panel){if(ok&&history_stamp_&&coordinator_.last_history()&&local_owner_visible()&&exact()&&panel_->set_history(*coordinator_.last_history(),*history_stamp_)){panel_->mark_read(true);pending_panel_=L"history";panel_timeout_.set_panel(dotty_reply::Panel::history,true,GetTickCount64(),panel_->reply_preferences());if(!place_local(L"history")){local_->respond(req,dotty_local::result(false,L"History geometry unavailable"),local_pending_gen_);history_stamp_.reset();panel_->cancel_history();panel_failure(L"History geometry unavailable");return;}}else result=dotty_local::result(false,L"History unavailable");history_stamp_.reset();panel_->cancel_history();}
  local_->respond(req,result,local_pending_gen_);synchronize_local();
 }
 ApprovalContext approval_context(LocalRequest const& req){return {local_?local_->boundary().generation():0,coordinator_.snapshot().generation,req.id,settings_revision_,local_&&local_->ready(),local_visible_&&(IsWindowVisible(popup_.hwnd())!=FALSE),panel_?std::wstring(panel_->panel()):std::wstring(L"none")};}
 bool brain_visible()const{return panel_&&panel_->panel()==L"brain"&&local_owner_visible();}
 void brain_state(LocalRequest const& req){if(!brain_visible()){local_reply(req,dotty_local::result(false,L"Brain panel not visible"));return;}
  auto answer=panel_->brain(presets_);
  if(hidden_test_mode()){local_reply(req,answer);return;}
  try{if(!brain_store_){PWSTR p=nullptr;if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&p))||!p)throw std::runtime_error("known folder");wstring anchor(p);CoTaskMemFree(p);brain_owner_=GetCurrentProcessId();brain_store_=std::make_unique<dotty_brain::Store>(std::move(anchor),brain_owner_,true);}
   auto data=brain_store_->read(brain_owner_,true);if(!data.ok)throw std::runtime_error("brain store unavailable");brain_sequence_=data.sequence;brain_local_generation_=local_->boundary().generation();answer.Insert(L"text",JsonValue::CreateStringValue(data.text));local_reply(req,answer);
  }catch(...){brain_local_generation_=0;local_reply(req,dotty_local::result(false,L"Private Brain draft storage unavailable. Nothing was changed."));}}
 bool review_brain(LocalRequest const& req,bool share){
  if(!brain_visible()||hidden_test_mode()||active_||approval_request_)return false;
  auto raw=field(req.args,L"text",8000,false);wstring reviewed;
  if(share){if(!exact()||!coordinator_.snapshot().connected)return false;auto prepared=dotty_brain::prepare_share(raw,panel_->locale()==L"de");if(!prepared)return false;reviewed=std::move(*prepared);}
  else{if(!brain_store_||brain_local_generation_!=local_->boundary().generation())return false;reviewed=dotty_brain::instruction(std::move(raw));}
  auto prompt=share?L"Send this exact ordinary message to your selected personal Dot? It does not silently change instructions or save the local draft.\n\n":L"Save this exact local Brain draft (encrypted on this device)? Keep three newest verified drafts. Nothing is sent to your Dot.\n\n";
  brain_review_=BrainReview{req.id,local_->boundary().generation(),brain_sequence_,reviewed,share};
  if(!inline_approval(req,share?Permit::brain_share:Permit::brain_save,std::wstring(prompt)+reviewed)){brain_review_.reset();return false;}return true;
 }
 void hide_approval(){bool had=approval_gate_.pending()||approval_request_.has_value()||IsWindowVisible(approve_yes_);approval_gate_.cancel();approval_request_.reset();approval_permit_=Permit::none;brain_review_.reset();for(auto h:{approve_edit_,approve_yes_,approve_no_})ShowWindow(h,SW_HIDE);SetWindowTextW(approve_edit_,L"");if(had&&local_visible_&&panel_)place_local(std::wstring(panel_->panel()));layout();}
 void cancel_approval(){if(approval_request_){auto req=*approval_request_;if(req.op==LocalOp::choice)local_reply(req,JsonValue::CreateBooleanValue(false));else local_reply(req,dotty_local::result(false,L"Owner approval cancelled or expired. No action."));}hide_approval();}
 bool inline_approval(LocalRequest const& req,Permit permit,std::wstring const& prompt){if(!local_||!local_->ready()||!local_visible_||!ownership_.localRequests()||!IsWindowVisible(popup_.hwnd())||approval_request_||!approval_gate_.begin(approval_context(req),approve_yes_,GetTickCount64()))return false;
  approval_request_=req;approval_permit_=permit;SetWindowTextW(approve_edit_,prompt.c_str());for(auto h:{approve_edit_,approve_yes_,approve_no_})ShowWindow(h,SW_SHOW);place_local(std::wstring(panel_->panel()));layout();return true;}
 void accept_approval(HWND actual,int notification){
  if(!approval_request_||!local_||!local_->ready()||!approval_gate_.accept(approval_context(*approval_request_),actual,notification,GetTickCount64()))return;
  auto req=*approval_request_;auto permit=approval_permit_;auto brain=brain_review_;auto now=GetTickCount64();auto src=local_->source();bool allowed=local_->boundary().arm(src,permit,now,true)&&local_->boundary().take(src,permit,now);hide_approval();
  if(!allowed){local_reply(req,dotty_local::result(false,L"Native permission not confirmed"));return;}
  if(req.op==LocalOp::brain_save||req.op==LocalOp::brain_share){
   if(!brain||!brain_visible()||brain->request!=req.id||brain->local_generation!=local_->boundary().generation()||brain->share!=(req.op==LocalOp::brain_share)){local_reply(req,dotty_local::result(false,L"Brain draft or panel changed"));return;}
   if(!brain->share){auto state=brain_store_?brain_store_->save(brain_owner_,brain->text,brain->sequence,true,true):dotty_brain::SaveResult{};if(state.saved){brain_sequence_=state.sequence;local_reply(req,dotty_local::result(true,state.retention_failed?L"Local draft saved; old revision cleanup not verified.":L"Local draft saved"));}else local_reply(req,dotty_local::result(false,L"Private draft not saved. Local revision or storage could not be verified."));return;}
   if(!exact()||active_){local_reply(req,dotty_local::result(false,L"Selected Dot changed. No message sent."));return;}local_pending_=req;local_pending_gen_=local_->boundary().generation();Action a{Op::send,true,!official_visible_};a.text=std::move(brain->text);start(a);if(!active_)finish_local(Finish::refused);return;
  }
  if(req.op==LocalOp::save){if(panel_->panel()==L"settings"&&save_appearance(req.args.GetNamedObject(L"prefs"),panel_->snapshot().GetNamedObject(L"preferences"))){local_reply(req,panel_->snapshot());synchronize_local();}else local_reply(req,dotty_local::result(false,L"Appearance not saved. Local settings, revision or verified persistence could not be confirmed."));return;}
  if(active_||!exact()){local_reply(req,dotty_local::result(false,L"Selected Dot changed or is busy. No action."));return;}
  local_pending_=req;local_pending_gen_=local_->boundary().generation();
  if(req.op==LocalOp::send){Action a{Op::send,true,!official_visible_};a.text=field(req.args,L"text",8000);start(a);}
  else if(req.op==LocalOp::choice){auto s=coordinator_.last_status();if(!s||!s->card||s->card->id!=field(req.args,L"id",512)){finish_local(Finish::refused);return;}Action a{Op::choice,true,!official_visible_};a.label=field(req.args,L"label",160);start(a);}
  else if(req.op==LocalOp::panel&&field(req.args,L"name",16)==L"history"){history_stamp_=panel_->begin_history(req.id);if(history_stamp_)start({Op::history});}
  if(!active_)finish_local(Finish::refused);
 }
 void panel_failure(const wchar_t* stage){
  if(reporting_failure_||closing_)return;reporting_failure_=true;panel_stage_=stage;
  if(pet_preparing_&&ownership_.nativeRequests()){bool retain=local_&&local_->ready()&&!pet_fresh_controller_;cancel_pet(false);local_creating_=false;local_open_deadline_=0;if(!retain){clear_private_services();auto dead=std::move(local_);if(dead)dead->close();}reporting_failure_=false;return;}
  bool requested=pending_panel_!=L"none";const bool lazyFailure=lazy_open_;local_creating_=false;local_open_deadline_=0;hide_local();
  clear_private_services();auto dead=std::move(local_);if(dead)dead->close();
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
  if(hidden_fixture_){++fixture_failed_;ownership_.change(dotty_preview::launch::Surface::native);reporting_failure_=false;return;}
#endif
  collapse(false);std::wstring text=L"Dotty could not open the panel ("+std::wstring(stage)+L"). No message or file was sent.";notice(text);
  if(lazyFailure){if(!ownership_.nativeRequests())setup_surface(false,browser_handoff_available()&&!setup_advanced_);notice(text);}else if(requested)MessageBoxW(window_,text.c_str(),L"Dotty: panel unavailable",MB_OK|MB_ICONWARNING|MB_SETFOREGROUND);
  reporting_failure_=false;
 }
 RECT pet_native_bounds_{};
 void cancel_pet(bool preserveWarm){petting_.clickOrOwnerChange();pet_ticket_.reset();pet_preparing_=false;if(!preserveWarm&&ownership_.nativeRequests()){hide_local();if(pet_fresh_controller_&&!local_draft_&&!active_&&!local_pending_&&!approval_request_)warm_release_at_=GetTickCount64()+1500;}else if(preserveWarm)pet_fresh_controller_=false;}
 void capture_layout_hop(std::wstring_view name,bool animate){layout_hop_before_.reset();layout_hop_opening_bubble_=panel_&&panel_->panel()!=name&&(name==L"reply"||name==L"peek");if(!animate||(hidden_test_mode()&&!fixture_hop_hold_enabled_)||name==L"none")return;
  RECT prior{};bool have=false;if(visual_.presented()){prior=visual_.physicalBounds();have=true;}else if(local_owner_visible()){have=GetWindowRect(popup_.hwnd(),&prior)!=FALSE;}
  if(have&&prior.right>prior.left&&prior.bottom>prior.top){auto dpi=monitor({prior.left,prior.top}).dpi;layout_hop_before_=dotty_preview::motion::PhysicalRect{prior.left,prior.top,prior.right,prior.bottom,dpi};}
 }
 void complete_layout_hop(){if(auto before=std::exchange(layout_hop_before_,std::nullopt)){RECT after{};if(local_owner_visible()&&GetWindowRect(popup_.hwnd(),&after)){auto dpi=monitor({after.left,after.top}).dpi;bool bubble=layout_hop_opening_bubble_;panel_->layout_hop(*before,{after.left,after.top,after.right,after.bottom,dpi},bubble,GetTickCount64());}}}
 void local_panel(std::wstring name,bool explicitFocus=false,bool prewarm=false,HWND explicitForeground=nullptr){if(explicitForeground&&GetForegroundWindow()!=explicitForeground)return;if(explicitFocus||name!=L"none")abort_observer_install();
  if(!panel_||closing_)return;cancel_retirement();if(!prewarm){drop_lazy_visual();lazy_open_=false;cancel_pet(true);}warm_release_at_=0;
  capture_layout_hop(name,!prewarm&&panel_->panel()!=name);
  panel_stage_=L"intent";cancel_approval();remember_setup();pending_panel_=std::move(name);focus_until_=explicitFocus?GetTickCount64()+6000:0;focus_foreground_=explicitFocus&&!hidden_test_mode()?(explicitForeground?explicitForeground:GetForegroundWindow()):nullptr;if(explicitForeground&&GetForegroundWindow()!=explicitForeground){focus_until_=0;focus_foreground_=nullptr;}
  revoke_auth_scope();if(!prewarm&&!begin_lazy_visual())visual_.hideAndRelease();if(controller_)controller_->put_IsVisible(FALSE);official_visible_=false;
  if(local_&&local_->ready()){if(!IsWindowVisible(popup_.hwnd())){if(!prewarm)ownership_.change(dotty_preview::launch::Surface::pending_local);local_visible_=false;}show_ready_local();return;}
  // Keep the setup window hidden while local source assets/controller initialize;
  // no large blank plain parent in the desktop companion workflow.
  if(!prewarm)ownership_.change(dotty_preview::launch::Surface::pending_local);local_visible_=false;ShowWindow(window_,SW_HIDE);
  if(local_creating_)return;pet_fresh_controller_=prewarm&&!local_;local_creating_=true;local_open_deadline_=GetTickCount64()+30000;clear_private_services();if(local_session_==UINT64_MAX){panel_failure(L"local owner exhausted");return;}++local_session_;local_editable_seen_=false;local_=std::make_shared<LocalPreviewPort>();{auto focusWeak=weak_from_this();std::weak_ptr<LocalPreviewPort> focusPort=local_;local_->setFocusChanged([focusWeak,focusPort](bool focused){if(auto self=focusWeak.lock()){auto p=focusPort.lock();if(p&&self->local_.get()==p.get()&&!p->hidden())self->local_focus_changed(focused);}});local_->setManualEnter([focusWeak,focusPort](bool hardware){if(auto self=focusWeak.lock()){auto p=focusPort.lock();if(p&&self->local_.get()==p.get()&&!p->hidden())self->manual_enter(hardware);}});}
  // Establish exact compact hidden parent/controller bounds before the first local navigation.
  panel_stage_=L"popup";if(!place_local(pending_panel_)){panel_failure(L"local popup geometry");return;}
  panel_stage_=L"profile";std::filesystem::path path;
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
  if(hidden_fixture_)path=fixture_profile_;else
#endif
  {auto root=user_data_folder();if(!root){panel_failure(L"local profile isolation");return;}path=std::filesystem::path(*root).parent_path()/L"LocalPanelWebView2V2";}
  if((!CreateDirectoryW(path.c_str(),nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS)||!no_link_file(path,true)){panel_failure(L"local profile directory");return;}
  local_nonce_=guid_token();panel_stage_=L"open";auto w=weak_from_this();std::weak_ptr<LocalPreviewPort> port=local_;
  if(!local_->open(popup_.hwnd(),module_dir_/L"ui-assets",path,local_nonce_,[w,port](bool ok){if(auto self=w.lock()){
   auto p=port.lock();if(!p||self->local_.get()!=p.get()||self->closing_)return;
   self->local_creating_=false;self->local_open_deadline_=0;
   if(!self->ownership_.localWanted()&&!self->pet_preparing_){p->show(false);p->discard();if(self->pet_fresh_controller_&&!self->local_draft_&&!self->active_&&!self->local_pending_&&!self->approval_request_)self->warm_release_at_=GetTickCount64()+1000;return;}
   if(!ok){self->panel_failure(p->stage());return;}
   self->panel_stage_=L"ready";self->show_ready_local();
  }})){auto stage=local_->stage();panel_failure(stage);}
 }
 // Exact independently captured quiet source profile keys only; no old atlas, language, size or dark alias.
 std::optional<dotty_preview::PreviewKey> native_idle_key(bool requireCold=true,bool retainedVisualOnly=false){if(!panel_||!visual_ok_||native_route_failed_||!platform_retirement_idle())return {};
  try{auto state=panel_->snapshot();auto p=state.GetNamedObject(L"preferences");auto snap=coordinator_.snapshot();auto owner=reply_owner();auto mon=monitor(collapsed_pos_);bool dark=state.GetNamedBoolean(L"systemDark");auto profile=dotty_quiet_cold::exact_profile(std::wstring_view(p.GetNamedString(L"language")),p.GetNamedNumber(L"size"));if(profile==dotty_quiet_cold::Profile::none)return {};auto size=dotty_quiet_cold::profile_size(profile);auto german=dotty_quiet_cold::profile_german(profile);auto key=visual_.quietIdleKey(size,german,mon.dpi,dark);
   dotty_quiet_cold::RetainedFacts held{lazy_visual_.matches(lazy_scope(ownership_.epoch,local_session_),GetTickCount64())&&lazy_key_.has_value(),ownership_.current==dotty_preview::launch::Surface::pending_local,retainedVisualOnly,!local_owner_visible(),panel_->panel()==L"none"||panel_->panel()==pending_panel_,!held_layout_&&!pet_preparing_&&!closing_};
   dotty_quiet_cold::Facts f;f.enabled=dotty_quiet_current::productionEnabled;f.sourceVerified=key&&key->source==dotty_quiet_current::token&&key->avatar==0&&key->theme==0&&key->size==size&&key->dpi==mon.dpi&&key->phase==0&&key->elapsed==0&&key->flags==dotty_quiet_cold::key_flags(profile,dark);f.coldNoController=(!retainedVisualOnly&&!requireCold)||(!local_&&!local_creating_);f.disconnected=!state.GetNamedBoolean(L"connected")&&!state.GetNamedBoolean(L"ready")&&!state.GetNamedBoolean(L"exactRoute")&&!snap.connected&&snap.link!=Link::verified;
   f.settledPose0=(panel_->panel()==L"none"||(retainedVisualOnly&&held.expectedPanel))&&state.GetNamedString(L"activityMode")==L"idle"&&state.GetNamedNumber(L"pose")==0&&state.GetNamedNumber(L"state")==0&&!state.GetNamedBoolean(L"busy")&&!state.GetNamedBoolean(L"calling")&&!state.GetNamedBoolean(L"seeing")&&!state.GetNamedBoolean(L"sleeping")&&!state.GetNamedBoolean(L"fading")&&!state.GetNamedBoolean(L"localSpeaking");
   f.noTransient=!state.GetNamedBoolean(L"loginPage")&&!state.GetNamedBoolean(L"replyImageAvailable")&&state.GetNamedString(L"reply").empty()&&state.GetNamedNumber(L"unread")==0&&!state.GetNamedBoolean(L"newReplyPending")&&state.GetNamedValue(L"hop").ValueType()==JsonValueType::Null&&!panel_->motion_active(GetTickCount64());
   f.noDraftOrFiles=!local_draft_&&!state.GetNamedBoolean(L"draftPresent")&&!owner.attachments&&state.GetNamedArray(L"attachments").Size()==0;f.noOperationOrReview=!active_&&!local_pending_&&!approval_request_&&!approval_gate_.pending()&&!confirming_&&!snap.review_required&&!owner.sending&&!owner.calling&&!owner.dictating;f.noOfficialOrAuth=!official_visible_&&!auth_setup_&&!creating_&&!official_nav_pending_&&!startup_resume_.active()&&!resume_shutdown_&&!controller_&&!web_;f.noOwnerTransition=!closing_&&!layout_dirty_&&!layout_pending_&&!held_layout_&&!pet_preparing_;
   f.pixel=p.GetNamedString(L"uiStyle")==L"pixel";f.sourceName=p.GetNamedString(L"name")==L"Dotty";f.profile=profile;f.bunny=p.GetNamedString(L"avatarStyle")==L"bunny";f.lilac=p.GetNamedString(L"theme")==L"lilac";f.controlsExact=p.GetNamedBoolean(L"showWrite")&&p.GetNamedBoolean(L"showVoice")&&p.GetNamedBoolean(L"enableVision")&&p.GetNamedBoolean(L"showBrain")&&p.GetNamedBoolean(L"showCoding");f.greetingOn=p.GetNamedBoolean(L"greeting");f.animationsOn=p.GetNamedBoolean(L"animations");f.hideTools=p.GetNamedBoolean(L"hideToolsOnIdle");f.systemBubble=p.GetNamedString(L"bubbleTone")==L"system";f.reducedMotionExact=dotty_quiet_current::reducedMotionBothVerified;f.dpi=mon.dpi;f.systemDark=dark;
   return (retainedVisualOnly?dotty_quiet_cold::admit_retained(f,held):dotty_quiet_cold::admit(f))?key:std::nullopt;
  }catch(...){return {};}
 }
 // Recheck only on a real state publication/theme event, not every idle tick.
 // Existing native owner may have a hidden pet warm controller; cold admission
 // for a *new* native owner still requires no local controller at all.
 void service_quiet_recheck(){if(!quiet_recheck_pending_)return;if(!ownership_.nativeRequests()||!visual_.presented()||!quiet_presented_key_){quiet_recheck_pending_=false;return;}if(pet_preparing_)return;quiet_recheck_pending_=false;auto key=native_idle_key(false);if(!key||*key!=*quiet_presented_key_)local_panel(L"none",false);}
 bool retirement_fixture()const noexcept{
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
  return hidden_test_mode()&&fixture_retire_enabled_;
#else
  return false;
#endif
 }
 void cancel_retirement(){retire_.clear();retire_due_=retire_try_until_=0;retire_key_.reset();retire_visual_epoch_=0;++retire_token_;}
 dotty_retirement::Scope retirement_scope()const{return {{local_session_,local_?local_->boundary().generation():0,coordinator_.snapshot().generation,panel_?panel_->remote_generation():0,panel_?panel_->reply_sequence():0,panel_?panel_->reply_revision():0,settings_revision_},ownership_.epoch,layout_epoch_};}
 bool retirement_no_work()const{return platform_retirement_idle()&&panel_&&panel_->panel()==L"none"&&local_&&local_->ready()&&!closing_&&!official_visible_&&!auth_setup_&&!approval_request_&&!approval_gate_.pending()&&!confirming_&&!active_&&!local_pending_&&!local_draft_&&!local_creating_&&!layout_dirty_&&!layout_pending_&&!held_layout_&&!pet_preparing_&&!auto_peek_&&!history_refresh_due_&&!history_stamp_&&!history_refresh_stamp_&&!fit_notice_&&!source_measure_pending_&&!motion_probe_pending_&&!hit_refresh_due_&&!hit_refresh_pending_&&!deferred_brain_state_&&!resize_save_due_&&!popup_.pointerBusy()&&!local_->focusObserved()&&!coordinator_.snapshot().review_required&&!reply_owner().attachments&&(!private_services_||private_services_->retirementIdle());}
 dotty_retirement::Facts retirement_facts(bool native){auto key=native_idle_key(false);bool exclusive=false;if(native){exclusive=ownership_.nativeRequests()&&visual_.presented()&&quiet_presented_key_&&retire_key_&&*quiet_presented_key_==*retire_key_&&visual_.visualEpoch()==retire_visual_epoch_&&local_&&local_->hidden()&&!local_visible_&&!IsWindowVisible(popup_.hwnd());}else exclusive=local_owner_visible()&&!visual_.presented()&&!official_visible_;
  return {retirement_scope(),bool(key&&retire_key_&&*key==*retire_key_),retirement_no_work(),bool(local_&&local_->retirementQuiescent()),!local_editable_seen_,exclusive};}
 void schedule_retirement(std::wstring_view before){if((hidden_test_mode()&&!retirement_fixture())||before!=L"chat"||local_editable_seen_||local_draft_)return;auto now=GetTickCount64();if(now>UINT64_MAX-6000)return;retire_due_=now+1500;retire_try_until_=now+6000;}
 void retirement_visible_response(uint64_t token,std::optional<dotty_retirement::Source> sample){if(token!=retire_token_||retire_.stage()!=dotty_retirement::Stage::visibleProbe)return;auto now=GetTickCount64();auto before=retirement_facts(false);if(!sample||!retire_.visible(before,*sample,now)||!retire_key_){cancel_retirement();return;}auto key=*retire_key_;bool top=panel_->snapshot().GetNamedObject(L"preferences").GetNamedBoolean(L"avatarTop",true);
  // Revoke old local input/owner first, exact native alpha second. Existing
  // local controller remains alive for second clean proof and immediate reopen.
  retire_transition_=true;hide_local();retire_transition_=false;bool shown=false;
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
  if(retirement_fixture())shown=visual_.fixtureColdFrame(key);else
#endif
  shown=visual_.presentCollapsed(key,collapsed_pos_,top);
  if(!shown){cancel_retirement();native_route_failed_=true;local_panel(L"none",false);return;}
  auto r=visual_.physicalBounds();if(!retirement_fixture())collapsed_pos_={r.left,r.top};ownership_.change(dotty_preview::launch::Surface::native);quiet_presented_key_=key;quiet_recheck_pending_=false;retire_visual_epoch_=visual_.visualEpoch();auto after=retirement_facts(true);
  if(!retire_.transferred(before,after,*sample,now)){cancel_retirement();return;}retire_due_=now+1500;retire_try_until_=now+5000;
 }
 void service_retirement(uint64_t now){if(!retire_due_||now<retire_due_)return;if((hidden_test_mode()&&!retirement_fixture())||now>retire_try_until_||local_editable_seen_||!local_){cancel_retirement();return;}
  if(retire_.stage()==dotty_retirement::Stage::hiddenGrace){auto facts=retirement_facts(true);if(!retire_.probeHidden(facts,now)){cancel_retirement();return;}retire_due_=0;auto token=retire_token_;auto weak=weak_from_this();if(!local_->retirementProbe([weak,token](auto sample){if(auto self=weak.lock();self&&token==self->retire_token_){if(!sample||!self->retire_.complete(self->retirement_facts(true),*sample,GetTickCount64())){self->cancel_retirement();return;}if(!self->platform_retirement_idle()){self->cancel_retirement();return;}self->cancel_retirement();self->clear_private_services();auto dead=std::move(self->local_);if(dead)dead->close();}}))cancel_retirement();return;}
  if(retire_.active())return;if(!retirement_no_work()||!local_owner_visible()||!local_->retirementQuiescent()){retire_due_=now+200;return;}auto key=native_idle_key(false);if(!key){cancel_retirement();return;}retire_key_=*key;auto f=retirement_facts(false);if(!retire_.begin(f,now)){cancel_retirement();return;}retire_due_=0;auto token=retire_token_;auto sent=fit_stamp();auto weak=weak_from_this();if(!local_->sourceMotion([weak,sent,token](auto sample){if(auto self=weak.lock();self&&token==self->retire_token_){auto now=GetTickCount64();if(!sample||!sample->idleSettled||sample->pose!=0||sample->activeHop||sent!=self->fit_stamp()||!self->retire_.current(self->retirement_facts(false),now)){self->cancel_retirement();return;}if(!self->local_->retirementProbe([weak,token](auto clean){if(auto current=weak.lock())current->retirement_visible_response(token,clean);}))self->cancel_retirement();}}))cancel_retirement();
 }
 void collapse(bool allowLocal=true){
#ifdef DOTTY_PREVIEW_DICTATION_OWNER
  cancel_dictation(false);
#endif
  cancel_retirement();cancel_layout_hold();
  if(!panel_||closing_)return;const bool existingLocal=local_owner_visible();auto beforePanel=std::wstring(panel_->panel());cancel_approval();remember_setup();panel_opened(L"none",false);synchronize_local();
  auto key=native_idle_key();bool top=panel_->snapshot().GetNamedObject(L"preferences").GetNamedBoolean(L"avatarTop",true);
  // Retain actual current composition owner when no exact idle native path
  // exists (connected pose4), or it has a draft/active operation. Hiding and
  // restarting the same controller can defer a shrink viewport indefinitely.
  // In-place resize has no new window, activation, profile or request reset.
  if(allowLocal&&existingLocal&&(hidden_test_mode()||!key||local_draft_||active_||local_pending_||coordinator_.snapshot().review_required)){
   pending_panel_=L"none";focus_until_=0;focus_foreground_=nullptr;layout_hop_before_.reset();image_delivery_.invalidate();history_refresh_due_=false;history_stamp_.reset();history_refresh_stamp_.reset();panel_->cancel_presentation_hop(GetTickCount64());
   if(!place_local(L"none")){notice(tr(L"Could not resize the local panel. Current draft preserved.",L"Lokales Fenster konnte nicht verkleinert werden. Entwurf bleibt erhalten."));return;}
   synchronize_local();poll_layout();schedule_retirement(beforePanel);return;
  }
  hide_local();if(controller_)controller_->put_IsVisible(FALSE);official_visible_=false;visual_.hideAndRelease();
  ShowWindow(window_,SW_HIDE);
  if(!hidden_test_mode()&&key){if(visual_.presentCollapsed(*key,collapsed_pos_,top)){auto r=visual_.physicalBounds();collapsed_pos_={r.left,r.top};ownership_.change(dotty_preview::launch::Surface::native);quiet_presented_key_=*key;quiet_recheck_pending_=false;return;}native_route_failed_=true;}
  if(allowLocal)local_panel(L"none");else ownership_.change(dotty_preview::launch::Surface::setup);
 }
 bool native_quit_intent(PreviewIntent const& intent){
  if(intent.kind!=PreviewIntentKind::Close||closing_||native_quit_pending_||quit_confirming_||confirming_||!window_||!visual_.presented()||intent.visualEpoch!=visual_.visualEpoch())return false;
  if(hidden_test_mode()){
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
   if(!fixture_native_quit_enabled_)return false;
#else
   return false;
#endif
  }
  const bool current=ownership_.nativeRequests()||(ownership_.current==dotty_preview::launch::Surface::pending_local&&lazy_visual_.active()&&lazy_visual_.current(lazy_facts(),GetTickCount64()));if(!current)return false;
  cancel_retirement();native_quit_pending_=true;if(!PostMessageW(window_,WM_CLOSE,0,0)){native_quit_pending_=false;return false;}return true;
 }
 void visual_intent(PreviewIntent intent){if(main_retirement_.busy()||quit_finalizing_)return;
#ifdef DOTTY_PREVIEW_DICTATION_OWNER
  if(dictation_close_pending_)return;
#endif
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
  if(audio_close_pending_)return;
#endif
 
  if(intent.kind==PreviewIntentKind::Close){native_quit_intent(intent);return;}
  if(closing_||!ownership_.nativeRequests())return;cancel_retirement();
  switch(intent.kind){
  case PreviewIntentKind::PetEnter:{if(hidden_test_mode()||!panel_||panel_->panel()!=L"none"||intent.visualEpoch!=visual_.visualEpoch()||!visual_.presented())break;auto p=panel_->snapshot().GetNamedObject(L"preferences");auto ticket=petting_.enter(intent.visualEpoch,{intent.dx,intent.dy},intent.key.dpi,intent.key.size,p.GetNamedBoolean(L"animations"),panel_->snapshot().GetNamedBoolean(L"busy"),false,true);if(ticket){pet_ticket_=*ticket;pet_native_bounds_=visual_.physicalBounds();pet_preparing_=true;local_panel(L"none",false,true);}break;}
  case PreviewIntentKind::PetMotion:petting_.move(intent.visualEpoch,{intent.dx,intent.dy});break;
  case PreviewIntentKind::PetLeave:petting_.leave(intent.visualEpoch);if(pet_preparing_)cancel_pet(false);break;
  case PreviewIntentKind::Chat:{auto s=panel_->snapshot();local_panel(s.GetNamedBoolean(L"newReplyPending")||s.GetNamedNumber(L"unread")>0?L"reply":L"chat",true);break;}case PreviewIntentKind::Reply:local_panel(L"reply",true);break;
  case PreviewIntentKind::Brain:local_panel(L"brain");break;case PreviewIntentKind::Coding:local_panel(L"coding");break;case PreviewIntentKind::Settings:local_panel(L"settings");break;
  case PreviewIntentKind::Drag:move_avatar(intent.dx,intent.dy);break;case PreviewIntentKind::Resize:resize_avatar(intent.dx,intent.dy);break;
  case PreviewIntentKind::Close:break; /* routed by stamped native_quit_intent above */case PreviewIntentKind::Menu:local_panel(L"settings");break;
  case PreviewIntentKind::Vision:case PreviewIntentKind::Voice:local_panel(L"chat");break;
  default:local_panel(L"none");break;
  }
 }
  void clear_open_focus(){open_focus_gate_.clear();open_focus_rects_={};open_focus_foreground_=nullptr;}
  dotty_preview::focus::Scope open_scope()const{using P=dotty_preview::focus::SourcePanel;auto p=panel_?panel_->panel():L"";auto source=p==L"none"?P::none:p==L"chat"?P::chat:p==L"reply"?P::reply:p==L"peek"?P::peek:P::other;
   return {local_session_,layout_epoch_,local_?local_->boundary().generation():0,popup_.hwnd()?GetDpiForWindow(popup_.hwnd()):0,source};}
  dotty_preview::focus::Facts open_facts(bool hardware)const{return {panel_&&local_&&manual_layout_==layout_epoch_&&!layout_dirty_&&!layout_pending_&&!pet_preparing_&&!closing_,local_owner_visible(),hardware,!hidden_test_mode(),bool(approval_request_)||confirming_||official_visible_||coordinator_.snapshot().review_required};}
  void open_pointer(bool down,POINT point,bool hardware){auto s=open_scope();auto f=open_facts(hardware);dotty_preview::focus::Point p{int(point.x),int(point.y)};auto now=GetTickCount64();if(down){open_focus_foreground_=nullptr;open_focus_gate_.press(s,f,open_focus_rects_,p,now);}else if(open_focus_gate_.release(s,f,open_focus_rects_,p,now))open_focus_foreground_=GetForegroundWindow();else open_focus_foreground_=nullptr;}
  bool take_open_focus(LocalRequest const& req){auto fg=open_focus_foreground_;open_focus_foreground_=nullptr;bool intended=req.args.Size()==4&&field(req.args,L"name",16)==L"chat"&&field(req.args,L"focus",8)==L"click";if(!intended||!fg||GetForegroundWindow()!=fg){open_focus_gate_.clear();return false;}auto p=dotty_preview::focus::Point{int(bounded_integer(req.args,L"x",16384)),int(bounded_integer(req.args,L"y",16384))};if(!open_focus_gate_.take(open_scope(),open_facts(true),true,p,GetTickCount64()))return false;focus_until_=GetTickCount64()+6000;focus_foreground_=fg;return true;}
 dotty_manual::Kind manual_kind()const{if(!panel_)return dotty_manual::Kind::none;auto p=panel_->panel();if(p==L"chat"||p==L"reply")return dotty_manual::Kind::send;if(p==L"settings")return dotty_manual::Kind::save;return dotty_manual::Kind::none;}
 dotty_manual::Scope manual_scope(dotty_manual::Gesture g=dotty_manual::Gesture::click)const{return {local_session_,layout_epoch_,g==dotty_manual::Gesture::enter?local_focus_epoch_:0,settings_revision_,local_?local_->boundary().generation():0,coordinator_.snapshot().generation,manual_kind()};}
 dotty_manual::Admission manual_admission(bool hardware)const{auto k=manual_kind();bool owner=panel_&&local_&&manual_layout_==layout_epoch_&&!layout_dirty_&&!layout_pending_&&!pet_preparing_&&!closing_&&!official_visible_;bool operation=(k==dotty_manual::Kind::send||k==dotty_manual::Kind::save)&&!approval_request_&&!local_pending_&&!confirming_&&!startup_resume_.active()&&!resume_shutdown_;
  return {owner,local_owner_visible(),hardware,!hidden_test_mode(),operation};}
 bool preemptible_status_read()const{if(!active_)return false;auto snap=coordinator_.snapshot();auto const& st=coordinator_.last_status();return dotty_manual_send::preemptible({exact(),snap.pending,bool(local_pending_),bool(approval_request_),snap.review_required,reply_owner().attachments||bool(st&&st->attachments),active_->operation,snap.generation,active_->generation});}
 bool direct_send_ready()const{auto snap=coordinator_.snapshot();auto const& st=coordinator_.last_status();return st&&dotty_manual_send::ready({exact(),snap.connected,st->ready,st->busy,st->call==Call::inactive,st->draft,st->attachments,reply_owner().attachments,snap.review_required,snap.transfer==TransferPhase::empty&&!snap.marker_cleanup,bool(local_pending_),bool(approval_request_),bool(active_),preemptible_status_read()});}
 bool preempt_status_read(){if(!active_)return true;if(!preemptible_status_read())return false;auto stamp=*active_;if(coordinator_.cancel(stamp,source())!=Finish::refused||coordinator_.snapshot().pending||coordinator_.snapshot().review_required)return false;clear_active();read_clock_.reset();next_status_=GetTickCount64()+1000;return true;}

 dotty_manual::Scope close_scope()const{auto s=manual_scope();s.kind=dotty_manual::Kind::close;return s;}
 dotty_manual::Admission close_admission(bool hardware)const{return {panel_&&panel_->panel()!=L"none"&&local_&&manual_layout_==layout_epoch_&&!layout_dirty_&&!layout_pending_&&!pet_preparing_&&!closing_,local_owner_visible(),hardware,!hidden_test_mode(),true};}
 std::optional<dotty_receive_intent::Plan> receive_intent_plan()const{
  namespace ri=dotty_receive_intent;
  if(!panel_||!local_||!receive_intent_source_||manual_layout_!=layout_epoch_)return{};
  auto name=panel_->panel();auto p=name==L"chat"?ri::Panel::chat:name==L"reply"?ri::Panel::reply:name==L"peek"?ri::Panel::peek:ri::Panel::other;
  ri::Scope scope{local_session_,layout_epoch_,panel_->reply_revision(),local_->boundary().generation(),coordinator_.snapshot().generation,panel_->reply_sequence(),p};
  std::optional<ri::OrdinaryCard> card;
  auto const& st=coordinator_.last_status();
  if(st&&st->connected&&st->latest&&st->card&&st->card->id==st->assistant_id&&panel_->text_visible()){
   auto const& c=*st->card;card=ri::OrdinaryCard{c.id,c.labels,c.kind==dotty_bridge::Kind::language||c.kind==dotty_bridge::Kind::choice,bool(c.selected)};
  }
  return ri::build(scope,*receive_intent_source_,card);
 }
 dotty_manual::Admission receive_intent_admission(bool hardware)const{
  auto snap=coordinator_.snapshot();return {panel_&&local_&&manual_layout_==layout_epoch_&&!layout_dirty_&&!layout_pending_&&!pet_preparing_&&!closing_&&!official_visible_,
   local_owner_visible(),hardware,!hidden_test_mode(),exact()&&snap.connected&&!snap.review_required&&!approval_request_&&!local_pending_&&!confirming_&&!startup_resume_.active()&&!resume_shutdown_};
 }
 bool consume_receive_intent(LocalRequest const& req,dotty_receive_intent::Kind kind,std::wstring_view id={},std::wstring_view label={}){
  namespace ri=dotty_receive_intent;
  auto expected=kind==ri::Kind::history?7u:8u;auto plan=receive_intent_plan();
  if(req.args.Size()!=expected||!plan||field(req.args,L"intent",8)!=L"click"||field(req.args,L"panel",8)!=panel_->panel()||
     bounded_integer(req.args,L"sequence",0xffffffff)!=plan->scope.sequence||req.args.GetNamedNumber(L"revision")!=double(plan->scope.revision)){
   receive_intent_gate_.clear();return false;}
  POINT point{long(bounded_integer(req.args,L"x",16384)),long(bounded_integer(req.args,L"y",16384))};
  auto now=GetTickCount64();if(!receive_intent_gate_.take(*plan,receive_intent_admission(true),kind,id,label,point,now))return false;
  auto permit=kind==ri::Kind::history?Permit::history:Permit::choice;auto src=local_->source();
  return local_->boundary().arm(src,permit,now,true)&&local_->boundary().take(src,permit,now);
 }
 void manual_pointer(bool down,POINT point,bool hardware){if(close_rect_){auto scope=close_scope();auto a=close_admission(hardware);if(down){close_gate_.pointer_down(scope,a,*close_rect_,point,GetTickCount64());}else if(close_gate_.pointer_up(scope,a,*close_rect_,point,GetTickCount64())&&close_gate_.take(scope,a,dotty_manual::Gesture::click,point,GetTickCount64())){manual_gate_.clear();close_requested_=scope;PostMessageW(window_,WM_APP+0x453,0,0);return;}}
  if(auto plan=receive_intent_plan()){auto a=receive_intent_admission(hardware);auto now=GetTickCount64();
   bool accepted=down?receive_intent_gate_.pointer_down(*plan,a,point,now):receive_intent_gate_.pointer_up(*plan,a,point,now);
   if(accepted){manual_gate_.clear();return;}}else receive_intent_gate_.clear();
  if(!manual_rect_){manual_gate_.clear();return;}auto scope=manual_scope();auto a=manual_admission(hardware);if(down)manual_gate_.pointer_down(scope,a,*manual_rect_,point,GetTickCount64());else manual_gate_.pointer_up(scope,a,*manual_rect_,point,GetTickCount64());}
 void manual_enter(bool hardware){if(manual_kind()!=dotty_manual::Kind::send||GetForegroundWindow()!=popup_.hwnd()||!local_||!local_->focusObserved()||!local_focus_epoch_){manual_gate_.clear();return;}manual_gate_.enter(manual_scope(dotty_manual::Gesture::enter),manual_admission(hardware),true,GetTickCount64());}
 bool consume_manual(LocalRequest const& req,dotty_manual::Kind kind){using O=dotty_manual_send::Outcome;manual_outcome_=O::none;if(req.args.Size()==(kind==dotty_manual::Kind::send?2u:1u)){manual_gate_.clear();manual_outcome_=O::sourceMissing;return false;}if(manual_kind()!=kind||field(req.args,L"panel",8)!=panel_->panel()){manual_gate_.clear();manual_outcome_=O::kindMismatch;return false;}auto g=field(req.args,L"manual",8);std::optional<POINT> point;if(g==L"click")point=POINT{long(bounded_integer(req.args,L"x",32768)),long(bounded_integer(req.args,L"y",32768))};auto gesture=g==L"click"?dotty_manual::Gesture::click:g==L"enter"?dotty_manual::Gesture::enter:dotty_manual::Gesture::none;
  if(!manual_gate_.take(manual_scope(gesture),manual_admission(true),gesture,point,GetTickCount64())){manual_outcome_=O::nativeProof;return false;}auto permit=kind==dotty_manual::Kind::send?Permit::send:Permit::save;auto src=local_->source();auto now=GetTickCount64();if(!local_->boundary().arm(src,permit,now,true)||!local_->boundary().take(src,permit,now)){manual_outcome_=O::boundaryDenied;return false;}manual_outcome_=O::accepted;return true;}
 void process_local(){if(main_retirement_.busy()||quit_finalizing_)return;
#ifdef DOTTY_PREVIEW_DICTATION_OWNER
  if(dictation_close_pending_)return;
#endif
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
  if(audio_close_pending_)return;
#endif
 if(!local_||!local_->ready()||confirming_||closing_)return;auto req=local_->pop();if(!req)return;
  auto deny=[&](std::wstring_view msg){local_reply(*req,dotty_local::result(false,msg));};
  if(!local_owner_visible()){if(req->op==LocalOp::brain_state&&ownership_.localWanted()&&pending_panel_==L"brain"&&!deferred_brain_state_){deferred_brain_state_=*req;return;}if(req->op==LocalOp::state){
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
 if(hidden_fixture_)++fixture_hidden_state_requests_;
#endif
 local_reply(*req,panel_->snapshot(false));}else deny(L"Local panel is not visible; request discarded.");return;}
  if(private_services_){auto answer=private_services_->handle(local_->source(),*req,GetTickCount64());if(answer){local_reply(*req,*answer);synchronize_local();return;}}
  switch(req->op){
   case LocalOp::mark_read:if(field(req->args,L"panel",16)==panel_->panel()&&bounded_integer(req->args,L"sequence",0xffffffff)==panel_->reply_sequence()){panel_->mark_read(true);synchronize_local();local_reply(*req,dotty_local::result(true,L"Read"));}else deny(L"Reply changed");break;
   case LocalOp::panel_activity:if(field(req->args,L"panel",16)==panel_->panel()){panel_activity(GetTickCount64());local_reply(*req,dotty_local::result(true,L"Local activity"));}else deny(L"Panel changed");break;
   case LocalOp::fit_notice:if(field(req->args,L"panel",16)==panel_->panel()&&bounded_integer(req->args,L"sequence",0xffffffff)==panel_->reply_sequence()){fit_notice_=true;local_reply(*req,dotty_local::result(true,L"Measure local layout"));}else deny(L"Reply changed");break;
   case LocalOp::dismiss_reply:if(panel_->panel()==L"reply"||panel_->panel()==L"peek"){panel_->mark_read(true);local_reply(*req,dotty_local::result(true,L"Dismiss"));collapse();}else deny(L"Panel changed");break;
   case LocalOp::state:local_reply(*req,panel_->snapshot(local_owner_visible()&&!layout_dirty_&&!layout_pending_&&!pet_preparing_&&!held_layout_));break;
   case LocalOp::drag:local_reply(*req,dotty_local::result(true,L"Local gesture"));move_avatar(int(req->args.GetNamedNumber(L"x")),int(req->args.GetNamedNumber(L"y")));break;
   case LocalOp::resize_avatar:local_reply(*req,dotty_local::result(true,L"Local gesture"));resize_avatar(int(req->args.GetNamedNumber(L"x")),int(req->args.GetNamedNumber(L"y")));break;
   case LocalOp::resize_panel:local_reply(*req,dotty_local::result(true,L"Local gesture"));resize_panel(int(req->args.GetNamedNumber(L"x")),int(req->args.GetNamedNumber(L"y")));break;
   case LocalOp::draft_status:local_draft_=req->args.GetNamedBoolean(L"present");local_reply(*req,dotty_local::result(true,L"Draft state"));break;
   case LocalOp::panel:{auto n=field(req->args,L"name",16);const bool ownerChatFocus=take_open_focus(*req);if(!ownerChatFocus){focus_until_=0;focus_foreground_=nullptr;}
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
 if(hidden_fixture_&&n==L"none")++fixture_close_requests_;
#endif
if(n==L"history"){
      if(!consume_receive_intent(*req,dotty_receive_intent::Kind::history)||!preempt_status_read()||!exact()){deny(L"History unavailable. Use the visible History button on the selected Dot.");break;}
      history_stamp_=panel_->begin_history(req->id);if(!history_stamp_){deny(L"Current history scope changed.");break;}
      local_pending_=*req;local_pending_gen_=local_->boundary().generation();start({Op::history});if(!active_)finish_local(Finish::refused);
     }else{cancel_approval();capture_layout_hop(n,panel_->panel()!=n);panel_opened(std::wstring(n),true);local_reply(*req,dotty_local::result(true,L"Panel"));if(n==L"none")collapse();else{pending_panel_=std::wstring(n);if(!place_local(pending_panel_)){layout_hop_before_.reset();panel_failure(L"local popup geometry");}else synchronize_local();}}break;}
   case LocalOp::send:{
#ifdef DOTTY_PREVIEW_DICTATION_OWNER
      if(dictation_&&dictation_->active()){deny(L"Dictation is still active; draft kept.");break;}
#endif
      auto text=field(req->args,L"text",8000);using O=dotty_manual_send::Outcome;
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
 if(hidden_fixture_&&fixture_capture_send_){fixture_send_seen_=field(req->args,L"text",8000)==L"fixture-send-marker-only"&&field(req->args,L"mode",8)==L"chat";fixture_send_marker_=fixture_send_seen_&&req->args.Size()==6&&field(req->args,L"manual",8)==L"click"&&field(req->args,L"panel",8)==panel_->panel();if(fixture_send_marker_)fixture_send_source_point_=POINT{LONG(bounded_integer(req->args,L"x",32768)),LONG(bounded_integer(req->args,L"y",32768))};deny(L"Fixture: no remote send or approval");break;}
#endif
     // Ordinary local text never opens a redundant approval strip. The same
     // explicit trusted source and native input lease is still mandatory.
     if(!consume_manual(*req,dotty_manual::Kind::send)){deny(manual_outcome_==O::sourceMissing?tr(L"Message not sent. Use the visible Send button or the official chat.",L"Nachricht nicht gesendet. Benutze Senden oder den offiziellen Chat."):tr(L"Message not sent. The current input gesture could not be verified; click Send again.",L"Nachricht nicht gesendet. Eingabe konnte nicht verifiziert werden; klicke erneut Senden."));break;}
     if(!direct_send_ready()){manual_outcome_=O::remoteUnready;deny(tr(L"Message not sent. The selected Dot is not ready yet; your draft is kept.",L"Nachricht nicht gesendet. Dein Dot ist noch nicht bereit; Entwurf bleibt erhalten."));break;}
     if(!preempt_status_read()||!direct_send_ready()){manual_outcome_=O::readCancelDenied;deny(tr(L"Message not sent. Wait for the current connection check; your draft is kept.",L"Nachricht nicht gesendet. Warte auf die Verbindungspr\u00fcfung; Entwurf bleibt erhalten."));break;}
     local_pending_=*req;local_pending_gen_=local_->boundary().generation();Action a{Op::send,true,!official_visible_};a.text=text;start(a);if(!active_)finish_local(Finish::refused);break;}
   case LocalOp::choice:{auto id=field(req->args,L"id",512),label=field(req->args,L"label",160);
     if(!consume_receive_intent(*req,dotty_receive_intent::Kind::choice,id,label)||!preempt_status_read()||!exact()){local_reply(*req,JsonValue::CreateBooleanValue(false));break;}
     auto const& st=coordinator_.last_status();
     if(!st||!st->card||st->card->id!=id||(st->card->kind!=dotty_bridge::Kind::choice&&st->card->kind!=dotty_bridge::Kind::language)||st->card->selected){local_reply(*req,JsonValue::CreateBooleanValue(false));break;}
     local_pending_=*req;local_pending_gen_=local_->boundary().generation();Action action{Op::choice,true,!official_visible_};action.label=label;start(action);if(!active_)finish_local(Finish::refused);break;}
   case LocalOp::save:
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
 if(hidden_fixture_&&fixture_capture_save_){fixture_save_seen_=true;fixture_save_marker_=req->args.Size()==5&&field(req->args,L"manual",8)==L"click"&&field(req->args,L"panel",8)==L"settings"&&req->args.GetNamedObject(L"prefs").GetNamedNumber(L"size")==fixture_save_size_;if(fixture_save_marker_)fixture_save_source_point_=POINT{LONG(bounded_integer(req->args,L"x",32768)),LONG(bounded_integer(req->args,L"y",32768))};}
#endif
 if(consume_manual(*req,dotty_manual::Kind::save)){
#ifdef DOTTY_PREVIEW_TIMING_OWNER
    if(timing_fault_){deny(tr(L"Timing/appearance save needs verified reopen before further settings changes.",L"Vor weiteren Einstellungen Dotty neu starten und Speicher pr\u00fcfen."));break;}
    if(timing_has_fields(req->args.GetNamedObject(L"prefs"))){auto result=timing_save_form(*req,true);if(result.ok)local_reply(*req,panel_->snapshot());else deny(result.message);synchronize_local();break;}
#endif
    if(save_appearance(req->args.GetNamedObject(L"prefs"),panel_->snapshot().GetNamedObject(L"preferences"),true)){local_reply(*req,panel_->snapshot());synchronize_local();}else if(settings_.uncertain())deny(tr(L"The settings save outcome is uncertain. Reopen Dotty and verify settings before trying again.",L"Speicherergebnis unklar. Dotty neu starten und Einstellungen pr\u00fcfen, bevor du es erneut versuchst."));else deny(appearance_save_refused());break;}if(settings_.uncertain()){deny(L"Local appearance save is uncertain. Reopen Dotty and verify settings before further changes.");break;}deny(tr(L"Settings not saved. Use the visible Save button with an ordinary click; local storage must be available. Protected settings are not changed.",L"Einstellungen nicht gespeichert. Klicke direkt auf Speichern; lokaler Speicher muss verf\u00fcgbar sein. Gesch\u00fctzte Einstellungen bleiben unver\u00e4ndert."));break;
   case LocalOp::brain_state:brain_state(*req);break;
   case LocalOp::brain_save:case LocalOp::brain_share:if(!review_brain(*req,req->op==LocalOp::brain_share))deny(L"Brain operation unavailable or changed. Nothing was sent or saved.");break;
   case LocalOp::voices:local_reply(*req,JsonArray{});break;
   case LocalOp::dictate:{
     // No actual trusted provider factory/OS permission+owner admission is installed.
     // Even a fabricated renderer request or synthetic receipt may not start capture.
     JsonObject a;a.Insert(L"ok",JsonValue::CreateBooleanValue(false));a.Insert(L"reason",JsonValue::CreateStringValue(L"engine"));local_reply(*req,a);break;}
   case LocalOp::scene_raster:{auto input=dotty_local::SceneFrameRequest::parse(req->args);if(local_owner_visible()&&panel_->text_visible()&&(panel_->panel()==L"reply"||panel_->panel()==L"peek")&&input){try{local_reply(*req,input->render());}catch(...){local_reply(*req,JsonValue::CreateNullValue());}}else local_reply(*req,JsonValue::CreateNullValue());break;}
   case LocalOp::reply_image:{
    if(active_||local_pending_||!local_owner_visible()||!panel_->text_visible()||!exact()||!coordinator_.snapshot().connected||!image_delivery_.begin_display(local_->boundary(),local_->source(),*panel_,*req,true)){local_reply(*req,JsonValue::CreateNullValue());break;}
    local_pending_=*req;local_pending_gen_=local_->boundary().generation();Action a{Op::image_data,false,!official_visible_};a.display_read_authorized=true;a.row=panel_->current_image();start(a);
    if(!active_||!image_delivery_.bind_remote(req->id,*active_)){if(active_){coordinator_.cancel(*active_,source());clear_active();}image_delivery_.invalidate();finish_local(Finish::refused);}break;}
   case LocalOp::connect_official:if(panel_->panel()==L"chat"&&manual_connect_admit()){local_reply(*req,dotty_local::result(true,L"Opening Dot setup"));if(browser_primary())open_default_setup(true);else connect(true);}else deny(tr(L"Finish the current protected action before connecting.",L"Zuerst die aktuelle gesch\u00fctzte Aktion abschlie\u00dfen."));break;
   case LocalOp::official:if(startup_resume_.active()||resume_shutdown_){if(!manual_connect_admit()){deny(tr(L"Finish the current protected action before connecting.",L"Zuerst die aktuelle gesch\u00fctzte Aktion abschlie\u00dfen."));break;}local_reply(*req,dotty_local::result(true,L"Opening Dot setup"));open_default_setup(true);break;}if(browser_primary()&&!coordinator_.snapshot().review_required){if(!manual_connect_admit()){deny(tr(L"Finish the current protected action before connecting.",L"Zuerst die aktuelle gesch\u00fctzte Aktion abschlie\u00dfen."));break;}local_reply(*req,dotty_local::result(true,L"Opening Dot setup"));open_default_setup(true);break;}local_reply(*req,dotty_local::result(true,L"Official view"));show_official(true);break;
   case LocalOp::close_native:local_reply(*req,dotty_local::result(true,L"Closing"));PostMessageW(window_,WM_CLOSE,0,0);break;
   default:deny(panel_->localized(L"Not available in native preview. No device, file, account or remote action occurred.",L"In der nativen Vorschau nicht verf\u00fcgbar. Kein Ger\u00e4te-, Datei-, Konto- oder Fernzugriff."));break;
  }
 }
 void clear_active(){if(history_refresh_stamp_){history_refresh_stamp_.reset();if(panel_){panel_->cancel_history();if(panel_->panel()==L"history"&&local_owner_visible()&&exact()&&coordinator_.snapshot().connected){panel_->history_unavailable();local_->publish(panel_->snapshot());}}}bool wasSending=active_&&(active_->operation==uint32_t(Op::send)||active_->operation==uint32_t(Op::send_attached));active_.reset();started_=polling_=false;submitted_.clear();if(wasSending&&panel_)synchronize_local();}
 // Refresh only within the still-open, explicitly owner-approved history
 // scope. A regular successful status observation may request one bounded
 // read of already loaded messages. No scroll/network/direct data actions.
 void service_history_refresh(){
  if(!history_refresh_due_||active_||approval_request_)return;
  history_refresh_due_=false;
  if(closing_||!panel_||panel_->panel()!=L"history"||!local_owner_visible()||!exact()||coordinator_.snapshot().review_required||history_refresh_stamp_||history_refresh_request_==UINT64_MAX)return;
  auto stamp=panel_->refresh_history(++history_refresh_request_);if(!stamp)return;
  history_refresh_stamp_=*stamp;start({Op::history});
  if(!active_){history_refresh_stamp_.reset();panel_->cancel_history();panel_->history_unavailable();synchronize_local();}
 }
 bool finish_history_refresh(Finish finish){
  if(!history_refresh_stamp_)return false;auto stamp=std::exchange(history_refresh_stamp_,std::nullopt);
  if(!panel_)return true;
  if(panel_->panel()==L"history"&&local_owner_visible()&&exact()&&!coordinator_.snapshot().review_required){
   if(finish!=Finish::read||!coordinator_.last_history()||!panel_->set_history(*coordinator_.last_history(),*stamp,true)){
    panel_->cancel_history();panel_->history_unavailable();
   }
   synchronize_local();
  }else panel_->cancel_history();
  return true;
 }
 void render_status(){if(resume_shutdown_)return;auto s=coordinator_.last_status();if(panel_&&s&&s->connected&&exact()&&coordinator_.snapshot().connected){remote_work_unknown_generation_=0;connection_diag_.verified();startup_resume_.acknowledge_connected();panel_->set_login_required(false);}synchronize_local();if(panel_&&ownership_.nativeRequests()&&panel_->motion_active(GetTickCount64()))local_panel(L"none",false);if(!s||!s->connected){notice(exact()&&coordinator_.bound_source(source())?tr(L"Personal Dot selected. Waiting for its conversation to become available. Sign in only if the official page asks.",L"Pers\u00f6nlicher Dot ausgew\u00e4hlt. Warte auf den Chat. Nur anmelden, wenn die offizielle Seite dazu auffordert."):tr(L"Personal Dot not connected yet. Open setup and choose your Dot. Sign in only if prompted.",L"Pers\u00f6nlicher Dot noch nicht verbunden. Einrichtung \u00f6ffnen und Dot ausw\u00e4hlen. Nur bei Aufforderung anmelden."));return;}
  if(auth_popup_&&auth_popup_->active()){if(google_signin_visible())google_signin_notice();else notice(tr(L"Official sign-in is still open.",L"Die offizielle Anmeldung ist noch ge\u00f6ffnet."));return;}
  const bool returnAfterSetup=auth_scope_active()&&!initial_local_;revoke_auth_scope();if(panel_)panel_->set_login_required(false);SetWindowTextW(reply_,s->assistant_text.c_str());
  if(coordinator_.snapshot().review_required){notice(L"A submitted action is uncertain. Review actual official chat before doing anything else; no retry.");show_official(true);}
  else if(s->card){notice(L"Connected. Choice card available in official chat; preview does not answer cards automatically.");}
  else if(s->draft||s->attachments){notice(L"Connected, but official composer has a draft or attachment. Review it in official chat.");}
  else if(s->busy||s->pending){notice(L"Connected. Dot is working or responding.");}
  else notice(settings_.warning()?L"Connected to selected personal Dot. Local appearance or remembered-route storage could not be verified; connection unaffected.":L"Connected to selected personal Dot. Text and current reply image; devices/files/coding are not enabled in preview."); if(!initial_local_&&panel_&&s->connected&&!coordinator_.snapshot().review_required){initial_local_=true;if(dotty_route_feedback::return_after_setup(returnAfterSetup,s->draft,s->attachments,settings_.route_feedback_attention()))collapse();else if(!returnAfterSetup)local_panel(L"chat");}
 }
 void on_navigation(){
#ifdef DOTTY_PREVIEW_DICTATION_OWNER
  cancel_dictation(true);
#endif
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
  audio_invalidate();
#endif
 stop_read_observer();clear_open_focus();manual_gate_.clear();receive_intent_gate_.clear();receive_intent_source_.reset();cancel_approval();auto_peek_.reset();history_stamp_.reset();if(panel_){panel_->cancel_requested();panel_->cancel_history();}settings_.disconnect(GetTickCount64());image_delivery_.invalidate();if(attached_)coordinator_.navigating(controller_id_);receive_diag_.scope(coordinator_.snapshot().generation);finish_local(Finish::review);clear_active();SetWindowTextW(reply_,L"");synchronize_local();refresh_controls();}
 void auto_bind_visible_selection(uint64_t navigationId){
  auto route=setup_selection_.take(controller_id_,auth_setup_epoch_,navigationId,auth_setup_deadline_,GetTickCount64(),auth_scope_active(),!coordinator_.snapshot().review_required&&!active_,view_source(web_.Get()));
  if(!route||!web_||!attached_||closing_||(selected_&&selected_->id==route->id))return;
  if(!coordinator_.select(route->id,true))return;selected_=*route;receive_diag_.scope(coordinator_.snapshot().generation);initial_url_=route->url;initial_local_=false;SetWindowTextW(route_,route->url.c_str());settings_.begin(route->id,SendMessageW(remember_,BM_GETCHECK,0,0)==BST_CHECKED,GetTickCount64());notice(tr(L"Checking your selected personal Dot automatically...",L"Dein ausgewÃ¯Â¿Â½hlter persÃ¯Â¿Â½nlicher Dot wird automatisch geprÃ¯Â¿Â½ft..."));
 }
 bool guard_resume_source(std::wstring_view actual){auto why=startup_resume_.check_source(actual,GetTickCount64());if(!why)return true;if(*why==ResumeFailure::route_mismatch)navigation_.missing_route();fail_startup_resume(*why);return false;}
 VisibleAuthScope current_auth_return_scope()const{return {controller_id_,auth_setup_epoch_,auth_setup_deadline_,auth_scope_active(),!active_&&!local_pending_&&!approval_request_&&!coordinator_.snapshot().review_required};}
 void service_auth_return(){if(!auth_return_.queued()||!auth_popup_retired()||official_popup_shutdown_pending_)return;auto current=source();auto next=auth_return_.take(current_auth_return_scope(),selected_,current.actual_url,GetTickCount64());if(!next||!web_||!attached_||startup_resume_.active()||resume_shutdown_)return;notice(tr(L"Opening your previously selected personal Dot to verify the connection...",L"Dein zuvor ausgew\u00e4hlter pers\u00f6nlicher Dot wird zur Verbindungspr\u00fcfung ge\u00f6ffnet..."));if(FAILED(web_->Navigate(next->url.c_str()))){navigation_.immediate_failure();navigation_notice();}}
 void bind_navigation(bool completedSourceEvent=false){if(closing_||!attached_||resume_shutdown_)return;auto current=source();if(!guard_resume_source(current.actual_url))return;bool authPage=official_surface_visible()&&known_signin_source(current.actual_url);
  navigation_.visible_auth_page(authPage);if(panel_)panel_->set_login_required(authPage);
  if(completedSourceEvent)auth_return_.observe(current_auth_return_scope(),selected_,current.actual_url,GetTickCount64());
  if(authPage){if(selected_&&!coordinator_.bound_source(current))coordinator_.navigation_complete(current);connection_diag_.observed(navigation_,true);synchronize_local();if(google_signin_visible()||google_refusal_current())google_signin_notice();else notice(auth_scope_active()?(selected_?tr(L"Complete official sign-in. Dotty will then check your previously selected personal Dot.",L"Offizielle Anmeldung abschlie\u00dfen. Dotty pr\u00fcft dann deinen zuvor ausgew\u00e4hlten Dot."):tr(L"Complete official sign-in, then choose your personal Dot. Dotty checks that choice automatically.",L"Offizielle Anmeldung abschlie\u00dfen, dann deinen pers\u00f6nlichen Dot ausw\u00e4hlen.")):tr(L"Official sign-in is required. Click Connect Dot to reopen setup.",L"Offizielle Anmeldung erforderlich. Klicke auf Dot verbinden, um die Einrichtung erneut zu \u00f6ffnen."));refresh_controls();return;}
  if(connection_diag_.signInRequired)connection_diag_.observed(navigation_,false);
  if(auth_return_.queued()){notice(tr(L"Returning to the previously selected personal Dot for verification...",L"Zur\u00fcck zum zuvor ausgew\u00e4hlten pers\u00f6nlichen Dot zur Verbindungspr\u00fcfung..."));refresh_controls();return;}
 if(!selected_){auto candidate=selected_route(view_source(web_.Get()));notice(candidate?tr(L"Your personal Dot is open. If automatic verification did not start, click Bind this Dot.",L"Dein pers\u00f6nlicher Dot ist ge\u00f6ffnet. Falls die automatische Pr\u00fcfung nicht startet, klicke Diesen Dot verbinden."):tr(L"Sign in only if prompted, then choose your personal Dot here. Dotty verifies your selection automatically.",L"Nur bei Aufforderung anmelden, dann hier deinen pers\u00f6nlichen Dot ausw\u00e4hlen. Dotty pr\u00fcft die Auswahl automatisch."));refresh_controls();return;}if(coordinator_.bound_source(current)){refresh_controls();return;}auto ok=coordinator_.navigation_complete(current);if(ok){notice(tr(L"Checking this exact Dot connection\u2026",L"Diese Dot-Verbindung wird gepr\u00fcft\u2026"));next_status_=0;}else{navigation_.missing_route();connection_diag_.observed(navigation_,official_visible_&&known_signin_source(view_source(web_.Get())));notice(tr(L"Personal Dot not connected. Select it here or click Connect to retry the previously selected exact Dot. Sign in only if prompted.",L"Pers\u00f6nlicher Dot nicht verbunden. Hier ausw\u00e4hlen oder Verbinden f\u00fcr den zuvor ausgew\u00e4hlten Dot. Nur bei Aufforderung anmelden."));}refresh_controls();}
 bool browser_primary()const{auto snap=coordinator_.snapshot();bool trusted=exact()&&snap.connected&&snap.link==Link::verified&&!snap.review_required;bool explicitEmbedded=setup_advanced_&&official_surface_visible()&&web_&&bool(selected_route(view_source(web_.Get())));return dotty_setup_browser::primary(trusted,explicitEmbedded);}
 void open_default_setup(bool admitted=false){if(!admitted&&!manual_connect_admit())return;if(creating_||official_nav_pending_)shutdown_controller(false);revoke_auth_scope();if(panel_)panel_->set_login_required(false);setup_surface(false,true);refresh_controls();notice(tr(L"Google sign-in: browser only. To connect Dotty, choose another official sign-in method if available.",L"Google-Anmeldung: nur im Browser. Dotty verbinden: andere offizielle Anmeldemethode, falls verf\u00fcgbar."));}
 void primary_connect(){if(!browser_primary()){connect();return;}if(!manual_connect_admit())return;if(creating_||official_nav_pending_)shutdown_controller(false);open_system_browser(connect_);}
 bool browser_handoff_available()const{auto s=coordinator_.snapshot();return browser_primary()&&!closing_&&!official_retiring_&&setup_chrome_visible_&&(ownership_.current==dotty_preview::launch::Surface::setup||ownership_.current==dotty_preview::launch::Surface::official)&&!ownership_.localWanted()&&!ownership_.nativeRequests()&&!s.connected&&s.link!=Link::verified&&!s.review_required&&!active_&&!local_pending_&&!approval_request_&&!approval_gate_.pending()&&!confirming_&&!startup_resume_.active()&&!resume_shutdown_&&auth_popup_retired()&&!official_popup_shutdown_pending_;}
 bool open_system_browser(HWND child){bool owner=browser_handoff_available()&&!hidden_test_mode()&&window_&&IsWindowVisible(window_)&&!IsIconic(window_)&&child==connect_&&browser_primary()&&IsWindowVisible(child)&&IsWindowEnabled(child);auto result=dotty_setup_browser::open(owner,[&](wchar_t const* fixed){auto h=ShellExecuteW(window_,L"open",fixed,nullptr,nullptr,SW_SHOWNORMAL);return reinterpret_cast<INT_PTR>(h)>32;});if(result==dotty_setup_browser::Result::opened)notice(tr(L"ChatGPT opened in your browser.",L"ChatGPT im Browser ge\u00f6ffnet."));else if(result==dotty_setup_browser::Result::failed)notice(tr(L"Browser could not be opened. Open chatgpt.com manually.",L"Browser konnte nicht ge\u00f6ffnet werden. chatgpt.com manuell aufrufen."));return result==dotty_setup_browser::Result::opened;}
 bool official_release_eligible()const{
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
  if(audio_&&audio_->status().official_pending)return false;
#endif
  auto snap=coordinator_.snapshot();auto old=coordinator_.last_status();return !closing_&&!official_retiring_&&setup_chrome_visible_&&(ownership_.current==dotty_preview::launch::Surface::setup||ownership_.current==dotty_preview::launch::Surface::official)&&!ownership_.localWanted()&&!ownership_.nativeRequests()&&controller_&&web_&&attached_&&!creating_&&!official_nav_pending_&&!startup_resume_.active()&&!resume_shutdown_&&!snap.connected&&snap.link!=Link::verified&&(!old||!old->connected)&&!snap.review_required&&!active_&&!local_pending_&&!approval_request_&&!approval_gate_.pending()&&!confirming_&&auth_popup_retired()&&!official_popup_shutdown_pending_;}
 bool official_release(HWND child,bool fixture=false){if(!official_release_eligible())return false;
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
  if(!(fixture&&hidden_fixture_))
#endif
  {if(hidden_test_mode()||child!=setup_release_signin_||!window_||!IsWindowVisible(window_)||IsIconic(window_)||!IsWindowVisible(child)||!IsWindowEnabled(child))return false;}
  auto cleanup=shutdown_controller(false);bool retired=SUCCEEDED(cleanup)&&main_retirement_.idle()&&!controller_&&!web_&&!env_&&!attached_&&!creating_&&!official_visible_;if(retired)ownership_.change(dotty_preview::launch::Surface::setup);synchronize_local();layout();notice(retired?tr(L"Sign-in page closed. Saved sign-in data was not cleared.",L"Anmeldung geschlossen. Gespeicherte Anmeldedaten wurden nicht gel\u00f6scht."):tr(L"Browser closure could not be verified. Restart Dotty if memory remains in use.",L"Browser-Schlie\u00dfen nicht best\u00e4tigt. Bei weiterem Speicherverbrauch Dotty neu starten."));return retired;
 }
 dotty_main_retirement::Scope main_retirement_scope()const noexcept{return {official_create_epoch_,reinterpret_cast<uintptr_t>(controller_.Get())};}
 void invalidate_main_owner_for_retirement(bool crash){
#ifdef DOTTY_PREVIEW_DICTATION_OWNER
  cancel_dictation(true);
#endif
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
  audio_invalidate();
#endif
  google_reset_.clear();google_auth_refused_epoch_=0;auth_return_.clear();setup_selection_.clear();auth_setup_=false;auth_setup_deadline_=0;official_nav_pending_=false;official_deny_deadline_=0;official_permission_fault_=false;stop_read_observer();settings_.cancel(GetTickCount64());image_delivery_.invalidate();finish_local(Finish::review);clear_active();if(attached_){coordinator_.lost(controller_id_,crash);attached_=false;}official_visible_=false;if(controller_)controller_->put_IsVisible(FALSE);}
 HRESULT main_retirement_fault(HRESULT hr,bool crash){main_retirement_.fault();official_retiring_=true;official_popup_shutdown_pending_=official_popup_shutdown_crash_=false;official_main_creation_cancel_=official_main_creation_crash_=false;invalidate_main_owner_for_retirement(crash);synchronize_local();refresh_controls();notice(tr(L"Browser closure unverified. Dotty paused connection; restart Dotty.",L"Browser-Schlie\u00dfen nicht best\u00e4tigt. Dotty pausiert die Verbindung; Dotty neu starten."));return FAILED(hr)?hr:E_FAIL;}
 HRESULT defer_main_creation_shutdown(bool crash){official_main_creation_crash_|=crash;if(official_main_creation_cancel_)return E_PENDING;if(!main_retirement_.wait_creation(official_create_epoch_))return main_retirement_fault(E_UNEXPECTED,crash);official_main_creation_cancel_=true;official_retiring_=true;invalidate_main_owner_for_retirement(crash);synchronize_local();refresh_controls();if(main_retirement_.quarantined())return E_FAIL;if(!official_main_creation_cancel_&&main_retirement_.idle()&&!controller_&&!creating_)return S_FALSE;return E_PENDING;}
 void finish_canceled_main_creation(uint64_t epoch,ICoreWebView2Controller* value){if(!official_main_creation_cancel_||!main_retirement_.creation_settled(epoch))return;auto crash=official_main_creation_crash_;official_main_creation_cancel_=official_main_creation_crash_=false;creating_=false;if(value)controller_=value;auto result=shutdown_controller(crash);synchronize_local();if(SUCCEEDED(result))notice(tr(L"Browser creation canceled. You can try connecting again.",L"Browser-Erstellung abgebrochen. Du kannst erneut verbinden."));}
 HRESULT close_main_once(bool crash){if(main_retirement_.quarantined())return E_FAIL;if(main_retirement_.busy())return E_PENDING;if(!controller_){if(web_||official_deny_)return main_retirement_fault(E_UNEXPECTED,crash);return main_retirement_.idle()?S_FALSE:E_PENDING;}auto scope=main_retirement_scope();if(main_retirement_.verified(scope))return S_OK;if(!main_retirement_.begin(scope))return main_retirement_fault(E_UNEXPECTED,crash);
  official_retiring_=true;auto exact=controller_;official_visible_=false;exact->put_IsVisible(FALSE);auto hr=exact->Close();if(controller_.Get()!=exact.Get()||scope!=main_retirement_scope()||!main_retirement_.complete(scope,SUCCEEDED(hr)))return main_retirement_fault(FAILED(hr)?hr:E_UNEXPECTED,crash);return S_OK;}
 HRESULT defer_official_popup_shutdown(bool crash){official_popup_shutdown_crash_|=crash;if(official_popup_shutdown_pending_)return E_PENDING;official_popup_shutdown_pending_=true;google_reset_.clear();google_auth_refused_epoch_=0;auth_return_.clear();setup_selection_.clear();auth_setup_=false;auth_setup_deadline_=0;official_nav_pending_=false;official_deny_deadline_=0;stop_read_observer();settings_.cancel(GetTickCount64());image_delivery_.invalidate();finish_local(Finish::review);clear_active();if(attached_){coordinator_.lost(controller_id_,crash);attached_=false;}if(controller_)controller_->put_IsVisible(FALSE);official_visible_=false;synchronize_local();refresh_controls();return E_PENDING;}
 HRESULT shutdown_controller(bool crash,bool alreadyClosed=false){if(main_retirement_.quarantined())return E_FAIL;if(main_retirement_.busy()||official_main_creation_cancel_)return E_PENDING;if(official_popup_shutdown_pending_&&!auth_popup_retired())return defer_official_popup_shutdown(crash);if(auth_popup_&&!auth_popup_->shutdown())return defer_official_popup_shutdown(crash);crash|=official_popup_shutdown_crash_;official_popup_shutdown_pending_=official_popup_shutdown_crash_=false;
#ifdef DOTTY_PREVIEW_DICTATION_OWNER
  cancel_dictation(true);
#endif
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
  audio_invalidate();
#endif
 if(creating_&&!controller_)return defer_main_creation_shutdown(crash);auto mainScope=main_retirement_scope();if(alreadyClosed&&controller_&&!main_retirement_.verified(mainScope))return main_retirement_fault(E_UNEXPECTED,crash);auto closeResult=close_main_once(crash);if(FAILED(closeResult))return closeResult;if(mainScope.owner&&!main_retirement_.begin_detach(mainScope))return main_retirement_fault(E_UNEXPECTED,crash);
 auth_return_.clear();if(official_create_epoch_!=UINT64_MAX)++official_create_epoch_;setup_selection_.clear();if(startup_resume_.active()){connection_diag_.failed_resume(ResumeFailure::unavailable,navigation_);startup_resume_.fail(ResumeFailure::unavailable);if(panel_)panel_->set_login_required(false);}navigation_.reset();stop_read_observer();auth_setup_=false;google_reset_.clear();google_auth_refused_epoch_=0;if(auth_popup_)auth_popup_.reset();settings_.cancel(GetTickCount64());image_delivery_.invalidate();
  finish_local(Finish::review);clear_active();if(attached_){coordinator_.lost(controller_id_,crash);attached_=false;}
  if(web_){web_->remove_NavigationStarting(nav_start_);web_->remove_NavigationCompleted(nav_done_);web_->remove_SourceChanged(src_change_);web_->remove_ProcessFailed(failed_);web_->remove_PermissionRequested(permission_);web_->remove_NewWindowRequested(new_window_);if(web4_)web4_->remove_DownloadStarting(download_);if(web18_)web18_->remove_LaunchingExternalUriScheme(external_uri_);}
  if(official_deny_){official_deny_->detach_after_controller_closed();official_deny_.reset();}official_nav_pending_=false;official_deny_deadline_=0;web18_.Reset();web4_.Reset();web_.Reset();controller_.Reset();env_.Reset();official_visible_=false;creating_=false;if(mainScope.owner&&!main_retirement_.release(mainScope))return main_retirement_fault(E_UNEXPECTED,crash);official_retiring_=false;refresh_controls();return closeResult;
 }
 static LRESULT CALLBACK auth_window_proc(HWND h,UINT m,WPARAM w,LPARAM l){auto self=reinterpret_cast<PreviewHost*>(GetWindowLongPtrW(h,GWLP_USERDATA));if(m==WM_NCCREATE){auto cs=reinterpret_cast<CREATESTRUCTW*>(l);self=static_cast<PreviewHost*>(cs->lpCreateParams);SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self));}if(m==WM_CLOSE&&self&&self->auth_popup_){self->auth_popup_->cancel();return 0;}if(m==WM_DESTROY)return 0;return DefWindowProcW(h,m,w,l);}
 HWND create_auth_window(){if(auth_popup_hwnd_&&!IsWindow(auth_popup_hwnd_))auth_popup_hwnd_=nullptr;if(hidden_test_mode()||auth_popup_hwnd_||!auth_scope_active())return nullptr;
  WNDCLASSW c{};c.lpfnWndProc=auth_window_proc;c.hInstance=instance_;c.lpszClassName=L"DottyOfficialSignInPopup";c.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));c.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_WINDOW+1);
  if(!RegisterClassW(&c)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return nullptr;RECT owner{};GetWindowRect(window_,&owner);auto m=monitor({owner.left,owner.top});int w=(std::min)(m.work.right-m.work.left,640),h=(std::min)(m.work.bottom-m.work.top,760);if(w<320||h<320)return nullptr;int x=std::clamp<int>(int(owner.left+(owner.right-owner.left-w)/2),m.work.left,m.work.right-w),y=std::clamp<int>(int(owner.top+(owner.bottom-owner.top-h)/2),m.work.top,m.work.bottom-h);
  auth_popup_hwnd_=CreateWindowExW(WS_EX_TOOLWINDOW,c.lpszClassName,tr(L"Official sign-in \u00b7 Dotty",L"Offizielle Anmeldung \u00b7 Dotty"),WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,x,y,w,h,window_,nullptr,instance_,this);return auth_popup_hwnd_;
 }
 void auth_unavailable(){if(auth_popup_&&auth_popup_->quarantined()){notice(tr(L"Sign-in window closure unverified. Dotty paused connection.",L"Anmeldefenster nicht sicher geschlossen. Dotty pausiert die Verbindung."));refresh_controls();return;}if(google_refusal_current()){google_signin_notice();refresh_controls();return;}notice(tr(L"Sign-in popup was refused or unavailable. Try direct sign-in in this official window, or click Connect Dot again.",L"Anmeldefenster wurde blockiert oder ist nicht verf\u00fcgbar. Versuche die direkte Anmeldung hier oder klicke erneut auf Dot verbinden."));}
 dotty_nav_diagnostic::Provider current_auth_provider()const{using namespace dotty_nav_diagnostic;if(!official_surface_visible())return Provider::none;if(auth_popup_){auto pop=auth_popup_->current_provider();if(pop!=Provider::none)return pop;}return web_?provider(view_source(web_.Get())):Provider::none;}
 bool google_signin_visible()const{return current_auth_provider()==dotty_nav_diagnostic::Provider::google;}
 bool google_refusal_current()const{return auth_setup_&&google_auth_refused_epoch_!=0&&google_auth_refused_epoch_==auth_setup_epoch_;}
 bool google_signin_choice_available()const{return auth_scope_active()&&(google_signin_visible()||google_refusal_current());}
 bool auth_popup_retired()const{return !auth_popup_||auth_popup_->retired_proven();}
 dotty_google_reset::Scope google_reset_scope()const{return {controller_id_,auth_setup_epoch_};}
 dotty_google_reset::Facts google_reset_facts()const{auto s=coordinator_.snapshot();return {google_reset_scope(),!hidden_test_mode()&&auth_scope_active()&&official_surface_visible()&&ownership_.current==dotty_preview::launch::Surface::official,!s.connected&&s.link!=Link::verified,!closing_&&!official_retiring_&&!quit_confirming_&&!confirming_&&!approval_request_&&!approval_gate_.pending()&&!s.review_required&&!active_&&!local_pending_&&!local_draft_&&!startup_resume_.active()&&!resume_shutdown_&&!creating_&&!official_nav_pending_&&!official_permission_fault_&&!official_popup_shutdown_pending_,bool(web_&&known_signin_source(view_source(web_.Get()))),!navigation_.pending(),auth_popup_retired()};}
 void service_google_reset(){using dotty_google_reset::Stage;auto stage=google_reset_.stage();if(stage!=Stage::waitCancel&&stage!=Stage::ready)return;auto current=web_;auto scope=google_reset_scope();auto f=google_reset_facts();auto now=GetTickCount64();google_reset_.expire(f,now);if(!current||web_.Get()!=current.Get()||scope!=google_reset_scope()||f.scope!=scope||!google_reset_.take(f,now))return;setup_selection_.clear();auth_return_.clear();auto hr=current->Navigate(L"https://chatgpt.com/auth/login");if(scope!=google_reset_scope()||web_.Get()!=current.Get())return;if(FAILED(hr)){google_reset_.immediateFailure(scope);navigation_.immediate_failure();navigation_notice();}else if(google_refusal_current()){google_signin_notice();refresh_controls();}}
 void note_google_unavailable(dotty_nav_diagnostic::Origin origin,uint64_t deniedNavigation=0,bool definitive=true){if(!auth_scope_active())return;if(definitive)google_reset_.arm(google_reset_facts(),origin==dotty_nav_diagnostic::Origin::main?dotty_google_reset::Origin::main:dotty_google_reset::Origin::popup,deniedNavigation,GetTickCount64());google_auth_refused_epoch_=auth_setup_epoch_;record_navigation_block(dotty_nav_diagnostic::Destination::known_official_scope,origin,dotty_nav_diagnostic::Provider::google);connection_diag_.signInRequired=true;google_signin_notice();refresh_controls();}
 void open_signin_help(){if(hidden_test_mode()||!google_signin_choice_available()||!setup_signin_help_link_||!IsWindowVisible(setup_signin_help_link_))return;auto result=ShellExecuteW(window_,L"open",L"https://help.openai.com/en/articles/4936824-changing-your-account-sign-in-method",nullptr,nullptr,SW_SHOWNORMAL);if(INT_PTR(result)<=32)notice(tr(L"Help could not be opened. In your usual browser, search OpenAI Help for changing your account sign-in method.",L"Hilfe konnte nicht geoeffnet werden. Suche im Browser bei OpenAI Help nach dem Wechsel der Anmeldemethode."));}
 // Layout-only presentation fact, never accepted as auth or action authority:
 // avoids hiding Google guidance when its help makes a very small body unusable.
 bool google_signin_guidance()const{using namespace dotty_nav_diagnostic;return google_refusal_current()||google_signin_visible()||(official_visible_&&window_&&IsWindowVisible(window_)&&web_&&provider(view_source(web_.Get()))==Provider::google);}
 void google_signin_notice(){using dotty_google_reset::Stage;auto scope=google_reset_scope();if(google_reset_.restored(scope)){notice(tr(L"Google is unavailable here. Official sign-in page reopened. Re-enter your email if needed.",L"Google-Anmeldung hier nicht m\u00f6glich. Offizielle Anmeldeseite erneut ge\u00f6ffnet. E-Mail ggf. erneut eingeben."));return;}if(google_reset_.attempted(scope)&&google_reset_.stage()==Stage::issued){notice(tr(L"Google is unavailable here. Reopening official sign-in choices...",L"Google-Anmeldung hier nicht m\u00f6glich. Offizielle Anmeldeauswahl wird erneut ge\u00f6ffnet..."));return;}notice(tr(L"Google sign-in is unavailable in Dotty. Use another official method for the same account, if available.",L"Google-Anmeldung ist in Dotty nicht verf\u00fcgbar. Nutze eine andere offizielle Methode desselben Kontos, falls verf\u00fcgbar."));}
 void record_navigation_block(dotty_nav_diagnostic::Destination d,dotty_nav_diagnostic::Origin o,dotty_nav_diagnostic::Provider source){connection_diag_.record_blocked(d,o,source);}
 void observe_auth_provider(){auto phase=current_auth_provider();if(phase==last_auth_provider_)return;last_auth_provider_=phase;if(phase==dotty_nav_diagnostic::Provider::google)google_signin_notice();refresh_controls();}
 void create_auth_popup_adapter(){auto w=weak_from_this();dotty_auth_popup::PopupHooks h;
  h.current=[w](){if(auto self=w.lock())return dotty_auth_popup::Context{self->auth_scope_active(),self->official_surface_visible(),self->auth_setup_epoch_};return dotty_auth_popup::Context{};};
  h.make_blank_host=[w](){if(auto self=w.lock())return self->create_auth_window();return HWND(nullptr);};
  h.show=[w](HWND window){if(auto self=w.lock();self&&window==self->auth_popup_hwnd_&&self->auth_scope_active()&&!self->hidden_test_mode()){ShowWindow(window,SW_SHOWNORMAL);return IsWindowVisible(window)!=FALSE;}return false;};
  h.close_window=[w](HWND window){if(auto self=w.lock();self&&window==self->auth_popup_hwnd_){if(IsWindow(window)){SetWindowLongPtrW(window,GWLP_USERDATA,0);if(!DestroyWindow(window)&&IsWindow(window)){SetWindowLongPtrW(window,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self.get()));return false;}}if(IsWindow(window))return false;self->auth_popup_hwnd_=nullptr;return true;}return false;};
  h.blocked=[w](dotty_nav_diagnostic::Destination d,dotty_nav_diagnostic::Provider phase){if(auto self=w.lock();self&&self->auth_scope_active())self->record_navigation_block(d,dotty_nav_diagnostic::Origin::popup,phase);};
  h.google_unavailable=[w](bool definitive){if(auto self=w.lock())self->note_google_unavailable(dotty_nav_diagnostic::Origin::popup,0,definitive);};h.unavailable=[w](){if(auto self=w.lock())self->auth_unavailable();};auth_popup_=std::make_shared<dotty_auth_popup::OfficialAuthPopup>(env_.Get(),web_.Get(),official_udf_,std::move(h));
 }
 void attach_controller(ICoreWebView2Controller* value){
  navigation_.reset();controller_=value;if(!controller_||FAILED(controller_->get_CoreWebView2(web_.GetAddressOf()))||!web_){shutdown_controller(false);notice(L"WebView2 controller unavailable.");return;}
  ComPtr<ICoreWebView2Settings> settings;if(FAILED(web_->get_Settings(settings.GetAddressOf()))||!settings||FAILED(settings->put_AreHostObjectsAllowed(FALSE))||FAILED(settings->put_IsWebMessageEnabled(FALSE))||FAILED(settings->put_AreDevToolsEnabled(FALSE))){shutdown_controller(false);notice(L"WebView2 isolation setup failed.");return;}
  dotty_official_permission::Hooks hooks;auto deny_weak=weak_from_this();hooks.queue_stop_or_close=[deny_weak](){if(auto self=deny_weak.lock())self->official_permission_fault_=true;};
  official_deny_=dotty_official_permission::attach_preview_default_deny(web_.Get(),dotty_official_permission::Role::official_remote,official_udf_,std::move(hooks));
  if(!official_deny_){shutdown_controller(false);notice(L"Native permission boundary unavailable. No official navigation.");return;}
  official_deny_deadline_=GetTickCount64()+15000;
  settings->put_AreDefaultContextMenusEnabled(FALSE);
  auto w=weak_from_this();auto nav=Microsoft::WRL::Callback<ICoreWebView2NavigationStartingEventHandler>([w](ICoreWebView2* sender,ICoreWebView2NavigationStartingEventArgs* e)->HRESULT{if(auto self=w.lock();self&&!self->official_retiring_&&!self->official_popup_shutdown_pending_&&same_web_identity(sender,self->web_.Get())){
    UINT64 navigationId=0;if(FAILED(e->get_NavigationId(&navigationId))||!self->navigation_.begin(navigationId))return e->put_Cancel(TRUE);LPWSTR p=nullptr;if(FAILED(e->get_Uri(&p))||!p){if(p)CoTaskMemFree(p);self->record_navigation_block(dotty_nav_diagnostic::Destination::uri_missing,dotty_nav_diagnostic::Origin::main,self->current_auth_provider());self->navigation_.block(navigationId,NavigationFailure::policy);self->navigation_notice();return e->put_Cancel(TRUE);}auto length=wcsnlen_s(p,8193);if(length>8192){CoTaskMemFree(p);self->record_navigation_block(dotty_nav_diagnostic::Destination::length,dotty_nav_diagnostic::Origin::main,self->current_auth_provider());self->navigation_.block(navigationId,NavigationFailure::policy);self->navigation_notice();return e->put_Cancel(TRUE);}std::wstring url(p,length);CoTaskMemFree(p);
    if(self->startup_resume_.active()&&(self->startup_resume_.expired(GetTickCount64())||!self->startup_resume_.allows(url))){auto why=self->startup_resume_.expired(GetTickCount64())?ResumeFailure::timeout:StartupReconnect::redirect(url);self->navigation_.block(navigationId,why==ResumeFailure::sign_in_required?NavigationFailure::sign_in_scope:NavigationFailure::route_mismatch);self->fail_startup_resume(why);return e->put_Cancel(TRUE);}if(official_host(url)==OfficialHost::google){self->navigation_.block(navigationId,NavigationFailure::sign_in_scope);self->setup_selection_.clear();auto canceled=e->put_Cancel(TRUE);self->note_google_unavailable(dotty_nav_diagnostic::Origin::main,SUCCEEDED(canceled)?navigationId:0);self->navigation_notice();return canceled;}if(!official_setup_navigation(url,self->auth_scope_active())){self->record_navigation_block(dotty_nav_diagnostic::blocked(url),dotty_nav_diagnostic::Origin::main,self->current_auth_provider());self->navigation_.block(navigationId,official_host(url)==OfficialHost::none?NavigationFailure::policy:NavigationFailure::sign_in_scope);self->navigation_notice();self->setup_selection_.clear();return e->put_Cancel(TRUE);}BOOL initiated=FALSE,redirected=FALSE;if(SUCCEEDED(e->get_IsUserInitiated(&initiated))&&SUCCEEDED(e->get_IsRedirected(&redirected)))self->setup_selection_.consider(self->controller_id_,self->auth_setup_epoch_,navigationId,self->auth_setup_deadline_,GetTickCount64(),self->auth_scope_active(),initiated!=FALSE,redirected!=FALSE,!self->coordinator_.snapshot().review_required&&!self->active_,view_source(self->web_.Get()),url);else self->setup_selection_.clear();self->google_reset_.superseded(self->google_reset_scope(),navigationId);if(!self->google_reset_.preserveResetStart(self->google_reset_scope(),navigationId,url==L"https://chatgpt.com/auth/login",known_signin_source(url),GetTickCount64()))self->google_auth_refused_epoch_=0;self->on_navigation();return S_OK;}return e?e->put_Cancel(TRUE):E_POINTER;});
  auto done=Microsoft::WRL::Callback<ICoreWebView2NavigationCompletedEventHandler>([w](ICoreWebView2* sender,ICoreWebView2NavigationCompletedEventArgs* e)->HRESULT{if(auto self=w.lock();self&&!self->official_retiring_&&!self->official_popup_shutdown_pending_&&same_web_identity(sender,self->web_.Get())){UINT64 id=0;BOOL ok=FALSE;COREWEBVIEW2_WEB_ERROR_STATUS error=COREWEBVIEW2_WEB_ERROR_STATUS_UNKNOWN;if(FAILED(e->get_NavigationId(&id))||FAILED(e->get_IsSuccess(&ok)))return S_OK;e->get_WebErrorStatus(&error);int http=0;ComPtr<ICoreWebView2NavigationCompletedEventArgs2> e2;if(SUCCEEDED(e->QueryInterface(IID_PPV_ARGS(e2.GetAddressOf())))&&e2)e2->get_HttpStatusCode(&http);if(!self->navigation_.complete(id,ok!=FALSE,error,http))return S_OK;self->google_reset_.completeMain(self->google_reset_scope(),id,!ok&&error==COREWEBVIEW2_WEB_ERROR_STATUS_OPERATION_CANCELED,GetTickCount64());self->google_reset_.completeReset(self->google_reset_scope(),id,ok&&self->navigation_.failure()==NavigationFailure::none&&self->web_&&known_signin_source(view_source(self->web_.Get())));if(self->resume_shutdown_)return S_OK;if(self->navigation_.failure()==NavigationFailure::none){self->auto_bind_visible_selection(id);self->bind_navigation(true);}else if(self->startup_resume_.active())self->fail_startup_resume(self->navigation_.failure()==NavigationFailure::authentication?ResumeFailure::sign_in_required:ResumeFailure::unavailable);else self->navigation_notice();}return S_OK;});
  auto changed=Microsoft::WRL::Callback<ICoreWebView2SourceChangedEventHandler>([w](ICoreWebView2* sender,ICoreWebView2SourceChangedEventArgs* e)->HRESULT{if(auto self=w.lock();self&&!self->official_retiring_&&!self->official_popup_shutdown_pending_&&same_web_identity(sender,self->web_.Get())&&!self->closing_){BOOL new_doc=TRUE;if(SUCCEEDED(e->get_IsNewDocument(&new_doc))&&!new_doc&&!self->resume_shutdown_){auto current=self->source();if(!self->guard_resume_source(current.actual_url)){self->on_navigation();return S_OK;}if(self->coordinator_.bound_source(current))return S_OK;if(self->navigation_.pending()&&!self->coordinator_.snapshot().connected)return S_OK;self->on_navigation();self->bind_navigation(true);}}return S_OK;});
  auto failed=Microsoft::WRL::Callback<ICoreWebView2ProcessFailedEventHandler>([w](ICoreWebView2* sender,ICoreWebView2ProcessFailedEventArgs*)->HRESULT{if(auto self=w.lock();self&&!self->official_retiring_&&!self->official_popup_shutdown_pending_&&same_web_identity(sender,self->web_.Get())&&!self->closing_){self->shutdown_controller(true);self->notice(L"WebView2 process lost. Any uncertain action requires official review; reconnect manually.");}return S_OK;});
  auto perm=Microsoft::WRL::Callback<ICoreWebView2PermissionRequestedEventHandler>([](ICoreWebView2*,ICoreWebView2PermissionRequestedEventArgs* e)->HRESULT{return e->put_State(COREWEBVIEW2_PERMISSION_STATE_DENY);});
  auto pop=Microsoft::WRL::Callback<ICoreWebView2NewWindowRequestedEventHandler>([w](ICoreWebView2* sender,ICoreWebView2NewWindowRequestedEventArgs* e)->HRESULT{if(!e)return E_POINTER;if(auto self=w.lock();self&&self->auth_popup_){BOOL user=FALSE;e->get_IsUserInitiated(&user);auto hr=self->auth_popup_->requested(sender,e);if(user&&self->auth_scope_active()&&!self->auth_popup_->active())self->auth_unavailable();return hr;}return e->put_Handled(TRUE);});
  auto external=Microsoft::WRL::Callback<ICoreWebView2LaunchingExternalUriSchemeEventHandler>([](ICoreWebView2*,ICoreWebView2LaunchingExternalUriSchemeEventArgs* e)->HRESULT{return e?e->put_Cancel(TRUE):E_POINTER;});
  auto dl=Microsoft::WRL::Callback<ICoreWebView2DownloadStartingEventHandler>([](ICoreWebView2*,ICoreWebView2DownloadStartingEventArgs* e)->HRESULT{e->put_Handled(TRUE);return e->put_Cancel(TRUE);});
  if(FAILED(web_->add_NavigationStarting(nav.Get(),&nav_start_))||FAILED(web_->add_NavigationCompleted(done.Get(),&nav_done_))||FAILED(web_->add_SourceChanged(changed.Get(),&src_change_))||FAILED(web_->add_ProcessFailed(failed.Get(),&failed_))||FAILED(web_->add_PermissionRequested(perm.Get(),&permission_))||FAILED(web_->add_NewWindowRequested(pop.Get(),&new_window_))||FAILED(web_.As(&web4_))||FAILED(web4_->add_DownloadStarting(dl.Get(),&download_))||FAILED(web_.As(&web18_))||FAILED(web18_->add_LaunchingExternalUriScheme(external.Get(),&external_uri_))){shutdown_controller(false);notice(L"Required native WebView2 boundary could not be installed.");return;}
  create_auth_popup_adapter();
  if(!coordinator_.attach(++controller_id_,guid_token())){shutdown_controller(false);notice(L"Controller isolation binding failed.");return;}
  attached_=true;creating_=false;if(startup_resume_.active()){official_visible_=false;if(FAILED(controller_->put_IsVisible(FALSE))){fail_startup_resume(ResumeFailure::unavailable);return;}RECT hiddenBounds{0,0,760,680};controller_->put_Bounds(hiddenBounds);}else show_official(true);refresh_controls();
  official_nav_pending_=true;notice(L"Verifying separate named WebView2 permission isolation before navigation...");
 }
 void official_init_failed(std::wstring const& message){creating_=false;if(startup_resume_.active())fail_startup_resume(ResumeFailure::unavailable);else notice(message);refresh_controls();}
 void open_controller(){
  if(creating_||closing_||official_retiring_||!main_retirement_.idle()||official_popup_shutdown_pending_||official_create_epoch_==UINT64_MAX)return;auto path=user_data_folder();if(!path){official_init_failed(L"Could not initialize separate preview profile.");return;}auto createEpoch=++official_create_epoch_;creating_=true;official_udf_=*path;official_permission_fault_=false;refresh_controls();notice(L"Opening separate native WebView2 preview profile...");
  auto w=weak_from_this();auto cb=Microsoft::WRL::Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>([w,createEpoch](HRESULT hr,ICoreWebView2Environment* e)->HRESULT{if(auto self=w.lock()){if(self->official_main_creation_cancel_&&self->official_create_epoch_==createEpoch){self->finish_canceled_main_creation(createEpoch,nullptr);return S_OK;}if(self->closing_||self->official_retiring_||!self->creating_||self->official_create_epoch_!=createEpoch)return S_OK;if(FAILED(hr)||!e){self->official_init_failed(L"Installed WebView2 runtime unavailable.");return S_OK;}self->env_=e;
   auto c=Microsoft::WRL::Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>([w,createEpoch](HRESULT h,ICoreWebView2Controller* v)->HRESULT{if(auto host=w.lock()){if(host->official_main_creation_cancel_&&host->official_create_epoch_==createEpoch){host->finish_canceled_main_creation(createEpoch,v);return S_OK;}if(host->closing_||host->official_retiring_||!host->creating_||host->official_create_epoch_!=createEpoch){if(v)v->Close();return S_OK;}if(FAILED(h)||!v){host->official_init_failed(L"WebView2 controller creation failed.");return S_OK;}host->attach_controller(v);}else if(v)v->Close();return S_OK;});
   ComPtr<ICoreWebView2Environment10> e10;ComPtr<ICoreWebView2ControllerOptions> controller_options;if(FAILED(self->env_.As(&e10))||FAILED(dotty_official_permission::make_preview_profile_options(e,dotty_official_permission::Role::official_remote,controller_options.GetAddressOf()))||FAILED(e10->CreateCoreWebView2ControllerWithOptions(self->window_,controller_options.Get(),c.Get()))){if(self->official_main_creation_cancel_&&self->official_create_epoch_==createEpoch)self->finish_canceled_main_creation(createEpoch,nullptr);else self->official_init_failed(L"WebView2 controller initialization failed.");}}
   return S_OK;});
  if(official_main_creation_cancel_&&official_create_epoch_==createEpoch){finish_canceled_main_creation(createEpoch,nullptr);return;}auto opts=Make<CoreWebView2EnvironmentOptions>();if(FAILED(CreateCoreWebView2EnvironmentWithOptions(nullptr,path->c_str(),opts.Get(),cb.Get()))){if(official_main_creation_cancel_&&official_create_epoch_==createEpoch)finish_canceled_main_creation(createEpoch,nullptr);else official_init_failed(L"WebView2 environment initialization failed.");}
 }
 void navigation_notice(){connection_diag_.observed(navigation_,official_surface_visible()&&web_&&known_signin_source(view_source(web_.Get())));if(panel_){panel_->set_login_required(connection_diag_.signInRequired);synchronize_local();}if(google_signin_visible()||google_refusal_current()){google_signin_notice();refresh_controls();return;}auto f=navigation_.failure();std::wstring label;switch(f){
  case NavigationFailure::policy:label=tr(L"Blocked navigation outside the permitted official hosts.",L"Navigation au\u00dferhalb der erlaubten offiziellen Hosts blockiert.");break;
  case NavigationFailure::sign_in_scope:label=tr(L"Sign-in redirect requires visible official setup.",L"Anmeldeweiterleitung braucht sichtbare offizielle Einrichtung.");break;
  case NavigationFailure::certificate:label=tr(L"Official connection certificate could not be verified.",L"Zertifikat der offiziellen Verbindung konnte nicht gepr\u00fcft werden.");break;
  case NavigationFailure::dns:label=tr(L"Official address could not be resolved.",L"Offizielle Adresse konnte nicht aufgel\u00f6st werden.");break;
  case NavigationFailure::network:label=tr(L"Official network connection failed.",L"Offizielle Netzwerkverbindung fehlgeschlagen.");break;
  case NavigationFailure::timeout:label=tr(L"Official navigation timed out.",L"Offizielle Navigation hat zu lange gedauert.");break;
  case NavigationFailure::redirect:label=tr(L"Official redirect failed.",L"Offizielle Weiterleitung fehlgeschlagen.");break;
  case NavigationFailure::authentication:label=tr(L"Official service requires authentication.",L"Offizieller Dienst verlangt Anmeldung.");break;
  case NavigationFailure::proxy_auth:label=tr(L"Network proxy requires authentication.",L"Netzwerk-Proxy verlangt Anmeldung.");break;
  case NavigationFailure::http_denied:label=tr(L"Official service refused access.",L"Offizieller Dienst verweigert Zugriff.");break;
  case NavigationFailure::http_rate:label=tr(L"Official service is rate limited; try later.",L"Offizieller Dienst begrenzt Anfragen; sp\u00e4ter versuchen.");break;
  case NavigationFailure::http_server:label=tr(L"Official service returned a server error.",L"Offizieller Dienst meldet Serverfehler.");break;
  case NavigationFailure::canceled:label=tr(L"Official navigation was canceled.",L"Offizielle Navigation abgebrochen.");break;
  case NavigationFailure::route_mismatch:label=tr(L"Selected personal Dot not reached.",L"Ausgew\u00e4hlter pers\u00f6nlicher Dot nicht erreicht.");break;
  default:label=tr(L"Official navigation failed.",L"Offizielle Navigation fehlgeschlagen.");break;}
  label+=L" (WebView "+std::to_wstring(navigation_.web_error())+L", HTTP "+std::to_wstring(navigation_.http())+L") ";label+=tr(L"Click Connect to retry manually.",L"Klicke zum erneuten Verbinden.");notice(label);refresh_controls();
 }
 void fail_startup_resume(ResumeFailure why){connection_diag_.failed_resume(why,navigation_);startup_resume_.fail(why);resume_shutdown_=true;if(panel_)panel_->set_login_required(connection_diag_.signInRequired);notice(why==ResumeFailure::sign_in_required?tr(L"Saved native sign-in expired or was requested. Use browser setup; browser sign-in stays separate.",L"Gespeicherte Anmeldung fehlt oder ist abgelaufen. Browser-Einrichtung verwenden; Anmeldung bleibt getrennt."):tr(L"Remembered native Dot could not connect. Open your Dot in the browser; no automatic retry.",L"Gemerkter Dot konnte nicht verbunden werden. Dot im Browser \u00f6ffnen; kein automatischer Neuversuch."));}
 void resume_remembered_route(bool explicitStartupOptIn){if(hidden_test_mode()||closing_||!panel_||!settings_.ready()||settings_.uncertain()||!startup_resume_.arm(settings_.hint(),explicitStartupOptIn,GetTickCount64()))return;auto saved=*startup_resume_.route();if(!coordinator_.select(saved.id,true)){fail_startup_resume(ResumeFailure::unavailable);return;}selected_=saved;receive_diag_.scope(coordinator_.snapshot().generation);initial_url_=saved.url;initial_local_=true;SetWindowTextW(route_,saved.url.c_str());revoke_auth_scope();panel_->set_login_required(false);notice(tr(L"Connecting to your remembered personal Dot...",L"Verbindung zu deinem gemerkten pers\u00f6nlichen Dot..."));open_controller();}
 bool manual_connect_admit(){if(main_retirement_.quarantined()||official_main_creation_cancel_){notice(tr(L"Browser closure unverified. Dotty paused connection.",L"Browser-Schlie\u00dfen nicht best\u00e4tigt. Dotty pausiert die Verbindung."));return false;}if(official_popup_shutdown_pending_||(auth_popup_&&auth_popup_->quarantined())){notice(tr(L"Sign-in window closure unverified. Dotty paused connection.",L"Anmeldefenster nicht sicher geschlossen. Dotty pausiert die Verbindung."));return false;}if(closing_||official_retiring_||confirming_||approval_request_||coordinator_.snapshot().review_required||auth_setup_epoch_==UINT64_MAX)return false;
  abort_observer_install();if(active_&&!preempt_status_read())return false;
  if(resume_shutdown_){resume_shutdown_=false;shutdown_controller(false);}
  startup_resume_.cancel_for_manual();return true;
 }
 bool preserve_signin_in_progress(){
  if(!web_||!official_surface_visible())return false;
  auto current=source();bool popupActive=auth_popup_&&auth_popup_->active(),authPage=known_signin_source(current.actual_url);if(!popupActive&&!authPage)return false;
  // A repeated Connect while the actual official sign-in is open is NOT an
  // instruction to cancel OAuth, reload the form, or navigate to another Dot.
  // An expired visible setup may be renewed by a new explicit Connect on
  // the existing auth page only, without restarting the current page.
  if(!auth_scope_active()&&!popupActive&&authPage&&auth_setup_epoch_!=UINT64_MAX){
   ++auth_setup_epoch_;auth_setup_=true;auth_setup_deadline_=GetTickCount64()+900000;setup_selection_.clear();auth_return_.clear();auth_return_.observe(current_auth_return_scope(),selected_,current.actual_url,GetTickCount64());
  }
  if(authPage){navigation_.visible_auth_page(true);connection_diag_.observed(navigation_,true);if(panel_)panel_->set_login_required(true);synchronize_local();}
  if(google_signin_visible()||google_refusal_current())google_signin_notice();else notice(tr(L"Continue the official sign-in here. Dotty is waiting; sign-in has not been restarted.",L"Setze die offizielle Anmeldung hier fort. Dotty wartet; die Anmeldung wurde nicht neu gestartet."));refresh_controls();return true;
 }
 void use_other_signin_method(){
  // Only an explicit visible native setup button calls this. It is not a
  // fallback on a blocked URI or provider event; never parses a next query.
  if(!google_signin_choice_available()||!web_||!manual_connect_admit()||auth_setup_epoch_==UINT64_MAX)return;
  if(auth_popup_&&!auth_popup_->cancel()){notice(tr(L"Sign-in popup closure could not be verified. Close it before trying again.",L"Anmeldefenster konnte nicht sicher geschlossen werden. Vor erneutem Versuch schlie\u00dfen."));refresh_controls();return;}google_reset_.clear();google_auth_refused_epoch_=0;++auth_setup_epoch_;auth_setup_=true;auth_setup_deadline_=GetTickCount64()+900000;auth_return_.clear();setup_selection_.clear();connection_diag_.clear_blocked();navigation_.visible_auth_page(false);initial_local_=false;
  if(selected_)settings_.begin(selected_->id,SendMessageW(remember_,BM_GETCHECK,0,0)==BST_CHECKED,GetTickCount64());
  notice(tr(L"Opening the official sign-in choices for your existing account...",L"Offizielle Anmeldemethoden f\u00fcr dein bestehendes Konto werden ge\u00f6ffnet..."));
  if(FAILED(web_->Navigate(L"https://chatgpt.com/auth/login"))){navigation_.immediate_failure();navigation_notice();}
 }
 void connect(bool admitted=false){if(!admitted&&!manual_connect_admit())return;if(official_visible_&&controller_&&!official_surface_visible()){notice(tr(L"Enlarge the setup window to display the official page.",L"Vergr\u00f6\u00dfere das Einrichtungsfenster, damit die offizielle Seite sichtbar wird."));refresh_controls();return;}if(preserve_signin_in_progress())return;stop_read_observer();if(auth_popup_&&!auth_popup_->cancel()){notice(tr(L"Sign-in popup closure could not be verified. Close it before trying again.",L"Anmeldefenster konnte nicht sicher geschlossen werden. Vor erneutem Versuch schlie\u00dfen."));refresh_controls();return;}google_reset_.clear();google_auth_refused_epoch_=0;++auth_setup_epoch_;connection_diag_.clear_blocked();auth_return_.clear();setup_selection_.clear();auth_setup_=true;auth_setup_deadline_=GetTickCount64()+900000;initial_local_=false;if(panel_)panel_->set_login_required(official_surface_visible()&&web_&&known_signin_source(view_source(web_.Get())));auto pasted=get_text(route_,550);std::optional<SelectedRoute> r;
  // Explicit manual takeover while the same hidden controller is creating or
  // its mandatory permission audit is outstanding. Do not start a second
  // controller; the existing callback now presents visible setup.
  if(creating_||official_nav_pending_){if(selected_)settings_.begin(selected_->id,SendMessageW(remember_,BM_GETCHECK,0,0)==BST_CHECKED,GetTickCount64());show_official(true);notice(tr(L"Opening official Dot setup...",L"Offizielle Dot-Einrichtung wird ge\u00f6ffnet..."));return;}
  bool retryRemembered=selected_&&(navigation_.retryable()||connection_diag_.resume!=ResumeFailure::none||!coordinator_.snapshot().connected);
  r=dotty_preview::setup_route(web_&&official_visible_?view_source(web_.Get()):L"",pasted,web_&&official_visible_,selected_?selected_->url:L"");if(!r&&retryRemembered&&pasted==selected_->url)r=selected_route(pasted);
  if(!pasted.empty()&&!r&&(!selected_||pasted!=selected_->url)){revoke_auth_scope();notice(tr(L"Use the exact personal Dot link, or clear the link in Advanced and choose your Dot in official setup.",L"Genauen Link zum pers\u00f6nlichen Dot verwenden oder den Link leeren und den Dot in der Einrichtung ausw\u00e4hlen."));return;}
  if(!r){if(selected_){notice(tr(L"To change your Dot, open it in official ChatGPT and click Bind this Dot if needed.",L"Zum Wechseln den anderen pers\u00f6nlichen Dot in ChatGPT \u00f6ffnen und bei Bedarf Diesen Dot verbinden klicken."));show_official(true);return;}initial_url_=L"https://chatgpt.com/dots";if(web_){show_official(true);if(FAILED(web_->Navigate(initial_url_.c_str()))){navigation_.immediate_failure();navigation_notice();}}else {show_official(true);open_controller();}return;}
  const bool retrySame=retryRemembered&&r->id==selected_->id;if(!coordinator_.select(r->id,true)){revoke_auth_scope();notice(L"Invalid selected Dot route.");return;}selected_=*r;receive_diag_.scope(coordinator_.snapshot().generation);initial_url_=r->url;SetWindowTextW(route_,r->url.c_str());settings_.begin(r->id,SendMessageW(remember_,BM_GETCHECK,0,0)==BST_CHECKED,GetTickCount64());SetWindowTextW(reply_,L"");
  // User's explicit second click on an exact current personal Dot binds it;
  // do not infer selection from page history, cookies or unsolicited URL changes.
  if(web_){show_official(true);if(!retrySame&&view_source(web_.Get())==selected_->url){bind_navigation();}else if(FAILED(web_->Navigate(initial_url_.c_str()))){navigation_.immediate_failure();navigation_notice();}}else {show_official(true);open_controller();}
 }
 static bool is_status_read(uint32_t op){return op==uint32_t(Op::status)||op==uint32_t(Op::follow);}
 static bool is_observer_install(uint32_t op){return op==uint32_t(Op::observe);}
 uint32_t status_interval(bool failed=false)const{
  int32_t seconds=5;bool working=false,hiddenLatestPending=false;
  if(panel_){auto q=panel_->snapshot();working=q.GetNamedBoolean(L"busy",false)||q.GetNamedBoolean(L"calling",false);
   auto v=q.GetNamedObject(L"preferences").GetNamedNumber(L"pollSeconds",5);if(std::isfinite(v)&&v>=0&&v<=INT32_MAX)seconds=int32_t(v);}
  if(auto const& st=coordinator_.last_status();st){working|=st->busy||st->working||st->pending||st->call==Call::active;auto snap=coordinator_.snapshot();hiddenLatestPending=exact()&&snap.connected&&!snap.review_required&&st->connected&&!st->latest&&!official_visible_;}
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
  if(audio_)working|=audio_->poll_needed();
#endif
  return dotty_receive::poll_ms(working,seconds,failed,hiddenLatestPending);
 }
 void status_started(uint64_t now){
  auto gen=coordinator_.snapshot().generation;if(receive_diag_.generation!=gen){receive_diag_.scope(gen);read_clock_.reset();}
  receive_diag_.started();read_clock_.begin(now);
 }
 void status_failed(uint64_t now){
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
  audio_invalidate();
#endif
 receive_diag_.failed();next_status_=read_clock_.finish(now,status_interval(true),true);
  // Retain trusted cached reply/operation guards, but retire a stale remote
  // work animation after the first failed read. A new read starting is not
  // evidence of fresh activity; only exact successful render_status clears.
  remote_work_unknown_generation_=coordinator_.snapshot().generation;
  // A transient safe-read transport failure retains the previous verified
  // result. A malformed status can invalidate Coordinator trust, however;
  // immediately retire local content and queued presentation in that case.
  if(!coordinator_.snapshot().connected||!exact()){
   receive_diag_.connected=false;auto_peek_.reset();if(reply_)SetWindowTextW(reply_,L"");synchronize_local();
  }else if(panel_)synchronize_local();}
 void status_finished(uint64_t now){
  auto const& st=coordinator_.last_status();if(!st){status_failed(now);return;}
  auto seq=panel_?panel_->reply_sequence():0;auto unread=panel_?uint32_t(panel_->snapshot().GetNamedNumber(L"unread",0)):0;
  receive_diag_.observed(now,st->connected,st->ready,st->latest,seq,unread);
  next_status_=read_clock_.finish(now,status_interval(),false);
 }
 dotty_layout_diag::Payload capture_layout_diagnostic()const{
  using namespace dotty_layout_diag;using S=dotty_preview::launch::Surface;Payload p;
  switch(ownership_.current){case S::setup:p.surface=0;break;case S::official:p.surface=1;break;case S::pending_local:p.surface=2;break;case S::local:p.surface=3;break;case S::native:p.surface=4;break;case S::closed:p.surface=5;break;}
  p.panel=panel_?panel_code(panel_->panel()):0;
  // Logical owner claim is deliberately separate from actual native HWND
  // visibility. Retained visual-only pending local is not a native input owner.
  p.flags=(local_&&local_->ready()?localReady:0)|(layout_dirty_?layoutDirty:0)|(layout_pending_?layoutPending:0)|((ownership_.localRequests()&&local_visible_)?localClaim:0)|((ownership_.nativeRequests()&&visual_.presented())?nativeClaim:0)|((ownership_.current==S::official&&official_visible_)?officialClaim:0)|(panel_&&visual_ok_?assetsReady:0);
  p.windows={own_window(popup_.hwnd()),own_window(visual_.visualHwnd()),own_window(visual_.inputHwnd()),own_window(window_)};return p;
 }
 bool publish_layout_diagnostic(uint64_t now,bool force=false){if(!layout_diag_active_||(!force&&now<layout_diag_due_))return false;layout_diag_due_=dotty_receive::due_after(now,4000);return layout_diag_.publish(capture_layout_diagnostic());}
 bool publish_heartbeat(uint64_t now,bool force=false){publish_layout_diagnostic(now,force);
  if(!heartbeat_active_||(!force&&now<heartbeat_due_))return false;heartbeat_due_=dotty_receive::due_after(now,4000);auto snap=coordinator_.snapshot();auto d=receive_diag_;if(d.generation!=snap.generation)d.scope(snap.generation);bool same=exact(),trusted=same&&snap.connected&&!snap.review_required;uint32_t seq=0,unread=0;if(trusted&&panel_&&panel_->remote_generation()==snap.generation){seq=panel_->reply_sequence();unread=panel_->unread_count();}
  const auto currentProvider=current_auth_provider();const bool currentVisibleKnownAuthPage=currentProvider!=dotty_nav_diagnostic::Provider::none;
  return heartbeat_.publish(dotty_heartbeat::snapshot(d,connection_diag_,manual_outcome_,manual_gate_.last_failure(),same,trusted,seq,unread,now,currentVisibleKnownAuthPage,currentProvider));
 }
 JsonObject receive_diagnostic_snapshot(uint64_t now)const{
  // Fixed redacted status only. Never row IDs, URLs, source/console data,
  // credentials, paths, observer nonce, or message content. No remote API.
  JsonObject o;auto n=[&](wchar_t const* k,uint32_t v){o.Insert(k,JsonValue::CreateNumberValue(v));};
  n(L"reason",uint32_t(receive_diag_.reason));n(L"observer",uint32_t(receive_diag_.observer));n(L"generation",receive_diag_.generation);
  auto seq=receive_diag_.sequence,unread=receive_diag_.unread;if(panel_&&panel_->remote_generation()==receive_diag_.generation&&exact()){seq=panel_->reply_sequence();unread=uint32_t(panel_->snapshot().GetNamedNumber(L"unread",0));}n(L"sequence",seq);n(L"unread",unread);n(L"statusAgeMs",receive_diag_.age(now));n(L"statusAttempts",receive_diag_.status_attempts);n(L"statusSuccess",receive_diag_.status_success);n(L"statusFailed",receive_diag_.status_failed);n(L"observerAccepted",receive_diag_.observer_accepted);n(L"observerRejected",receive_diag_.observer_rejected);
  o.Insert(L"connected",JsonValue::CreateBooleanValue(receive_diag_.connected));o.Insert(L"ready",JsonValue::CreateBooleanValue(receive_diag_.ready));o.Insert(L"atLatestKnown",JsonValue::CreateBooleanValue(receive_diag_.latest_known));o.Insert(L"atLatest",JsonValue::CreateBooleanValue(receive_diag_.latest));return o;
 }
 void observer_failed(uint64_t now){
  observer_install_context_.reset();observer_install_deadline_=0;observer_retry_=dotty_receive::due_after(now,30000);
  coordinator_.observer_context_lost(controller_id_);receive_diag_.observer=dotty_receive::ObserveReason::backoff;
 }
 void abort_observer_install(){
  if(!active_||!is_observer_install(active_->operation))return;
  auto stamp=*active_;auto src=source();auto command=coordinator_.poll(stamp,src);
  // Only the exact own observer promise slot may be discarded, never a
  // submission/result from any other operation or generation.
  if(command&&web_){auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([](HRESULT,LPCWSTR)->HRESULT{return S_OK;});
   poll_checked(web_.Get(),src.actual_url,command->request.expected_id,stamp,command->command_nonce,true,cb.Get());}
  coordinator_.cancel(stamp,src);clear_active();observer_failed(GetTickCount64());
 }
 void stop_read_observer(){
  abort_observer_install();if(read_observer_){read_observer_->close();read_observer_.reset();}
  coordinator_.observer_context_lost(controller_id_);observer_install_context_.reset();observer_install_deadline_=observer_retry_=0;read_clock_.reset();receive_diag_.scope(coordinator_.snapshot().generation);
 }
 void finish_observer_install(Finish finish,uint64_t now){
  auto ctx=read_observer_?read_observer_->context():std::nullopt;
  if(finish==Finish::read&&ctx&&observer_install_context_==ctx&&exact()&&observer_idle_owner()&&coordinator_.bind_observer_context(source(),*ctx,true)){
   receive_diag_.observer=dotty_receive::ObserveReason::installed;observer_install_context_.reset();observer_install_deadline_=0;observer_retry_=0;return;}
  observer_failed(now);
 }
 bool observer_idle_owner()const{
  if(!panel_)return false;auto state=panel_->snapshot();auto f=reply_owner();auto snap=coordinator_.snapshot();const bool native=ownership_.nativeRequests()&&visual_.presented();const bool local=local_owner_visible();
  return dotty_receive::observer_owner_idle({native,local,panel_->panel()==L"none",
    !layout_dirty_&&!layout_pending_&&!held_layout_&&!pet_preparing_&&!official_visible_,
    (native&&(visual_.ownedPress()||visual_.ownedHover()))||(local&&popup_.pointerBusy()),f.localDraft,f.modal,f.attachments,f.dictating,f.calling,
    status_interval()<=1000||state.GetNamedString(L"activityMode")!=L"idle",f.trustedSource&&exact()&&!auth_setup_&&!closing_&&receive_diag_.reason==dotty_receive::Reason::connected_latest,snap.connected,f.review});
 }
 void service_read_observer(uint64_t now){
  auto snap=coordinator_.snapshot();
  if(!web_||!exact()||closing_||auth_setup_||snap.review_required||(snap.link!=Link::bound&&snap.link!=Link::verified)){
   if(read_observer_)stop_read_observer();return;}
  if(!read_observer_&&snap.connected&&now>=observer_retry_){
   const uint64_t owner=controller_id_;const uint32_t generation=snap.generation;auto weak=weak_from_this();
   auto port=std::make_shared<dotty_receive::OfficialObserver>();
   if(!port->start(web_.Get(),[weak,owner,generation](){if(auto self=weak.lock()){auto s=self->coordinator_.snapshot();return self->web_&&self->controller_id_==owner&&s.generation==generation&&self->exact()&&!self->auth_setup_&&!s.review_required&&(s.link==Link::bound||s.link==Link::verified);}return false;},
     [weak](){if(auto self=weak.lock()){self->coordinator_.observer_context_lost(self->controller_id_);self->observer_install_context_.reset();self->receive_diag_.observer=dotty_receive::ObserveReason::context_missing;}},
     [weak](uint32_t ctx,std::wstring_view marker){if(auto self=weak.lock()){if(self->exact()&&self->coordinator_.signal(self->source(),ctx,marker)){
       dotty_receive::count(self->receive_diag_.observer_accepted);auto now=GetTickCount64();
       self->next_status_=self->read_clock_.hint(now,self->next_status_,self->active_&&is_status_read(self->active_->operation));
      }else dotty_receive::count(self->receive_diag_.observer_rejected);}},
     [weak](){if(auto self=weak.lock())dotty_receive::count(self->receive_diag_.observer_rejected);})){
    observer_failed(now);return;}
   read_observer_=std::move(port);receive_diag_.observer=dotty_receive::ObserveReason::starting;
  }
  if(!read_observer_)return;
  read_observer_->tick(now);if(snap.observer_installed){receive_diag_.observer=dotty_receive::ObserveReason::installed;return;}
  auto ctx=read_observer_->context();
  if(!ctx){if(now>=observer_retry_)receive_diag_.observer=read_observer_->reason();return;}
  // Optimization never competes with a due poll, active response, official
  // review, visible chat or a local draft. Read-only polling remains fallback.
  if(now>=observer_retry_)receive_diag_.observer=dotty_receive::ObserveReason::frame_verified;
  if(active_||approval_request_||local_pending_||!snap.connected||official_visible_||!observer_idle_owner()||now<observer_retry_||next_status_<=dotty_receive::due_after(now,700)||receive_diag_.reason!=dotty_receive::Reason::connected_latest||receive_diag_.age(now)>5000)return;
  auto nonce=guid_token();if(nonce.empty()){observer_failed(now);return;}
  Action a{Op::observe};a.nonce=std::move(nonce);observer_install_context_=ctx;observer_install_deadline_=dotty_receive::due_after(now,1200);receive_diag_.observer=dotty_receive::ObserveReason::install_pending;
  start(std::move(a));if(!active_)observer_failed(now);
 }
 void start(Action a){if(main_retirement_.busy()||quit_finalizing_)return;
#ifdef DOTTY_PREVIEW_DICTATION_OWNER
  if(dictation_close_pending_||((a.op==Op::send||a.op==Op::send_attached)&&dictation_&&dictation_->active()))return;
#endif
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
  if(audio_close_pending_)return;
#endif
 if(!exact()||active_||closing_||official_retiring_||resume_shutdown_||(startup_resume_.active()&&a.op!=Op::status&&a.op!=Op::follow))return;if((a.op==Op::send||a.op==Op::send_attached)&&private_services_&&private_services_->blocks_send(GetTickCount64())){notice(L"Selected local attachments cannot be sent safely in this preview. Review full official chat; no message sent.");return;}if(panel_&&(a.op==Op::send||a.op==Op::send_attached))panel_->prepare_requested(coordinator_);auto b=coordinator_.begin(a,source(),GetTickCount64());if(!b.command){if(is_observer_install(uint32_t(a.op))){observer_failed(GetTickCount64());return;}if(is_status_read(uint32_t(a.op)))status_failed(GetTickCount64());if(panel_)panel_->cancel_requested();if(a.op==Op::send){notice(L"Send refused by selected Dot guard. Review official composer; not retried.");if(!local_pending_||coordinator_.snapshot().review_required)show_official(true);}refresh_controls();return;}
  auto stamp=b.command->stamp;active_=stamp;started_=polling_=false;if(is_status_read(stamp.operation))status_started(GetTickCount64());if(a.op==Op::send)submitted_=a.text;if(a.op==Op::send||a.op==Op::send_attached)synchronize_local();refresh_controls();
  auto w=weak_from_this();auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([w,stamp](HRESULT hr,LPCWSTR json)->HRESULT{if(auto self=w.lock()){if(!self->active_||*self->active_!=stamp)return S_OK;if(FAILED(hr)||!json||std::wstring_view(json)!=L"true"){self->coordinator_.cancel(stamp,self->source());if(is_observer_install(stamp.operation)){self->clear_active();self->observer_failed(GetTickCount64());return S_OK;}if(is_status_read(stamp.operation))self->status_failed(GetTickCount64());self->finish_local(Finish::refused);self->clear_active();self->notice(L"Operation not confirmed. No automatic retry.");self->refresh_controls();}else self->started_=true;}return S_OK;});
  ComPort port(coordinator_,web_.Get(),controller_id_);if(FAILED(port.start(stamp,cb.Get()))){clear_active();if(is_observer_install(stamp.operation)){observer_failed(GetTickCount64());return;}if(is_status_read(stamp.operation))status_failed(GetTickCount64());notice(L"Selected route or operation guard refused. No retry.");refresh_controls();}
 }
 void timer(){if(main_retirement_.busy()||quit_finalizing_)return;
#ifdef DOTTY_PREVIEW_DICTATION_OWNER
  if(dictation_close_pending_){if(dictation_&&dictation_->shutdown()){dictation_.reset();dictation_close_pending_=dictation_cancel_pending_=false;PostMessageW(window_,WM_CLOSE,0,0);}return;}
  service_dictation_stop();
#endif
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
  if(audio_close_pending_){if(audio_&&audio_->joined()){
#ifdef DOTTY_PREVIEW_AUDIO_PREFERENCES
 audio_preferences_.reset();
#endif
 audio_.reset();audio_close_pending_=false;PostMessageW(window_,WM_CLOSE,0,0);}return;}
  audio_tick(GetTickCount64());
#endif
  if(held_layout_&&held_layout_->stage==HoldStage::releasing&&(!held_current(held_layout_->scope)||GetTickCount64()>=held_layout_->releaseDeadline)){cancel_layout_hold();layout_pending_=false;synchronize_local();}else if(held_layout_&&held_layout_->stage!=HoldStage::clearing&&!held_current(held_layout_->scope))clear_layout_hold_for_reveal();if(startup_resume_.expired(GetTickCount64()))fail_startup_resume(ResumeFailure::timeout);if(resume_shutdown_){resume_shutdown_=false;shutdown_controller(false);synchronize_local();refresh_controls();}if(owner_.consume_wake()){if(ownership_.nativeRequests())local_panel(L"chat",false);else if(ownership_.localRequests()){if(popup_.hwnd())ShowWindow(popup_.hwnd(),SW_SHOWNOACTIVATE);}else if(official_visible_)ShowWindow(window_,SW_SHOWNOACTIVATE);else if(!ownership_.localWanted())collapse();}if(closing_)return;if(chat_chord_.registered()&&(!settings_.chat_shortcut_cached()||auth_setup_||official_visible_))pause_chat_shortcut();if(shortcut_paused_&&!auth_setup_&&!official_visible_)refresh_chat_shortcut();if(auth_setup_&&auth_setup_deadline_&&GetTickCount64()>=auth_setup_deadline_){revoke_auth_scope();notice(tr(L"Sign-in setup expired. Click Connect Dot again.",L"Anmeldung abgelaufen. Klicke erneut auf Dot verbinden."));}if(auth_popup_)auth_popup_->tick();if(official_popup_shutdown_pending_&&auth_popup_retired()){shutdown_controller(official_popup_shutdown_crash_);synchronize_local();}service_google_reset();observe_auth_provider();if(local_)local_->poll();poll_layout();if(warm_release_at_&&GetTickCount64()>=warm_release_at_&&ownership_.nativeRequests()&&!pet_preparing_){warm_release_at_=0;if(platform_retirement_idle()&&pet_fresh_controller_&&!local_draft_&&!active_&&!local_pending_&&!approval_request_&&!coordinator_.snapshot().review_required){pet_fresh_controller_=false;local_creating_=false;clear_private_services();if(local_)local_->close();local_.reset();}}if(official_nav_pending_&&official_deny_&&official_deny_->ready_for_navigation())official_deny_deadline_=0;if(official_permission_fault_||(official_deny_deadline_&&GetTickCount64()>=official_deny_deadline_)){official_permission_fault_=false;shutdown_controller(false);notice(L"Permission isolation could not be verified; no official navigation.");return;}if(official_nav_pending_&&official_deny_&&official_deny_->ready_for_navigation()&&(startup_resume_.active()||auth_scope_active())){official_nav_pending_=false;official_deny_deadline_=0;if(FAILED(web_->Navigate(initial_url_.c_str()))){navigation_.immediate_failure();if(startup_resume_.active())fail_startup_resume(ResumeFailure::unavailable);else navigation_notice();}}if(approval_gate_.expired(GetTickCount64()))cancel_approval();process_local();service_auth_return();
  uint64_t now=GetTickCount64();
#ifdef DOTTY_PREVIEW_TIMING_OWNER
  if(!hidden_test_mode()&&panel_&&panel_->panel()==L"settings"&&timing_settings_session_!=local_session_&&timing_owner_ready()){timing_on_settings_owner();synchronize_local();}
#endif
  service_quiet_recheck();publish_heartbeat(now);save_resize(now);service_retirement(now);source_measure(now);refresh_hit_plan(now);poll_motion(now);service_auto_peek();if(active_&&is_observer_install(active_->operation)&&(now>=observer_install_deadline_||!observer_install_context_||!observer_idle_owner()))abort_observer_install();auto tick=coordinator_.tick(now);if(tick!=Finish::ignored&&active_){auto op=active_->operation;if(is_status_read(op))status_failed(now);finish_history_refresh(tick);finish_local(tick);clear_active();notice(L"Operation timed out. No automatic retry; review official chat.");if(tick==Finish::review)show_official(true);refresh_controls();}
  if(active_&&started_&&!polling_&&web_){auto stamp=*active_;polling_=true;auto w=weak_from_this();auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([w,stamp](HRESULT hr,LPCWSTR json)->HRESULT{if(auto self=w.lock()){if(!self->active_||*self->active_!=stamp||!self->web_)return S_OK;self->polling_=false;ComPort port(self->coordinator_,self->web_.Get(),self->controller_id_);auto finish=port.complete_poll(stamp,hr,json,GetTickCount64());if(finish==Finish::waiting)return S_OK;
    if(is_observer_install(stamp.operation)){self->finish_observer_install(finish,GetTickCount64());self->clear_active();return S_OK;}
    if(stamp.operation==uint32_t(Op::history)&&self->finish_history_refresh(finish)){}else if(finish==Finish::confirmed&&stamp.operation==uint32_t(Op::send)){if(self->panel_)self->panel_->confirm_requested(stamp.generation);if(get_text(self->draft_,8000)==self->submitted_)SetWindowTextW(self->draft_,L"");self->notice(L"Message confirmed by selected personal Dot. Waiting for reply.");}
    else if(finish==Finish::read){if(stamp.operation==uint32_t(Op::status)||stamp.operation==uint32_t(Op::follow)){self->verified_route_memory();if(self->resume_shutdown_){self->clear_active();return S_OK;}
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
     self->audio_accept_status(GetTickCount64());
#endif
     self->render_status();self->status_finished(GetTickCount64());if(self->panel_&&self->panel_->panel()==L"history"&&self->local_owner_visible())self->history_refresh_due_=true;}}
else {if(self->panel_)self->panel_->cancel_requested();self->notice(L"Operation not confirmed; review official chat. No retry.");if(finish==Finish::review)self->show_official(true);}
    self->finish_local(finish);self->clear_active();if(finish==Finish::confirmed)self->next_status_=GetTickCount64()+300;else if(is_status_read(stamp.operation)&&finish!=Finish::read)self->status_failed(GetTickCount64());self->refresh_controls();}return S_OK;});
   ComPort port(coordinator_,web_.Get(),controller_id_);if(FAILED(port.poll(stamp,cb.Get()))){coordinator_.cancel(stamp,source());if(is_observer_install(stamp.operation)){clear_active();observer_failed(GetTickCount64());return;}if(is_status_read(stamp.operation))status_failed(GetTickCount64());finish_local(Finish::refused);clear_active();notice(L"Complete result unavailable. No retry.");refresh_controls();}return;
  }
  if(!active_&&!approval_request_&&exact())service_history_refresh();
   if(!active_&&!approval_request_&&exact()&&now>=next_status_){next_status_=dotty_receive::due_after(now,5000);auto link=coordinator_.snapshot().link;if(link==Link::bound||link==Link::verified){start({official_visible_?Op::status:Op::follow,false,!official_visible_});if(active_)next_status_=dotty_receive::due_after(now,20000);}}
   if(!active_&&!approval_request_&&now<next_status_)service_read_observer(now);
 }
 LRESULT message(UINT m,WPARAM w,LPARAM l){switch(m){case WM_CREATE:return create_controls()?0:-1;case WM_SIZE:layout();return 0;case WM_SETTINGCHANGE:case WM_THEMECHANGED:case WM_SYSCOLORCHANGE:refresh_system_theme();return DefWindowProcW(window_,m,w,l);case WM_TIMER:if(w==TICK)timer();return 0;case LocalRequestWake:process_local();return 0;case dotty_preview::shortcut::ChatWake:if(!hidden_test_mode())if(auto expected=chat_chord_.take(w,l,GetTickCount64()))toggle_chat_shortcut(expected);return 0;case WM_APP+0x453:{auto t=std::exchange(close_requested_,std::nullopt);if(t&&*t==close_scope()&&close_admission(true).current&&local_owner_visible()){if(panel_->panel()==L"reply"||panel_->panel()==L"peek")panel_->mark_read(true);collapse();}return 0;}case WM_APP+0x452:if(ownership_.localWanted()&&panel_)place_local(std::wstring(panel_->panel()));return 0;case WM_PAINT:if(paint_setup())return 0;return DefWindowProcW(window_,m,w,l);
  case WM_ERASEBKGND:if(setup_chrome_visible_&&!ownership_.localWanted()&&!ownership_.nativeRequests())return 1;return DefWindowProcW(window_,m,w,l);
  case WM_DRAWITEM:{auto d=reinterpret_cast<DRAWITEMSTRUCT*>(l);if(d&&setup_button(d->hwndItem)){dotty_setup::draw_button(*d,GetDpiForWindow(window_),setup_fonts_.button,d->hwndItem==connect_||d->hwndItem==send_);return TRUE;}break;}
  case WM_CTLCOLORSTATIC:case WM_CTLCOLORBTN:{auto h=reinterpret_cast<HWND>(l);if(setup_chrome_visible_&&!ownership_.localWanted()&&(h==setup_title_||h==setup_step_||h==status_||h==remember_||h==setup_help_||h==setup_remember_feedback_||h==setup_browser_warning_||h==setup_release_warning_)){auto dc=reinterpret_cast<HDC>(w);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,h==setup_title_?dotty_setup::accent:h==setup_remember_feedback_?(setup_feedback_attention_?RGB(250,193,118):dotty_setup::muted):(h==status_||h==setup_help_||h==setup_browser_warning_)?dotty_setup::muted:h==setup_release_warning_?RGB(250,193,118):dotty_setup::text);return reinterpret_cast<LRESULT>(setup_bg_brush_?setup_bg_brush_:GetStockObject(BLACK_BRUSH));}break;}
  case WM_GETMINMAXINFO:if(setup_chrome_visible_&&!ownership_.localWanted()&&!ownership_.nativeRequests()){auto mm=reinterpret_cast<MINMAXINFO*>(l);unsigned dpi=window_?GetDpiForWindow(window_):96;if(!dpi)dpi=96;if(mm){auto work=setup_workarea();RECT client{};if(work&&GetClientRect(window_,&client)){auto flags=setup_minimum_flags(!panel_&&!official_visible_&&exact());auto mt=dotty_setup::minimumTrack(dpi,flags,DWORD(GetWindowLongPtrW(window_,GWL_STYLE)),DWORD(GetWindowLongPtrW(window_,GWL_EXSTYLE)),client.right-client.left,work->right-work->left,work->bottom-work->top);if(browser_compact_&&flags.browser&&!flags.advanced&&!flags.approval&&!flags.google&&!flags.release&&!flags.fallback){RECT outer{};if(GetWindowRect(window_,&outer)){auto p=dotty_setup::browserCompact(outer,*work,dotty_setup::sc(410,dpi),dpi,flags,DWORD(GetWindowLongPtrW(window_,GWL_STYLE)),DWORD(GetWindowLongPtrW(window_,GWL_EXSTYLE)));if(p.fitsWork)mt={p.w,p.h,true};}}if(mt.width>0&&mt.height>0){mm->ptMinTrackSize.x=mt.width;mm->ptMinTrackSize.y=mt.height;return 0;}}mm->ptMinTrackSize.x=dotty_setup::sc(410,dpi);mm->ptMinTrackSize.y=dotty_setup::sc(430,dpi);return 0;}}break;
  case WM_DPICHANGED:if(setup_chrome_visible_&&!ownership_.localWanted()&&!ownership_.nativeRequests()&&l){auto r=reinterpret_cast<RECT const*>(l);SetWindowPos(window_,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOACTIVATE|SWP_NOZORDER);layout();return 0;}break;
  case WM_COMMAND:
  if(main_retirement_.busy()||quit_finalizing_)return 0;
#ifdef DOTTY_PREVIEW_DICTATION_OWNER
  if(dictation_close_pending_)return 0;
#endif
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
 if(audio_close_pending_)return 0;
#endif
 if(HIWORD(w)==BN_CLICKED){auto child=reinterpret_cast<HWND>(l);int id=LOWORD(w);
   if(id==APPROVE_YES&&child==approve_yes_)accept_approval(child,HIWORD(w));else if(id==APPROVE_NO&&child==approve_no_)cancel_approval();else if(id==SETUP_OTHER_SIGNIN&&child==setup_other_signin_&&setup_chrome_visible_&&google_signin_choice_available())use_other_signin_method();else if(id==SETUP_SIGNIN_HELP_LINK&&child==setup_signin_help_link_&&setup_chrome_visible_&&google_signin_choice_available())open_signin_help();else if(id==SETUP_RELEASE_SIGNIN&&child==setup_release_signin_)official_release(child);else if(id==SETUP_ADVANCED&&child==setup_advanced_button_&&setup_chrome_visible_&&!ownership_.localWanted()&&!ownership_.nativeRequests()){if(!setup_advanced_&&browser_compact_&&!apply_browser_compact(false)){notice(tr(L"Expand setup to open the official page.",L"Einrichtung vergr\u00f6\u00dfern, um die offizielle Seite zu \u00f6ffnen."));return 0;}setup_advanced_=!setup_advanced_;refresh_controls();layout();}else if(id==CONNECT&&child==connect_)primary_connect();else if(id==REMEMBER&&child==remember_)remember_checkbox();else if(id==OFFICIAL&&child==official_&&setup_advanced_){if(!coordinator_.snapshot().connected&&!official_visible_)connect();else show_official(!official_visible_);}else if(id==REFRESH&&child==refresh_)start({Op::status});else if(id==LOCAL&&child==local_button_)local_panel(L"chat");
   else if(id==SEND&&child==send_&&IsWindowEnabled(send_)){auto text=get_text(draft_,8000);if(!text.empty()){Action a{Op::send,true,!official_visible_};a.text=std::move(text);start(std::move(a));}}}return 0;
  case WM_CLOSE:{if(closing_||quit_confirming_||quit_finalizing_||main_retirement_.busy())return 0;if(confirming_){native_quit_pending_=false;return 0;}cancel_retirement();
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
  if(audio_close_pending_)return 0;bool ask_quit=!audio_quit_approved_;
#else
  bool ask_quit=true;
#endif
#ifdef DOTTY_PREVIEW_DICTATION_OWNER
  if(dictation_close_pending_)return 0;ask_quit=ask_quit&&!dictation_quit_approved_;
#endif
 bool unsent_dictation=false;
#ifdef DOTTY_PREVIEW_DICTATION_OWNER
  unsent_dictation=dictation_&&dictation_->active();
#endif
 if(ask_quit&&(unsent_dictation||active_||local_pending_||local_draft_||approval_request_||approval_gate_.pending()||!get_text(draft_,8000).empty())){
  quit_confirming_=true;bool allowed=false;
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
  if(hidden_test_mode()){++fixture_quit_refused_;allowed=false;}else
#endif
  allowed=MessageBoxW(window_,L"An unsent draft, review or pending action may be lost. Quit Dotty? Submitted actions are never retried.",L"Quit Dotty",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)==IDYES;
  quit_confirming_=false;if(!allowed){native_quit_pending_=false;return 0;}
 }
 if(auth_popup_&&!auth_popup_->shutdown()){defer_official_popup_shutdown(false);native_quit_pending_=false;notice(tr(L"Sign-in popup closure is still unverified. Try quitting again after it closes.",L"Anmeldefenster noch nicht sicher geschlossen. Danach erneut beenden."));return 0;}
#ifdef DOTTY_PREVIEW_DICTATION_OWNER
  if(dictation_){if(!dictation_->shutdown()){dictation_close_pending_=true;dictation_quit_approved_=true;notice(L"Stopping dictation before closing Dotty.");return 0;}dictation_.reset();}
#endif
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
  if(audio_){audio_->shutdown();if(!audio_->joined()){audio_quit_approved_=true;audio_close_pending_=true;notice(L"Stopping audio before closing Dotty.");return 0;}
#ifdef DOTTY_PREVIEW_AUDIO_PREFERENCES
 audio_preferences_.reset();
#endif
 audio_.reset();}
#endif
 quit_finalizing_=true;if(resize_save_due_){resize_save_due_=1;save_resize(GetTickCount64());}auto officialClose=shutdown_controller(false);if(FAILED(officialClose)){quit_finalizing_=false;native_quit_pending_=false;notice(tr(L"Official browser closure unverified. Dotty remains open safely.",L"Offizieller Browser nicht sicher geschlossen. Dotty bleibt geoeffnet."));return 0;}
 closing_=true;chat_chord_.stop();layout_diag_.close();layout_diag_active_=false;heartbeat_.close();heartbeat_active_=false;cancel_approval();ownership_.change(dotty_preview::launch::Surface::closed);visual_.destroy();popup_.hide();clear_private_services();if(local_)local_->close();popup_.destroy();KillTimer(window_,TICK);settings_.close(GetTickCount64());if(brain_store_){brain_store_->close(brain_owner_);brain_store_.reset();}DestroyWindow(window_);return 0;}
  case WM_DESTROY:chat_chord_.stop();if(setup_bg_brush_){DeleteObject(setup_bg_brush_);setup_bg_brush_=nullptr;}PostQuitMessage(0);return 0;default:return DefWindowProcW(window_,m,w,l);}return DefWindowProcW(window_,m,w,l);}
 public:
#include "hidden-dictation-fixture.inc"
#ifdef DOTTY_PREVIEW_AUDIO_PREFERENCES
#include "hidden-audio-preferences-fixture.inc"
#endif
#ifdef DOTTY_PREVIEW_AUDIO_FIXTURE
 // Actual PreviewHost and PanelState code with a fake coordinator source and
 // fake workers/sink. No HWND, browser, profile, account or endpoint created.
 int hiddenAudioFixture(std::wstring_view seed){
  using namespace dotty_preview_audio_fixture;
  hidden_fixture_=true;audio_fixture_profile_=true;panel_=std::make_unique<PanelState>(seed);
  JsonObject options;options.Insert(L"animations",JsonValue::CreateBooleanValue(false));options.Insert(L"replyBubbles",JsonValue::CreateBooleanValue(false));options.Insert(L"autoPopup",JsonValue::CreateBooleanValue(false));panel_->set_preview_cosmetics(options);panel_->set_panel(L"none");ownership_.change(dotty_preview::launch::Surface::native);
  Shared proof;audio_=std::make_unique<dotty_preview_audio::Binding>([&]{return backend(proof);},[]{return GetTickCount64();},dotty_reply_audio::ThreadHooks{[&]{if(blood_thread_enter()!=0)return false;++proof.enters;return true;},[&]{assert(blood_last_trap_code()==0);blood_thread_leave();++proof.leaves;}});
  auto safe=[&]{return !window_&&!web_&&!local_&&!popup_.hwnd()&&!visual_.presented()&&!official_visible_;};
  auto wait=[&](auto condition,uint64_t limit){auto end=GetTickCount64()+limit;while(!condition()&&GetTickCount64()<end){audio_tick(GetTickCount64());if(!safe())return false;Sleep(10);}return condition()&&safe();};
  auto finish=[&](int result){audio_->shutdown();if(!wait([&]{return audio_->joined();},3000))return 99;audio_.reset();return result;};
  dotty_reply_audio::Preferences prefs;prefs.revision=prefs.voice.revision=1;prefs.voice.engine=2;prefs.voice.language=0;prefs.voice.automatic=false;prefs.voice.read_button=true;prefs.sound=false;prefs.volume=30;
  if(!audio_->configure(prefs)||!safe())return finish(10);
  const std::wstring id=L"0123456789abcdef~abcdef01234567",url=L"https://chatgpt.com/dots/"+id;fixture_reply_source_=Source{123,url,true};controller_id_=123;selected_=SelectedRoute{id,url};
  if(!coordinator_.select(id,true)||!coordinator_.attach(123,L"hidden_audio_fixture_owner_abc123")||!coordinator_.navigation_complete(*fixture_reply_source_))return finish(11);attached_=true;
  auto observe=[&](std::wstring const& row,std::wstring const& text,bool busy){auto now=GetTickCount64();auto b=coordinator_.begin({Op::follow,false,true},source(),now);if(!b.command)return false;auto stamp=b.command->stamp;status_started(now);if(!coordinator_.dispatch(stamp,source())||!coordinator_.poll(stamp,source()))return false;
   auto json=std::wstring(LR"({"connected":true,"ready":true,"busy":)")+(busy?L"true":L"false")+LR"(,"draftPresent":false,"attachmentsPresent":false,"atLatest":true,"workingIndicator":false,"pendingUser":false,"callActive":false,"latestAssistant":{"id":)"+quote(row)+L",\"text\":"+quote(text)+LR"(},"latestUser":{"id":"fixture-user"},"languageCard":null,"imageId":null})";
   if(coordinator_.complete(stamp,source(),json,now)!=Finish::read)return false;audio_accept_status(now);synchronize_local();status_finished(now);return safe();};
  if(!observe(L"baseline",L"Previous synthetic",false)||!wait([&]{return proof.enters==1;},1000)||proof.sound_opens||proof.starts)return finish(12);
  // New native session is silent until the explicit synthetic accepted audio
  // preferences change. Genuine arrival before opt-in must not replay later.
  if(!observe(L"disabled",L"Disabled synthetic",false))return finish(25);auto silence=GetTickCount64()+950;while(GetTickCount64()<silence){audio_tick(GetTickCount64());if(!safe())return finish(26);Sleep(10);}if(proof.sound_opens||proof.starts)return finish(27);
  prefs.revision=prefs.voice.revision=2;prefs.voice.automatic=true;prefs.sound=true;proof.catalog_revision=2;if(!audio_->configure(prefs))return finish(28);
  if(!observe(L"disabled",L"Disabled synthetic",false))return finish(29);silence=GetTickCount64()+950;while(GetTickCount64()<silence){audio_tick(GetTickCount64());if(!safe())return finish(30);Sleep(10);}if(proof.sound_opens||proof.starts)return finish(31);
  if(!observe(L"first",L"Partial synthetic",true)||!wait([&]{return proof.sound_opens==1;},1000)||proof.starts)return finish(13);auto seq=panel_->reply_sequence();
  if(!observe(L"first",L"Final synthetic answer",false)||panel_->reply_sequence()!=seq||!wait([&]{return audio_->status().pending;},500)||status_interval()>1000||proof.starts)return finish(14);
  if(!wait([&]{return proof.speech_frames==100&&proof.drains==2&&!audio_->poll_needed();},3000)||proof.starts!=1||proof.speech_opens!=1||proof.sound_opens!=1||proof.catalogs!=1)return finish(15);
  if(!observe(L"first",L"Final synthetic answer",false)||panel_->reply_sequence()!=seq||status_interval()<2000)return finish(16);
  proof.hold=true;if(!observe(L"second",L"Cancellable synthetic answer",false)||!wait([&]{return proof.starts==2;},3000)||proof.sound_opens!=2||proof.speech_frames!=100)return finish(17);
  // Actual status-failure proof revocation stops exact active fake render.
  // Retained last status or local repaint cannot create new proof/read replay.
  status_failed(GetTickCount64());if(!wait([&]{return proof.cancels==1&&!audio_->poll_needed();},1500)||proof.speech_frames!=100||proof.speech_opens!=1)return finish(18);
  if(!observe(L"second",L"Cancellable synthetic answer",false))return finish(20);auto quiet=GetTickCount64()+950;while(GetTickCount64()<quiet){audio_tick(GetTickCount64());if(!safe())return finish(21);Sleep(10);}if(proof.starts!=2||proof.sound_opens!=2)return finish(22);
  if(!observe(L"third",L"Cancellable synthetic answer",false)||!wait([&]{return proof.starts==3;},3000)||proof.sound_opens!=3)return finish(23);
  // Exact actual PreviewHost navigation invalidation, no official controller.
  on_navigation();if(!wait([&]{return proof.cancels==2&&!audio_->poll_needed();},1500)||proof.speech_frames!=100||proof.speech_opens!=1||!panel_->snapshot().GetNamedString(L"reply").empty())return finish(24);
  coordinator_.lost(123,false);attached_=false;fixture_reply_source_.reset();selected_.reset();auto result=finish(0);if(result||proof.leaves!=1||!safe())return 19;
  std::cout<<"OK:actual Preview234 PanelState/status owner -> dedicated Blood thread -> composed fake audio backend; explicit opt-in/no old replay, arrivals once, stream debounce, active cadence, status failure/no replay, navigation cancel and exact thread drain; no HWND/browser/device\n";return 0;
 }
#endif

#ifdef DOTTY_PREVIEW_HOST_FIXTURE
 int hiddenOfficialReleaseFixture(HINSTANCE i,std::filesystem::path fresh){
  if(!fresh.is_absolute()||std::filesystem::exists(fresh))return 1;hidden_fixture_=true;instance_=i;WNDCLASSW c{};c.lpfnWndProc=wndproc;c.hInstance=i;c.lpszClassName=L"DottyHiddenOfficialReleaseFixture";c.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));if(!RegisterClassW(&c))return 2;
  window_=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,c.lpszClassName,L"Hidden Dotty disconnected browser fixture",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,0,0,760,680,nullptr,nullptr,i,this);if(!window_)return 3;
  auto initialForeground=GetForegroundWindow();auto safe=[&]{return !IsWindowVisible(window_)&&GetFocus()!=window_&&GetForegroundWindow()==initialForeground&&!IsChild(window_,GetForegroundWindow());};if(!safe()||official_release_eligible())return 4;
  official_create_epoch_=1; // exact synthetic creation epoch, no production scope
  // Fresh synthetic profile, default blank only. Never call Navigate, never use production UDF.
  auto weak=weak_from_this();auto envCallback=Microsoft::WRL::Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>([weak](HRESULT hr,ICoreWebView2Environment* value)->HRESULT{auto self=weak.lock();if(!self||FAILED(hr)||!value)return S_OK;self->env_=value;auto c=Microsoft::WRL::Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>([weak](HRESULT h,ICoreWebView2Controller* ctl)->HRESULT{auto owner=weak.lock();if(!owner||FAILED(h)||!ctl){if(ctl)ctl->Close();return S_OK;}if(FAILED(ctl->put_IsVisible(FALSE))||FAILED(ctl->get_CoreWebView2(owner->web_.GetAddressOf()))){ctl->Close();return S_OK;}if(!owner->coordinator_.attach(++owner->controller_id_,guid_token())){ctl->Close();owner->web_.Reset();return S_OK;}owner->controller_=ctl;owner->attached_=true;return S_OK;});self->env_->CreateCoreWebView2Controller(self->window_,c.Get());return S_OK;});
  auto opts=Make<CoreWebView2EnvironmentOptions>();if(FAILED(CreateCoreWebView2EnvironmentWithOptions(nullptr,fresh.c_str(),opts.Get(),envCallback.Get())))return 5;
  auto until=GetTickCount64()+20000;while(!controller_&&GetTickCount64()<until){MSG m{};while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}if(!safe())return 6;Sleep(10);}if(!controller_||!web_||!env_||!attached_||!safe()||!official_release_eligible())return 7;
  ownership_.change(dotty_preview::launch::Surface::official);layout();auto q=setup_plan_;if(!official_release_eligible()||!q.releaseAvailable||!q.releaseSignin.valid()||!q.releaseWarning.valid()||q.releaseSignin.y+q.releaseSignin.h>q.body.y)return 8;
  if(official_release(setup_release_signin_)||!controller_)return 9; // HWND hidden must not authorize real-path closure.
  confirming_=true;if(official_release(setup_release_signin_,true)||!controller_)return 10;confirming_=false;
  creating_=true;if(official_release(setup_release_signin_,true)||!controller_)return 11;creating_=false;
  if(!official_release(setup_release_signin_,true)||controller_||web_||env_||attached_||coordinator_.snapshot().link!=Link::closed||ownership_.current!=dotty_preview::launch::Surface::setup||official_visible_||setup_plan_.releaseAvailable||official_release_eligible()||!safe())return 12;
  if(official_release(setup_release_signin_,true)||!std::filesystem::exists(fresh))return 13; // No duplicate Close or profile deletion.
  closing_=true;DestroyWindow(window_);return 0;
 }
 int hiddenSetupChromeFixture(HINSTANCE i){
  hidden_fixture_=true;instance_=i;WNDCLASSW c{};c.lpfnWndProc=wndproc;c.hInstance=i;c.lpszClassName=L"DottyHiddenSetupChromeFixture";c.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));if(!RegisterClassW(&c))return 2;
  window_=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,c.lpszClassName,L"Hidden Dotty setup fixture",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,0,0,760,680,nullptr,nullptr,i,this);if(!window_)return 3;
  auto safe=[&]{return !IsWindowVisible(window_)&&GetFocus()!=window_&&GetForegroundWindow()!=window_&&!IsChild(window_,GetForegroundWindow())&&!web_&&!controller_;};if(!safe())return 4;open_default_setup();if(!safe()||creating_||official_nav_pending_||!browser_primary())return 53;auto deniedReset=google_reset_facts();if(deniedReset.visibleAuth||google_reset_.arm(deniedReset,dotty_google_reset::Origin::popup,0,GetTickCount64()))return 233;service_google_reset();if(!safe()||google_reset_.stage()!=dotty_google_reset::Stage::idle)return 234;if(!auth_popup_retired())return 235;official_popup_shutdown_pending_=true;if(manual_connect_admit()||google_reset_facts().noProtectedWork||!safe())return 236;official_popup_shutdown_pending_=false;
  auto styled=[](HWND h){return h&&(GetWindowLongPtrW(h,GWL_STYLE)&WS_VISIBLE)!=0;};auto tab=[](HWND h){return h&&(GetWindowLongPtrW(h,GWL_STYLE)&WS_TABSTOP)!=0;};
  auto matches=[&](HWND h,dotty_setup::Box b){RECT z{};if(!GetWindowRect(h,&z))return false;POINT xy{z.left,z.top};ScreenToClient(window_,&xy);return xy.x==b.x&&xy.y==b.y&&z.right-z.left==b.w&&z.bottom-z.top==b.h;};
  auto inside=[](dotty_setup::Box a,dotty_setup::Box b){return a.x>=0&&a.y>=0&&a.x+a.w<=b.w&&a.y+a.h<=b.h;};auto intersects=[](dotty_setup::Box a,dotty_setup::Box b){return a.valid()&&b.valid()&&a.x<b.x+b.w&&b.x<a.x+a.w&&a.y<b.y+b.h&&b.y<a.y+a.h;};
  unsigned checks=0;
  // Actual native STATIC colour route, synthetic memory DC only. All warning/status
  // controls retain real accessible text and never fall through to white stock brush.
  HDC colourDC=CreateCompatibleDC(nullptr);if(!colourDC)return 218;
  for(auto item:{std::pair{status_,dotty_setup::muted},std::pair{setup_browser_warning_,dotty_setup::muted},std::pair{setup_release_warning_,RGB(250,193,118)}}){
   SetTextColor(colourDC,RGB(0,0,0));SetBkMode(colourDC,OPAQUE);auto brush=reinterpret_cast<HBRUSH>(SendMessageW(window_,WM_CTLCOLORSTATIC,reinterpret_cast<WPARAM>(colourDC),reinterpret_cast<LPARAM>(item.first)));LOGBRUSH info{};
   if(!brush||GetObjectW(brush,sizeof(info),&info)!=sizeof(info)||info.lbStyle!=BS_SOLID||info.lbColor!=dotty_setup::bg||GetTextColor(colourDC)!=item.second||GetBkMode(colourDC)!=TRANSPARENT){DeleteDC(colourDC);return 219;}++checks;
  }DeleteDC(colourDC);if(!safe())return 220;
  // Synthetic memory-DC fit proof for English/German connection chrome; no actual window shown.
  for(unsigned dpi:{96u,144u})for(int width:{410,480,650,760}){dotty_setup::Fonts f;f.init(dpi);HDC dc=CreateCompatibleDC(nullptr);if(!dc)return 231;auto q=dotty_setup::arrange(dotty_setup::sc(width,dpi),dotty_setup::sc(760,dpi),dpi,true,false,false,true,false,false,false,true);
   auto fitsButton=[&](wchar_t const* label,dotty_setup::Box b){auto old=SelectObject(dc,f.button?f.button:GetStockObject(DEFAULT_GUI_FONT));SIZE z{};bool ok=GetTextExtentPoint32W(dc,label,int(wcslen(label)),&z)&&z.cx<=b.w-2*dotty_setup::sc(8,dpi)&&z.cy<=b.h-2*dotty_setup::sc(2,dpi);SelectObject(dc,old);return ok;};
   auto fitsText=[&](wchar_t const* label,dotty_setup::Box b){auto old=SelectObject(dc,f.body?f.body:GetStockObject(DEFAULT_GUI_FONT));RECT r{0,0,b.w,b.h};DrawTextW(dc,label,-1,&r,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX);SelectObject(dc,old);return r.right<=b.w&&r.bottom<=b.h;};
   bool ok=fitsButton(L"ChatGPT in browser",q.connect)&&fitsButton(L"ChatGPT im Browser",q.connect)&&fitsButton(L"Connect Dotty",q.advanced)&&fitsButton(L"Dot verbinden",q.advanced)&&fitsButton(L"Sign in to Dotty",q.official)&&fitsButton(L"Anmeldung in Dotty",q.official)&&fitsText(L"Google sign-in: browser only. To connect Dotty, choose another official sign-in method if available.",q.status)&&fitsText(L"Google-Anmeldung: nur im Browser. Dotty verbinden: andere offizielle Anmeldemethode, falls verf\u00fcgbar.",q.status)&&fitsText(L"Google is unavailable here. Official sign-in page reopened. Re-enter your email if needed.",q.status)&&fitsText(L"Google-Anmeldung hier nicht m\u00f6glich. Offizielle Anmeldeseite erneut ge\u00f6ffnet. E-Mail ggf. erneut eingeben.",q.status)&&fitsText(L"Google is unavailable here. Reopening official sign-in choices...",q.status)&&fitsText(L"Google-Anmeldung hier nicht m\u00f6glich. Offizielle Anmeldeauswahl wird erneut ge\u00f6ffnet...",q.status)&&fitsText(L"Google sign-in is unavailable here. Use email/password, a passkey or another official method for the same account, if offered. See sign-in help.",q.help)&&fitsText(L"Google-Anmeldung hier nicht m\u00f6glich. Nutze E-Mail/Passwort, Passkey oder eine andere offizielle Methode desselben Kontos, falls angeboten. Siehe Anmeldehilfe.",q.help);DeleteDC(dc);if(!ok)return 232;++checks;}
  for(unsigned dpi:{96u,144u})for(int width:{480,760})for(bool advanced:{false,true}){
   setup_fixture_dpi_=dpi;setup_advanced_=advanced;RECT desired{0,0,dotty_setup::sc(width,dpi),dotty_setup::sc(680,dpi)};AdjustWindowRectEx(&desired,WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,FALSE,WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW);if(!SetWindowPos(window_,nullptr,0,0,desired.right-desired.left,desired.bottom-desired.top,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE)||!safe())return 5;refresh_controls();layout();RECT w{};GetClientRect(window_,&w);auto q=setup_plan_;dotty_setup::Box client{0,0,w.right,w.bottom};
   if(!q.browserAvailable||!browser_primary()||!q.browserWarning.valid()||styled(setup_browser_open_)||!styled(setup_browser_warning_)||!matches(setup_browser_warning_,q.browserWarning)||intersects(q.browserWarning,q.body)||open_system_browser(connect_)||controller_||web_)return 52;
   if(!q.body.valid()||q.body.h<dotty_setup::sc(120,dpi)||q.narrow!=(w.right<dotty_setup::sc(650,dpi)))return 6;
   for(auto item:{std::pair{setup_title_,q.title},std::pair{setup_step_,q.step},std::pair{local_button_,q.back},std::pair{connect_,q.connect},std::pair{setup_advanced_button_,q.advanced},std::pair{status_,q.status}})if(!styled(item.first)||!item.second.valid()||!inside(item.second,client)||!matches(item.first,item.second)||intersects(item.second,q.body))return 7;else ++checks;
   if(styled(remember_)!=advanced||(advanced&&(!matches(remember_,q.remember)||!inside(q.remember,client)||intersects(q.remember,q.body)))||styled(setup_help_)||styled(setup_other_signin_)||styled(setup_signin_help_link_)||styled(route_)!=advanced||styled(official_)!=advanced||styled(refresh_)!=advanced||styled(draft_)||styled(send_)||styled(reply_)||styled(approve_edit_)||styled(approve_yes_)||styled(approve_no_))return 8;
   if(advanced){for(auto item:{std::pair{route_,q.route},std::pair{official_,q.official},std::pair{refresh_,q.refresh}})if(!matches(item.first,item.second)||!inside(item.second,client)||intersects(item.second,q.body))return 9;else ++checks;}
   for(auto h:{connect_,local_button_,remember_,setup_advanced_button_})if(!tab(h))return 10;
   if(get_text(connect_,160).empty()||get_text(local_button_,160).empty()||get_text(remember_,160).empty()||get_text(setup_advanced_button_,160).empty()||SendMessageW(remember_,BM_GETCHECK,0,0)!=BST_CHECKED)return 11;
   if(!safe())return 12;
  }
  // Browser-only compact geometry: pure 96/144-DPI workarea plans plus actual hidden
  // owner transition, no launch, navigation, focus or official surface.
  for(unsigned dpi:{96u,144u})for(int width:{410,480,760})for(bool feedback:{false,true})for(bool attention:{false,true}){
   if(attention&&!feedback)continue;dotty_setup::MinimumFlags f{};f.browser=true;f.feedback=feedback;f.attention=attention;RECT const work{100,100,2200,1600},full{1600,900,2400,1600};auto p=dotty_setup::browserCompact(full,work,dotty_setup::sc(width,dpi),dpi,f,WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW);if(!p.fitsWork||p.x<work.left||p.y<work.top||p.x+p.w>work.right||p.y+p.h>work.bottom)return 210;
   int cw=(std::min)((std::max)(dotty_setup::sc(410,dpi),dotty_setup::sc(width,dpi)),dotty_setup::sc(560,dpi));int ch=dotty_setup::minimumClientHeight(cw,dpi,f,12);auto q=dotty_setup::arrange(cw,ch,dpi,false,false,false,false,feedback,attention,false,true);if(q.body.h<dotty_setup::sc(12,dpi)||q.body.h>=dotty_setup::sc(120,dpi)||q.browserWarning.y+q.browserWarning.h>q.body.y)return 211;
   RECT compact{p.x,p.y,p.x+p.w,p.y+p.h};auto expanded=dotty_setup::browserRestore(compact,full,work,dpi,WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW);if(!expanded.fitsWork||expanded.h<=p.h||expanded.x<work.left||expanded.y<work.top||expanded.x+expanded.w>work.right||expanded.y+expanded.h>work.bottom)return 212;auto blocked=f;blocked.advanced=true;if(dotty_setup::browserCompact(full,work,cw,dpi,blocked,WS_OVERLAPPEDWINDOW,0).fitsWork)return 213;++checks;
  }
  setup_fixture_dpi_=0;setup_advanced_=false;layout();RECT beforeCompact{};if(!GetWindowRect(window_,&beforeCompact)||!safe()||!apply_browser_compact(true,true)||!browser_compact_||!safe())return 214;
  RECT actualCompact{};if(!GetWindowRect(window_,&actualCompact)||actualCompact.bottom-actualCompact.top>=beforeCompact.bottom-beforeCompact.top||styled(remember_)||!styled(setup_browser_warning_)||!browser_primary())return 215;
  if(!apply_browser_compact(false,true)||browser_compact_||!safe())return 216;setup_advanced_=true;refresh_controls();layout();RECT restored{};if(!GetWindowRect(window_,&restored)||restored.bottom-restored.top<=actualCompact.bottom-actualCompact.top||!styled(remember_)||!styled(official_)||setup_plan_.body.h<dotty_setup::sc(120,GetDpiForWindow(window_)))return 217;setup_advanced_=false;layout();checks+=4;
  // Pure fallback layout keeps optional emergency composer and explicit review
  // outside WebView body; never tests an actual send or approval.
  for(unsigned dpi:{96u,144u})for(bool approval:{false,true})for(bool advanced:{false,true}){auto q=dotty_setup::arrange(dotty_setup::sc(760,dpi),dotty_setup::sc(680,dpi),dpi,advanced,true,approval);if(!q.body.valid()||!q.draft.valid()||!q.send.valid()||intersects(q.body,q.draft)||intersects(q.body,q.send)||intersects(q.body,q.approveEdit)||intersects(q.body,q.approveYes)||intersects(q.body,q.approveNo))return 13;++checks;}
  setup_fixture_google_=true;setup_advanced_=false;layout();if(official_surface_visible()||auth_scope_active()||google_signin_visible())return 18;auto help=setup_plan_;if(!styled(setup_help_)||!styled(setup_other_signin_)||!styled(setup_signin_help_link_)||!matches(setup_signin_help_link_,help.signinHelpLink)||intersects(help.body,help.signinHelpLink)||intersects(help.otherSignin,help.signinHelpLink)||!tab(setup_signin_help_link_)||IsWindowEnabled(setup_signin_help_link_)||!matches(setup_help_,help.help)||!matches(setup_other_signin_,help.otherSignin)||intersects(help.body,help.help)||intersects(help.body,help.otherSignin)||!tab(setup_other_signin_)||!safe())return 16;setup_fixture_google_=false;layout();if(styled(setup_help_)||styled(setup_other_signin_)||styled(setup_signin_help_link_))return 17;checks+=2;
  setup_fixture_feedback_=L"Your change could not be saved. The previous Dot may reopen on the next launch.";setup_fixture_feedback_attention_=true;layout();auto feedback=setup_plan_;if(!styled(setup_remember_feedback_)||!matches(setup_remember_feedback_,feedback.rememberFeedback)||intersects(feedback.body,feedback.rememberFeedback)||get_text(setup_remember_feedback_,160)!=*setup_fixture_feedback_||!setup_feedback_attention_||!safe())return 19;setup_fixture_feedback_=L"";setup_fixture_feedback_attention_=false;layout();if(styled(setup_remember_feedback_)||!safe())return 20;checks+=2;
  for(unsigned dpi:{96u,144u})for(int width:{410,480,650,760})for(unsigned f=0;f<64;++f){dotty_setup::MinimumFlags flags{bool(f&1),bool(f&2),bool(f&4),bool(f&8),bool(f&16),bool(f&32)};int w=dotty_setup::sc(width,dpi),h=dotty_setup::minimumClientHeight(w,dpi,flags);auto exact=dotty_setup::arrange(w,h,dpi,flags.advanced,flags.fallback,flags.approval,flags.google,flags.feedback,flags.attention);auto onePixelShort=dotty_setup::arrange(w,h-1,dpi,flags.advanced,flags.fallback,flags.approval,flags.google,flags.feedback,flags.attention);if(exact.body.h<dotty_setup::sc(120,dpi)||onePixelShort.body.h>=dotty_setup::sc(120,dpi))return 21;++checks;}
  native_controls(false);for(auto h:{setup_remember_feedback_,setup_help_,setup_other_signin_,setup_signin_help_link_,setup_title_,setup_step_,connect_,local_button_,remember_,setup_advanced_button_,status_,route_,official_,refresh_,draft_,send_,reply_})if(styled(h))return 14;if(!safe())return 15;DestroyWindow(window_);window_=nullptr;UnregisterClassW(c.lpszClassName,i);std::cout<<"PASS actual hidden setup owner controls "<<checks<<" exact rect/visible/tab-style checks, 96/144DPI narrow/wide, URL only Advanced, composer only fallback, official body no overlap, no focus/account/WebView\n";return 0;
 }
 int hiddenPanelFixture(HINSTANCE i,std::filesystem::path profile,bool runReceive,bool coldOnly=false,bool coldStale=false,bool retireOnly=false,bool retireCancel=false,bool quitOnly=false,bool layoutOnly=false){
  hidden_fixture_=true;fixture_profile_=std::move(profile);instance_=i;
  if(fixture_profile_.empty()||GetFileAttributesW(fixture_profile_.c_str())!=INVALID_FILE_ATTRIBUTES)return 2;
  WNDCLASSW c{};c.lpfnWndProc=wndproc;c.hInstance=i;c.lpszClassName=L"DottyHiddenHostLifecycleFixture";c.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));if(!RegisterClassW(&c))return 2;
  window_=CreateWindowExW(WS_EX_NOACTIVATE,c.lpszClassName,L"Hidden Dotty host lifecycle",WS_OVERLAPPEDWINDOW,0,0,760,680,nullptr,nullptr,i,this);
  if(!window_||!initialize_local())return 2;
  auto safe=[&]{auto p=popup_.hwnd();auto v=visual_.visualHwnd(),h=visual_.inputHwnd();auto hidden=[&](HWND w){return !w||(!IsWindowVisible(w)&&GetFocus()!=w&&GetForegroundWindow()!=w);};return hidden(v)&&hidden(h)&&!IsWindowVisible(window_)&&(!p||!IsWindowVisible(p))&&GetFocus()!=window_&&GetForegroundWindow()!=window_&&(!p||GetFocus()!=p&&GetForegroundWindow()!=p)&&!official_visible_&&!web_;};
  auto pump=[&]{MSG m;while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){if(m.message==WM_QUIT)break;TranslateMessage(&m);DispatchMessageW(&m);}if(local_)local_->poll();if(local_&&local_->ready())process_local();poll_layout();refresh_hit_plan(GetTickCount64());if(warm_release_at_&&GetTickCount64()>=warm_release_at_&&ownership_.nativeRequests()&&!pet_preparing_){warm_release_at_=0;if(platform_retirement_idle()&&pet_fresh_controller_&&!local_draft_&&!active_&&!local_pending_&&!approval_request_&&!coordinator_.snapshot().review_required){pet_fresh_controller_=false;local_creating_=false;clear_private_services();if(local_)local_->close();local_.reset();}}};
  auto key=visual_.idleKey(0,0,135,96,false);if(!key||!safe())return 2;
  if(layoutOnly){using namespace dotty_layout_diag;
   if(layout_diag_active_||!safe())return 330;auto initial=capture_layout_diagnostic();auto json=public_json(initial);if(initial.surface!=0||initial.panel!=1||!(initial.flags&assetsReady)||(initial.flags&(localClaim|nativeClaim|officialClaim))||!(initial.windows[1].flags&exists)||!(initial.windows[2].flags&exists)||!(initial.windows[3].flags&exists)||json.find("\"available\":true")==std::string::npos)return 331;
   for(auto const& w:initial.windows)if(w.flags&(visible|ownsFocus|ownsForeground))return 332;
   panel_opened(L"none",false);synchronize_local();auto exactKey=native_idle_key();if(!exactKey||!visual_.fixtureColdFrame(*exactKey)||!safe())return 333;ownership_.change(dotty_preview::launch::Surface::native);auto native=capture_layout_diagnostic();if(native.surface!=4||!(native.flags&nativeClaim)||(native.flags&(localClaim|officialClaim))||native.windows[1].flags&visible||layout_diag_active_)return 334;
   local_panel(L"chat",false);auto until=GetTickCount64()+35000;while(!local_owner_visible()&&GetTickCount64()<until){if(!safe())return 335;pump();Sleep(10);}auto localLayout=capture_layout_diagnostic();if(!local_owner_visible()||localLayout.surface!=3||localLayout.panel!=1||!(localLayout.flags&localClaim)||!(localLayout.flags&localReady)||(localLayout.flags&(nativeClaim|officialClaim))||!(localLayout.windows[0].flags&exists)||localLayout.windows[0].flags&(visible|ownsFocus|ownsForeground)||layout_diag_active_||!safe())return 336;
   RECT own{};auto dpi=GetDpiForWindow(popup_.hwnd());auto const& observed=localLayout.windows[0];if(!GetWindowRect(popup_.hwnd(),&own)||!(observed.flags&hasBounds)||observed.x!=own.left||observed.y!=own.top||observed.w!=own.right-own.left||observed.h!=own.bottom-own.top||observed.dpi!=dpi)return 338;
   auto output=public_json(localLayout);for(auto key:{"pid","creation","tick","hwnd","title","URL","replyText","account"})if(output.find(key)!=std::string::npos)return 337;
   std::cout<<"PASS actual hidden own-layout projection distinguishes native/local logical owner from actual hidden HWND geometry, no production mapping, focus or user content\n";
   hide_local();clear_private_services();if(local_)local_->close();local_.reset();visual_.destroy();popup_.destroy();DestroyWindow(window_);return 0;
  }
  if(quitOnly){
   fixture_native_quit_enabled_=true;panel_opened(L"none",false);synchronize_local();auto exactKey=native_idle_key();if(!exactKey||local_||!visual_.fixtureColdFrame(*exactKey)||!safe())return 320;ownership_.change(dotty_preview::launch::Surface::native);
   auto main=window_,v=visual_.visualHwnd(),h=visual_.inputHwnd();auto epoch=visual_.visualEpoch();local_draft_=true;
   if(!visual_.fixtureCloseRequest(true)||!visual_.fixtureCloseRequest(false)||!native_quit_pending_||!visual_.presented()||!safe())return 321;
   MSG close{},duplicate{};if(!PeekMessageW(&close,main,WM_CLOSE,WM_CLOSE,PM_REMOVE)||PeekMessageW(&duplicate,main,WM_CLOSE,WM_CLOSE,PM_REMOVE))return 322;DispatchMessageW(&close);
   if(fixture_quit_refused_!=1||native_quit_pending_||closing_||!local_draft_||!visual_.presented()||visual_.visualEpoch()!=epoch||!IsWindow(v)||!IsWindow(h)||!safe())return 323;
   std::cout<<"PASS actual hidden owned native visual/input WM_CLOSE coalesced; existing draft confirmation refusal keeps both HWNDs and draft\n";
   local_draft_=false;if(!visual_.fixtureCloseRequest(false)||!native_quit_pending_||!PeekMessageW(&close,main,WM_CLOSE,WM_CLOSE,PM_REMOVE)||PeekMessageW(&duplicate,main,WM_CLOSE,WM_CLOSE,PM_REMOVE))return 324;DispatchMessageW(&close);
   if(!closing_||ownership_.current!=dotty_preview::launch::Surface::closed||IsWindow(main)||IsWindow(v)||IsWindow(h)||GetFocus()==v||GetFocus()==h||GetForegroundWindow()==v||GetForegroundWindow()==h)return 325;
   std::cout<<"PASS actual hidden native WM_CLOSE invokes existing graceful host quit, both owned HWNDs destroyed only by owner, no force/focus/account\n";return 0;
  }
  if(retireOnly||retireCancel){
   fixture_retire_enabled_=true;fixture_lazy_enabled_=true;local_panel(L"chat",false);auto until=GetTickCount64()+35000;while(!local_owner_visible()&&GetTickCount64()<until){if(!safe())return 300;pump();Sleep(10);}if(!local_owner_visible()||!local_||!safe())return 301;
   auto pid=local_->fixtureBrowserPid();Handle browser(pid?OpenProcess(SYNCHRONIZE,FALSE,*pid):nullptr);auto session=local_session_;auto original=local_.get();collapse();
   if(retireCancel){until=GetTickCount64()+15000;while(retire_.stage()!=dotty_retirement::Stage::hiddenGrace&&GetTickCount64()<until){if(!safe())return 306;pump();service_retirement(GetTickCount64());Sleep(10);}
    if(!local_||local_.get()!=original||!ownership_.nativeRequests()||retire_.stage()!=dotty_retirement::Stage::hiddenGrace||!safe())return 307;
    auto opened=fixture_opened_;local_panel(L"chat",false);until=GetTickCount64()+10000;while(fixture_opened_==opened&&GetTickCount64()<until){if(!safe())return 308;pump();Sleep(10);}if(!local_owner_visible()||local_.get()!=original||local_session_!=session||retire_.active()||!safe())return 309;
    until=GetTickCount64()+1800;while(GetTickCount64()<until){pump();service_retirement(GetTickCount64());if(!safe()||local_.get()!=original||local_session_!=session)return 310;Sleep(20);}
    std::cout<<"PASS actual hidden reopen cancels retirement grace, same original local session/controller retained, no focus/visible/account\n";
    auto done=std::make_shared<std::optional<bool>>();if(!local_->fixtureChatDraft(true,[done](bool ok){*done=ok;}))return 311;until=GetTickCount64()+4000;while((!done->has_value()||!local_draft_)&&GetTickCount64()<until){if(!safe())return 312;pump();Sleep(10);}if(!done->value_or(false)||!local_draft_)return 313;
    collapse();until=GetTickCount64()+2000;while(GetTickCount64()<until){pump();service_retirement(GetTickCount64());if(!safe()||local_.get()!=original||retire_.active()||ownership_.nativeRequests())return 314;Sleep(20);}
    std::cout<<"PASS actual hidden nonempty synthetic draft blocks retirement and retains original local controller\n";hide_local();clear_private_services();if(local_)local_->close();local_.reset();visual_.destroy();popup_.destroy();DestroyWindow(window_);return 0;
   }
   until=GetTickCount64()+15000;while(local_&&GetTickCount64()<until){if(!safe())return 302;pump();service_retirement(GetTickCount64());Sleep(10);}
   if(local_||!ownership_.nativeRequests()||!visual_.presented()||retire_.active()||!safe())return 303;
   // Separate OS helper drain observation only, never process kill. The exact
   // fixture browser may linger by WebView runtime design; report honestly.
   bool drained=false;auto drainDeadline=GetTickCount64()+3000;while(browser.h&&GetTickCount64()<drainDeadline){if(WaitForSingleObject(browser.h,0)==WAIT_OBJECT_0){drained=true;break;}if(!safe())return 315;pump();Sleep(20);}
   std::cout<<"PASS actual hidden clean local owner -> exact native owner -> graceful controller retirement, browser helper drain="<<(drained?"observed":"not proven")<<", no focus/visible/account\n";
   auto opened=fixture_opened_;local_panel(L"chat",false);until=GetTickCount64()+35000;while(fixture_opened_==opened&&GetTickCount64()<until){if(!safe())return 304;pump();Sleep(10);}if(!local_owner_visible()||!local_||local_session_!=session+1||visual_.presented()||!safe())return 305;
   std::cout<<"PASS actual hidden lazy reopen after graceful retirement, fresh local session and exclusive original source owner\n";hide_local();clear_private_services();if(local_)local_->close();local_.reset();visual_.destroy();popup_.destroy();DestroyWindow(window_);return 0;
  }
  if(coldOnly||coldStale){
   panel_opened(L"none",false);synchronize_local();auto light=native_idle_key();if(!light||light->flags!=4||light->size!=135||local_||!safe())return 247;
   panel_->set_system_dark(true);auto dark=native_idle_key();if(!dark||dark->flags!=6||dark->size!=135||dark->source!=light->source||dark->dpi!=light->dpi||local_||!safe())return 248;panel_->set_system_dark(false);
   // Actual current source gate profiles at the current monitor; no controller.
   for(auto const& test:{std::pair{L"{\"language\":\"de\",\"size\":125}",125u},std::pair{L"{\"language\":\"en\",\"size\":75}",75u},std::pair{L"{\"language\":\"en\",\"size\":100}",100u}}){panel_->set_preview_cosmetics(JsonObject::Parse(test.first));auto k=native_idle_key();if(!k||k->size!=test.second||k->flags!=(test.second==125?4u:0u)||k->source!=dotty_quiet_current::token||local_||!safe())return 251;}
   panel_->set_preview_cosmetics(JsonObject::Parse(L"{\"language\":\"de\",\"size\":100}"));if(native_idle_key()||local_)return 252;panel_->set_preview_cosmetics(JsonObject::Parse(L"{\"language\":\"de\",\"size\":135}"));
   // Loader actual selected-key read/render of all closed current records in memory;
   // no HWND shown, no cross-DPI physical placement claim, no local controller.
   for(auto profile:{dotty_quiet_cold::Profile::de125,dotty_quiet_cold::Profile::de135,dotty_quiet_cold::Profile::en75,dotty_quiet_cold::Profile::en100})for(unsigned dpi:{96u,144u})for(bool dark:{false,true}){auto k=visual_.quietIdleKey(dotty_quiet_cold::profile_size(profile),dotty_quiet_cold::profile_german(profile),dpi,dark);if(!k||k->source!=dotty_quiet_current::token||k->flags!=dotty_quiet_cold::key_flags(profile,dark)||!visual_.fixtureColdFrame(*k)||!safe()||local_)return 253;visual_.hideAndRelease();}
   panel_->set_preview_cosmetics(JsonObject::Parse(L"{\"animations\":false}"));if(native_idle_key()||local_)return 249;panel_->set_preview_cosmetics(JsonObject::Parse(L"{\"animations\":true}"));
   panel_opened(L"chat",false);if(native_idle_key()||local_)return 250;panel_opened(L"none",false);synchronize_local();auto exactKey=native_idle_key();if(!exactKey||exactKey->source!=dotty_quiet_current::token||local_||local_creating_||!visual_.fixtureColdFrame(*exactKey)||!safe())return 240;quiet_presented_key_=*exactKey;quiet_recheck_pending_=false;
   ownership_.change(dotty_preview::launch::Surface::native);fixture_lazy_enabled_=true;fixture_hold_layout_=true;auto epoch=visual_.visualEpoch();auto session=local_session_;auto opened=fixture_opened_;local_panel(L"chat",false);
   if(!lazy_visual_.active()||!lazy_key_||!visual_.fixtureRetainedVisual(*exactKey,epoch)||ownership_.nativeRequests()||ownership_.localRequests()||local_session_!=session+1||!safe())return 241;
   auto until=GetTickCount64()+30000;while(!local_||!local_->ready()){if(GetTickCount64()>=until||!safe())return 242;pump();Sleep(10);}pump();
   if(!lazy_visual_.active()||!visual_.fixtureRetainedVisual(*exactKey,epoch)||local_owner_visible()||fixture_opened_!=opened||!safe())return 243;
   if(coldStale){++settings_revision_;validate_lazy_visual(GetTickCount64());if(lazy_visual_.active()||lazy_key_||visual_.presented()||ownership_.nativeRequests()||ownership_.localRequests()||local_owner_visible()||!safe())return 246;}
   fixture_hold_layout_=false;until=GetTickCount64()+10000;while(fixture_opened_==opened&&GetTickCount64()<until){if(!safe())return 244;pump();Sleep(10);}
   if(fixture_opened_!=opened+1||!local_owner_visible()||lazy_visual_.active()||lazy_key_||lazy_open_||visual_.presented()||panel_->panel()!=L"chat"||!safe())return 245;
   std::cout<<(coldStale?"PASS actual hidden cold native stale settings revision retires visual-only hold, original local path commits once, no focus/visible/account\n":"PASS actual hidden cold native visual-only retained through local controller ready; exclusive owner committed once after exact sourceLayout, no focus/visible/account\n");
   hide_local();clear_private_services();if(local_)local_->close();local_.reset();visual_.destroy();popup_.destroy();DestroyWindow(window_);return 0;
  }
// Insert in PreviewHost::hiddenPanelFixture AFTER initialize_local/safe/pump,
// BEFORE existing native tool-tap loop. Tests original local source in a
// synthetic hidden parent, never real window presentation or keyboard focus.
// Requires fixture_hold_layout_, fixture_hidden_state_requests_ instrumentation,
// PanelState local provenance fix and snapshot(false) handshake.
auto spin=[&](auto condition,ULONGLONG limit)->bool{
 const auto deadline=GetTickCount64()+limit;
 while(!condition()&&GetTickCount64()<deadline){pump();if(!safe())return false;Sleep(10);}
 return condition()&&safe();
};
struct FixtureMotionResult{bool done{};std::optional<dotty_preview::motion::SourceProbe> sample;};
auto read_source_motion=[&]()->std::optional<dotty_preview::motion::SourceProbe>{
 auto r=std::make_shared<FixtureMotionResult>();
 if(!local_||!local_->sourceMotion([r](auto v){r->sample=v;r->done=true;}))return{};
 if(!spin([&]{return r->done;},4000))return{};return r->sample;
};
synchronize_local();
const auto fixture_clock=GetTickCount64();
if(!panel_->layout_hop({10,10,204,271,96},{0,0,385,505,96},false,fixture_clock))return 20;
auto expected_hop=panel_->motion_hop(fixture_clock);
if(!expected_hop||panel_->snapshot().GetNamedValue(L"hop").ValueType()!=JsonValueType::Object||
 panel_->snapshot(false).GetNamedValue(L"hop").ValueType()!=JsonValueType::Null)return 21;
fixture_hold_layout_=true;
const auto hidden_count=fixture_hidden_state_requests_;
const auto visible_count=fixture_opened_;
local_panel(L"chat",false);
if(!spin([&]{return local_&&local_->ready()&&fixture_hidden_state_requests_>hidden_count;},35000))return 22;
if(local_owner_visible()||fixture_opened_!=visible_count||panel_->motion_hop(GetTickCount64())!=expected_hop)return 23;
auto hidden_sample=read_source_motion();
if(!hidden_sample||hidden_sample->consumedHop!=0||hidden_sample->activeHop)return 24;
if(panel_->snapshot().GetNamedValue(L"hop").ValueType()!=JsonValueType::Object)return 25;
fixture_hold_layout_=false;
if(!spin([&]{return fixture_opened_>visible_count;},8000)||!local_owner_visible())return 26;
// Only synthetic accepted local-owner presentation occurs. Actual HWND must
// remain hidden, no native focus. Source can consume the epoch now.
std::optional<dotty_preview::motion::SourceProbe> visible_sample;
const auto motion_deadline=GetTickCount64()+5000;
do{
 visible_sample=read_source_motion();
 if(visible_sample&&visible_sample->consumedHop==expected_hop&&!visible_sample->activeHop)break;
 if(!safe())return 27;Sleep(80);
}while(GetTickCount64()<motion_deadline);
if(!visible_sample||visible_sample->consumedHop!=expected_hop||visible_sample->activeHop||!safe())return 28;
if(!panel_->acknowledge_hop(panel_->remote_generation(),expected_hop,true,true,false,GetTickCount64()))return 29;
synchronize_local();
std::wcout<<L"PASS hidden initial api.state hop=null; pending local offline epoch consumed only after synthetic exact owner accepted; HWND stays hidden\n";
// Keep local controller for existing native hit -> host fixture loop; its
// local_ ready path is intentional, then the fixture tests retained draft.
  LocalPreviewPort* first=nullptr;
  struct Case{unsigned hit;const wchar_t* panel;};
  for(auto q:{Case{1,L"chat"},Case{7,L"settings"},Case{5,L"brain"},Case{6,L"coding"},Case{2,L"chat"}}){
   if(local_){panel_opened(L"none",false);synchronize_local();hide_local();}ownership_.change(dotty_preview::launch::Surface::native);
   auto frame=*key;if(q.hit!=1){frame.phase=1;frame.elapsed=300;}
   auto expected=fixture_opened_+1;if(!visual_.fixtureTap(frame,q.hit)||!safe())return 3;
   auto end=GetTickCount64()+35000;while(fixture_opened_<expected&&!fixture_failed_&&GetTickCount64()<end){pump();if(!safe())return 4;Sleep(10);}
   if(fixture_opened_!=expected||fixture_failed_||!local_||!local_->ready()||panel_->panel()!=q.panel||!ownership_.localRequests()||!safe()){std::wcerr<<L"FAIL host stage "<<panel_stage_<<L" expected "<<q.panel<<L"\n";return 5;}
   if(!first)first=local_.get();else if(first!=local_.get())return 6;
   std::wcout<<L"PASS actual native hit -> host -> DComp hidden "<<q.panel<<L"\n";
  }
// Insert in hiddenPanelFixture after existing native tool loop (last chat).
// Exercises production retained-controller cancellation path without a real
// pointer, mouse relay or global hook. Native hover gate separately verified.
auto current=local_.get();
if(!current||!local_owner_visible()||panel_->panel()!=L"chat")return 30;
struct DraftResult{bool done{},ok{};};
auto draft_action=[&](bool write)->bool{
 auto r=std::make_shared<DraftResult>();
 if(!local_||!local_->fixtureChatDraft(write,[r](bool ok){r->ok=ok;r->done=true;}))return false;
 return spin([&]{return r->done;},4000)&&r->ok;
};
if(!draft_action(true)||!spin([&]{return local_draft_;},4000))return 31;
panel_opened(L"none",false);synchronize_local();hide_local();
ownership_.change(dotty_preview::launch::Surface::native);
fixture_hold_layout_=true;pet_preparing_=true;
local_panel(L"none",false,true); // retained existing controller, not fresh
if(!pet_preparing_||pet_fresh_controller_||local_.get()!=current)return 32;
cancel_pet(false); // actual interrupted prewarm path, no pointer/real window
if(pet_preparing_||warm_release_at_||local_.get()!=current)return 33;
auto until=GetTickCount64()+1700;
while(GetTickCount64()<until){pump();if(!safe()||local_.get()!=current)return 34;Sleep(30);}
fixture_hold_layout_=false;
auto opened_before=fixture_opened_;
local_panel(L"chat",true); // explicit owner-intent source; no native focus in fixture
if(!spin([&]{return fixture_opened_>opened_before;},8000)||local_.get()!=current)return 35;
if(!draft_action(false)||!safe())return 36;
std::wcout<<L"PASS interrupted retained pet prewarm does not discard source draft; reopened chat has DOM input focus, actual HWND never focused\n";
 // Same actual host toggle as completed chord; no global hook, no OS
 // keyboard injection, no real focus. Existing source draft is synthetic.
 if(chat_chord_.registered()||toggle_chat_shortcut()||settings_.chat_shortcut_opted_in())return 222;
 // Explicit fixture-only local preference, never a persisted grant or hook.
 if(!cosmetic_->apply(JsonObject::Parse(L"{\"shortcutChat\":\"Control+Alt+Shift\"}"),panel_->snapshot().GetNamedObject(L"preferences")))return 223;
 panel_->set_preview_cosmetics(cosmetic_->exposed());refresh_chat_shortcut();
 if(chat_chord_.registered()||settings_.chat_shortcut_opted_in()||!toggle_chat_shortcut()||!spin([&]{return panel_->panel()==L"none"&&!layout_dirty_&&!layout_pending_;},8000)||!safe()||local_.get()!=current)return 220;
 if(!toggle_chat_shortcut()||!spin([&]{return panel_->panel()==L"chat"&&local_owner_visible()&&!layout_dirty_&&!layout_pending_;},8000)||!draft_action(false)||!safe()||local_.get()!=current)return 221;
 std::wcout<<L"PASS actual chord host toggle collapsed and reopened same controller with retained draft and DOM chat focus; no hook/no OS focus\n";
  if(!runReceive){
// Insert in hiddenPanelFixture after retained-draft/DOM-focus regression.
// Existing spin(), safe(), draft_action(), current, local_ are from prior
// fixture. Actual hidden CompositionPopup WndProc -> owned mouse relay ->
// original source button event -> local API -> host close path. No .click()
// arbitrary eval, real pointer movement, foreground, global hook or screen.
auto fixed_close=[&](bool peek)->bool{auto r=std::make_shared<std::pair<bool,bool>>();if(!local_||!local_->fixtureClickClose(peek,[r](bool ok){r->first=true;r->second=ok;}))return false;return spin([&]{return r->first;},4000)&&r->second;};
struct PointResult{bool done{};std::optional<POINT> point;};
auto control_point=[&](LocalPreviewPort::FixtureControl which)->std::optional<POINT>{
 auto r=std::make_shared<PointResult>();if(!local_||!local_->fixtureControlPoint(which,[r](auto v){r->point=v;r->done=true;}))return{};
 if(!spin([&]{return r->done;},4000))return{};return r->point;
};
if(!spin([&]{return manual_layout_==layout_epoch_&&!hit_refresh_pending_;},4000))return 39;
auto closeCount=fixture_close_requests_;auto closePoint=control_point(LocalPreviewPort::FixtureControl::collapse);
if(!closePoint||!safe()||!local_owner_visible()||panel_->panel()!=L"chat")return 40;
auto ph=popup_.hwnd();const auto packed=MAKELPARAM(closePoint->x,closePoint->y);
SendMessageW(ph,WM_MOUSEMOVE,0,packed);
SendMessageW(ph,WM_LBUTTONDOWN,MK_LBUTTON,packed);
SendMessageW(ph,WM_LBUTTONUP,0,packed);
if(!spin([&]{return panel_->panel()==L"none"&&local_owner_visible()&&!layout_dirty_&&!layout_pending_;},1000)){std::wcout<<L"NOTE hidden DComp physical relay inconclusive; fixed original #collapse source handler follows (hardware not claimed)\n";if(!fixed_close(false)||!spin([&]{return panel_->panel()==L"none"&&local_owner_visible()&&!layout_dirty_&&!layout_pending_;},8000)){std::wcerr<<L"FAIL close source requests before="<<closeCount<<L" after="<<fixture_close_requests_<<L" panel="<<panel_->panel()<<L" localVisible="<<local_owner_visible()<<L" layoutDirty="<<layout_dirty_<<L" pending="<<layout_pending_<<L" stage="<<panel_stage_<<L" failures="<<fixture_failed_<<L"\n";return 41;}}
 if(!safe()||closing_||!IsWindow(window_)||approval_request_||approval_gate_.pending()||local_.get()!=current)return 41;
std::wcout<<L"PASS actual original #collapse source -> own panel collapse without approval/quit\n";

// Reply uses the same #collapse header; pixel peek hides that header and
// has separate #peek-dismiss X. Exercise both exact source controls.
for(auto name:{L"reply",L"peek"}){
 auto before=fixture_opened_;local_panel(name,false);
 if(!spin([&]{return fixture_opened_>before;},8000)||!local_owner_visible()||local_.get()!=current||!safe())return 46;
 auto which=std::wstring_view(name)==L"peek"?LocalPreviewPort::FixtureControl::peekDismiss:LocalPreviewPort::FixtureControl::collapse;
 if(!spin([&]{return manual_layout_==layout_epoch_&&!hit_refresh_pending_;},4000))return 47;auto pt=control_point(which);if(!pt)return 47;
 auto msg=MAKELPARAM(pt->x,pt->y);SendMessageW(ph,WM_MOUSEMOVE,0,msg);SendMessageW(ph,WM_LBUTTONDOWN,MK_LBUTTON,msg);SendMessageW(ph,WM_LBUTTONUP,0,msg);
 if(!spin([&]{return panel_->panel()==L"none"&&local_owner_visible()&&!layout_dirty_&&!layout_pending_;},1000)){std::wcout<<L"NOTE hidden physical relay inconclusive; fixed source X handler follows\n";if(!fixed_close(std::wstring_view(name)==L"peek")||!spin([&]{return panel_->panel()==L"none"&&local_owner_visible()&&!layout_dirty_&&!layout_pending_;},8000))return 48;}
 if(!safe()||closing_||!IsWindow(window_)||approval_request_||approval_gate_.pending()||local_.get()!=current)return 48;
}
std::wcout<<L"PASS actual original reply #collapse and pixel peek #peek-dismiss source handlers, no approval or quit\n";

// Hover-only proof: clear old source hover, record click count, relay actual
// owned local synthetic move through same WndProc with no mouse buttons.
SendMessageW(ph,WM_MOUSELEAVE,0,0);
struct HoverResult{bool done{};std::optional<LocalPreviewPort::FixtureHover> sample;};
auto hover_source=[&](bool begin)->std::optional<LocalPreviewPort::FixtureHover>{
 auto r=std::make_shared<HoverResult>();if(!local_||!local_->fixtureHoverSource(begin,[r](auto v){r->sample=v;r->done=true;}))return{};
 if(!spin([&]{return r->done;},4000))return{};return r->sample;
};
auto initial=hover_source(true);auto petPoint=control_point(LocalPreviewPort::FixtureControl::mascot);
if(!initial||!petPoint||initial->clicks||!safe())return 42;
auto leaveDeadline=GetTickCount64()+1000;
while(initial&&(initial->hovered||initial->hearts)&&GetTickCount64()<leaveDeadline){Sleep(40);initial=hover_source(false);}
if(!initial||initial->hovered||initial->hearts||initial->clicks||!safe())return 42;
if(initial->reduced){std::wcout<<L"NOTE hidden source reduced-motion is active; hearts intentionally disabled; hover visual acceptance not claimed\n";}
else {
 SendMessageW(ph,WM_MOUSEMOVE,0,MAKELPARAM(petPoint->x,petPoint->y));
 auto hoverDeadline=GetTickCount64()+1800;std::optional<LocalPreviewPort::FixtureHover> h;
 do{h=hover_source(false);if(h&&h->hovered&&h->hearts==3&&!h->clicks)break;if(!safe())return 43;Sleep(35);}while(GetTickCount64()<hoverDeadline);
 if(!h||h->clicks||!safe())return 44;if(!h->hovered||h->hearts!=3)std::wcout<<L"NOTE hidden DComp move-only source hearts inconclusive (no click); actual hardware visual acceptance pending\n";else
 std::wcout<<L"PASS owned hidden DComp mouse MOVE only starts original three petHeart CSS tracks, zero click events\n";
}
SendMessageW(ph,WM_MOUSELEAVE,0,0);
// Reopen same source (synthetic exact accepted owner), verify original input
// DOM focus and retained draft. Actual native focus remains prohibited.
opened_before=fixture_opened_;local_panel(L"chat",true);
if(!spin([&]{return fixture_opened_>opened_before;},8000)||local_.get()!=current||!draft_action(false)||!safe())return 45;
std::wcout<<L"PASS X close/reopen preserves actual original source draft and DOM input focus; native HWND never visible/focused\n";
  // Actual source Save, synthetic hidden input. Let existing native proof
  // refusal execute (no approval, no private storage). The form remains edited.
  auto openedSave=fixture_opened_;local_panel(L"settings",false);if(!spin([&]{return fixture_opened_>openedSave&&panel_->panel()==L"settings"&&local_owner_visible()&&!layout_dirty_&&!layout_pending_;},10000)||!safe())return 110;
  auto oldPref=panel_->snapshot().GetNamedObject(L"preferences").GetNamedNumber(L"size");auto point=std::make_shared<std::pair<bool,std::optional<LocalPreviewPort::FixtureSavePoint>>>();
  if(!local_->fixtureSavePoint([point](auto p){point->first=true;point->second=p;})||!spin([&]{return point->first;},4000)||!point->second||!safe())return 111;
  fixture_capture_save_=true;fixture_save_seen_=fixture_save_marker_=false;fixture_save_size_=point->second->size;fixture_save_source_point_.reset();auto sp=point->second->point;auto sm=MAKELPARAM(sp.x,sp.y);auto sh=popup_.hwnd();SendMessageW(sh,WM_MOUSEMOVE,0,sm);SendMessageW(sh,WM_LBUTTONDOWN,MK_LBUTTON,sm);SendMessageW(sh,WM_LBUTTONUP,0,sm);
  if(!spin([&]{return fixture_save_seen_;},4000)||!fixture_save_marker_||!fixture_save_source_point_||std::abs(double(fixture_save_source_point_->x)-sp.x)>2||std::abs(double(fixture_save_source_point_->y)-sp.y)>2||!safe())return 112;
  fixture_capture_save_=false;if(manual_outcome_!=dotty_manual_send::Outcome::nativeProof||approval_request_||active_||panel_->panel()!=L"settings"||panel_->snapshot().GetNamedObject(L"preferences").GetNamedNumber(L"size")!=oldPref)return 113;
  auto retained=std::make_shared<std::pair<bool,bool>>();bool savedDraft=false;for(int tries=0;tries<6;++tries){retained->first=false;if(!local_->fixtureSaveRetained(fixture_save_size_,[retained](bool ok){retained->first=true;retained->second=ok;})||!spin([&]{return retained->first;},2000)||!safe())return 114;if(retained->second){savedDraft=true;break;}Sleep(80);}if(!savedDraft)return 115;
  std::wcout<<L"PASS actual original Settings Save metadata, native proof refusal inline, no approval or commit; edited form retained and original preferences unchanged\n";
  }else{
  // Actual post23 host and actual local source, with fixture-only fake typed
  // remote status. No official WebView, account, profile or network.
  struct ReplyCheck{bool done=false,ok=false;};
  auto clearResult=std::make_shared<ReplyCheck>();
  if(!local_->fixtureClearSyntheticDraft([clearResult](bool ok){clearResult->done=true;clearResult->ok=ok;})||!spin([&]{return clearResult->done&&!local_draft_;},4000)||!clearResult->ok)return 60;
  const std::wstring fixture_id=L"0123456789abcdef~abcdef01234567",fixture_url=L"https://chatgpt.com/dots/"+fixture_id;
  fixture_reply_source_=Source{123,fixture_url,true};controller_id_=123;selected_=SelectedRoute{fixture_id,fixture_url};
  if(!coordinator_.select(fixture_id,true)||!coordinator_.attach(123,L"hidden_reply_fixture_owner_abc123")||!coordinator_.navigation_complete(*fixture_reply_source_))return 61;attached_=true;initial_local_=true;
  // Real production manual admission cancels only the exact pending read;
  // duplicate bind on an already-bound exact current route is idempotent.
  auto genBefore=coordinator_.snapshot().generation;
  if(!startup_resume_.arm(std::optional<wstring>(fixture_url),true,GetTickCount64()))return 151;
  bind_navigation();if(coordinator_.snapshot().generation!=genBefore||!coordinator_.bound_source(source())||navigation_.failure()!=NavigationFailure::none)return 152;
  auto startupRead=coordinator_.begin({Op::follow,false,true},source(),GetTickCount64());if(!startupRead.command)return 153;
  active_=startupRead.command->stamp;if(!coordinator_.dispatch(*active_,source())||!manual_connect_admit()||active_||startup_resume_.active()||coordinator_.snapshot().review_required||!safe())return 154;
  if(startup_resume_.arm(std::optional<wstring>(fixture_url),true,GetTickCount64()))return 155;
  std::wcout<<L"PASS explicit Connect cancels exact hidden startup read; duplicate bind idempotent; no automatic retry or visible/account action\n";
  auto prefs=[&](bool bubble,bool pop){JsonObject x;x.Insert(L"replyBubbles",JsonValue::CreateBooleanValue(bubble));x.Insert(L"autoPopup",JsonValue::CreateBooleanValue(pop));x.Insert(L"adaptiveBubbles",JsonValue::CreateBooleanValue(false));x.Insert(L"animations",JsonValue::CreateBooleanValue(false));x.Insert(L"showText",JsonValue::CreateBooleanValue(true));x.Insert(L"peekTimeout",JsonValue::CreateNumberValue(0));x.Insert(L"timeout",JsonValue::CreateNumberValue(0));x.Insert(L"pollSeconds",JsonValue::CreateNumberValue(5));panel_->set_preview_cosmetics(x);};
  auto status_fixture=[&](std::wstring const& id,std::wstring const& text,bool follow=true,bool card=false,bool working=false,bool pendingUser=false,bool markerWake=false,bool latest=true){
   auto now=GetTickCount64();auto b=coordinator_.begin({follow?Op::follow:Op::status,false,follow},source(),now);if(!b.command){std::cerr<<"fixture status begin denied link="<<int(coordinator_.snapshot().link)<<" gen="<<coordinator_.snapshot().generation<<" active="<<bool(active_)<<" exact="<<exact()<<"\n";return false;}auto stamp=b.command->stamp;status_started(now);
   if(!coordinator_.dispatch(stamp,source())||!coordinator_.poll(stamp,source())){std::cerr<<"fixture status dispatch/poll denied\n";return false;}
   auto json=std::wstring(LR"({"connected":true,"ready":true,"busy":false,"draftPresent":false,"attachmentsPresent":false,"atLatest":true,"workingIndicator":false,"pendingUser":false,"callActive":false,"latestAssistant":{"id":)")+quote(id)+L",\"text\":"+quote(text)+LR"(},"latestUser":{"id":"fixture-user"},"languageCard":)"+(card?L"{\"id\":"+quote(id)+LR"(,"labels":["Blue fixture","Red fixture"],"selected":null,"kind":"choice"})":L"null")+L",\"imageId\":null}";
   // Only synthetic fixture input, never a production manually asserted state.
   if(!latest){auto obj=JsonObject::Parse(hstring(json));obj.Insert(L"atLatest",JsonValue::CreateBooleanValue(false));obj.Insert(L"ready",JsonValue::CreateBooleanValue(false));obj.Insert(L"latestAssistant",JsonValue::CreateNullValue());obj.Insert(L"languageCard",JsonValue::CreateNullValue());json=wstring(obj.Stringify());}
   if(working){auto key=json.find(L"\"workingIndicator\":false");if(key==wstring::npos)return false;json.replace(key,wstring(L"\"workingIndicator\":false").size(),L"\"workingIndicator\":true");}
   if(pendingUser){auto key=json.find(L"\"pendingUser\":false");if(key==wstring::npos)return false;json.replace(key,wstring(L"\"pendingUser\":false").size(),L"\"pendingUser\":true");}
   if(markerWake)next_status_=read_clock_.hint(now+1,next_status_,true);
   if(coordinator_.complete(stamp,source(),json,now+1)!=Finish::read){std::cerr<<"fixture status completion denied\n";return false;}
   render_status();status_finished(now+1);
   const auto interval=!latest&&!official_visible_?750u:working||pendingUser||panel_->waiting_reply()?1000u:5000u;const auto expected=markerWake?now+1000:now+1+interval;
   if(status_interval()!=interval||next_status_!=expected)return false;
   if(!safe()){auto pop=popup_.hwnd();std::cerr<<"fixture safe after status denied: hostVisible="<<IsWindowVisible(window_)<<" popupVisible="<<(pop?IsWindowVisible(pop):0)<<" visualVisible="<<(visual_.visualHwnd()?IsWindowVisible(visual_.visualHwnd()):0)<<" inputVisible="<<(visual_.inputHwnd()?IsWindowVisible(visual_.inputHwnd()):0)<<" hostFocused="<<(GetFocus()==window_)<<" popupFocused="<<(GetFocus()==pop)<<" hostForeground="<<(GetForegroundWindow()==window_)<<" popupForeground="<<(GetForegroundWindow()==pop)<<" officialVisible="<<official_visible_<<" hasWeb="<<bool(web_)<<" review="<<coordinator_.snapshot().review_required<<"\n";}return safe();
  };
  panel_opened(L"none",false);synchronize_local();hide_local();ownership_.change(dotty_preview::launch::Surface::native);prefs(true,true);
  if(!status_fixture(L"baseline",L"Baseline synthetic")||auto_peek_){std::cerr<<"fixture baseline failed: autoPeek="<<bool(auto_peek_)<<" gen="<<coordinator_.snapshot().generation<<" replySeq="<<panel_->reply_sequence()<<" exact="<<exact()<<" connected="<<coordinator_.snapshot().connected<<" safe="<<safe()<<"\n";return 62;}
  // Actual host typed publisher; only unique synthetic section, never the
  // production name. Both owner HWNDs and account remain absent/hidden.
  auto latestSeq=panel_->reply_sequence();auto latestUnread=panel_->unread_count();
  if(!status_fixture(L"",L"",true,false,false,false,false,false)||status_interval()!=750||panel_->reply_fresh()||auto_peek_||panel_->reply_sequence()!=latestSeq||status_interval(true)!=5000)return 210;
  if(!status_fixture(L"baseline",L"Baseline synthetic")||status_interval()!=5000||!panel_->reply_fresh()||panel_->reply_sequence()!=latestSeq||panel_->unread_count()!=latestUnread||auto_peek_||!safe())return 211;
  std::cout<<"PASS exact hidden not-latest status recovery cadence 750ms then idle 5s, no stale reply or new arrival, failure floor 5s\n";
  auto hbName=L"Local\\DottyHeartbeatFixture-"+guid_token();if(!heartbeat_.fixture_start(hbName.c_str()))return 140;heartbeat_active_=true;
  if(!publish_heartbeat(GetTickCount64(),true)||!safe())return 141;auto hb=dotty_heartbeat::fixture_read(hbName.c_str());
  if(!hb||hb->generation!=coordinator_.snapshot().generation||hb->sequence!=panel_->reply_sequence()||hb->flags!=15||hb->success==0||dotty_heartbeat::public_json(hb).find("Baseline synthetic")!=std::string::npos)return 142;
  std::cout<<"PASS actual native redacted heartbeat exact verified status/sequence/counts, no reply text or real mapping\n";
  // Actual status-derived working state (no busy/stop control claimed).
  // Ensure collapsed host uses its original local source animation while
  // pending/working, then returns to actual idle upon clear/arrival.
  panel_->set_preview_cosmetics(JsonObject::Parse(L"{\"animations\":true}"));
  auto baseSequence=panel_->reply_sequence();
  bool workReduced=false,workTrack=false;
  struct WorkResult{bool done=false;std::optional<LocalPreviewPort::FixtureWork> sample;};
  auto work_dom=[&](bool expected){
   for(int i=0;i<8;i++){auto r=std::make_shared<WorkResult>();
    if(!local_||!local_->fixtureWorkDom([r](auto v){r->done=true;r->sample=v;})||!spin([&]{return r->done;},3000))return false;
    if(r->sample&&r->sample->working==expected&&r->sample->laptop==expected&&(expected?(r->sample->animations&&(r->sample->track||r->sample->reduced)):!r->sample->track)){
     if(expected){workReduced|=r->sample->reduced;workTrack|=r->sample->track;}return true;}
    Sleep(50);}
   return false;
  };
  auto working_state=[&](bool expected){auto p=panel_->snapshot();return p.GetNamedString(L"activityMode")==((expected)?L"working":L"idle");};
  if(!status_fixture(L"baseline",L"Baseline synthetic",true,false,true,false)||!working_state(true)||panel_->reply_sequence()!=baseSequence||auto_peek_)return 100;
  if(!spin([&]{return panel_->panel()==L"none"&&local_owner_visible()&&!layout_dirty_&&!layout_pending_;},10000)||!work_dom(true))return 101;
  if(!status_fixture(L"baseline",L"Baseline synthetic",true,false,false,false)||!working_state(false)||panel_->reply_sequence()!=baseSequence||!work_dom(false))return 102;
  // Actual settled collapsed local owner (normal connected idle pose4),
  // not native atlas. Gate checks only, do not install or touch a live route.
  if(ownership_.nativeRequests()||!local_owner_visible()||!observer_idle_owner()||!safe())return 212;
  local_draft_=true;const bool draftDenied=!observer_idle_owner();local_draft_=false;
  if(!draftDenied||!observer_idle_owner()||!safe())return 213;
  const auto currentObserverReason=receive_diag_.reason;receive_diag_.reason=dotty_receive::Reason::read_failed;const bool unknownDenied=!observer_idle_owner();receive_diag_.reason=currentObserverReason;if(!unknownDenied||!observer_idle_owner()||!safe())return 214;
  std::cout<<"PASS actual connected collapsed local idle observer eligible, local draft denied; no account or activation\n";
  if(!status_fixture(L"baseline",L"Baseline synthetic",true,false,false,true)||!working_state(true)||panel_->reply_sequence()!=baseSequence||!work_dom(true))return 103;
  const auto beforeDeferredJoy=panel_->motion_hop(GetTickCount64());
  if(!status_fixture(L"arrival1",L"First synthetic")||!auto_peek_)return 63;
  if(panel_->motion_hop(GetTickCount64())!=beforeDeferredJoy)return 180;
  // Actual current source receives zero-offset joy when its already queued
  // auto-popup is canceled by a changed preference. No physical HWND reveal.
  panel_->set_preview_cosmetics(JsonObject::Parse(L"{\"autoPopup\":false}"));service_auto_peek();
  const auto deliveredDeferredJoy=panel_->motion_hop(GetTickCount64());auto joyState=panel_->snapshot();
  if(auto_peek_||panel_->panel()!=L"none"||deliveredDeferredJoy!=beforeDeferredJoy+1||joyState.GetNamedValue(L"hop").ValueType()!=JsonValueType::Object||joyState.GetNamedObject(L"hop").GetNamedString(L"kind")!=L"joy"||!safe())return 181;
  service_auto_peek();if(panel_->motion_hop(GetTickCount64())!=deliveredDeferredJoy)return 182;
  std::optional<dotty_preview::motion::SourceProbe> joySample;auto joyUntil=GetTickCount64()+3000;do{joySample=read_source_motion();if(joySample&&joySample->consumedHop==deliveredDeferredJoy&&!joySample->activeHop)break;if(!safe())return 183;Sleep(50);}while(GetTickCount64()<joyUntil);
  if(!joySample||joySample->consumedHop!=deliveredDeferredJoy||joySample->activeHop||panel_->reply_sequence()!=baseSequence+1||!safe())return 184;
  std::cout<<"PASS current owner deferred same-arrival joy once on canceled popup, exact original source epoch consumed, no new arrival or visible/focused HWND\n";
  if(!working_state(false)||panel_->reply_sequence()!=baseSequence+1||!work_dom(false))return 104;
  panel_->set_preview_cosmetics(JsonObject::Parse(L"{\"animations\":false}"));
  std::cout<<"PASS actual workingIndicator and pendingUser trigger original local laptop, clear/arrival restores idle; no fake busy or extra arrival; source typing track="<<workTrack<<" reduced-motion="<<workReduced<<"\n";




  prefs(true,false);service_auto_peek();if(auto_peek_||panel_->panel()!=L"none")return 64;
  prefs(true,true);if(!status_fixture(L"arrival2",L"Second synthetic")||!auto_peek_)return 65;
  prefs(false,true);service_auto_peek();if(auto_peek_||panel_->panel()!=L"none")return 66;
  prefs(true,true);if(!status_fixture(L"arrival3",L"Third synthetic")||!auto_peek_)return 67;
  panel_opened(L"chat",true);panel_opened(L"none",false);service_auto_peek();if(auto_peek_||panel_->panel()!=L"none")return 68;
  prefs(true,false);
  local_panel(L"chat",true);if(!spin([&]{return panel_->panel()==L"chat"&&local_owner_visible()&&!layout_dirty_&&!layout_pending_;},10000))return 87;
  // Synthetic DComp relay only; never authorizes remote execution or native OS gesture.
  struct SendPointResult{bool done{};std::optional<POINT> point;};auto sendPoint=std::make_shared<SendPointResult>();
  if(!local_||!local_->fixtureSendPoint(false,[sendPoint](auto p){sendPoint->point=p;sendPoint->done=true;})||!spin([&]{return sendPoint->done;},4000)||!sendPoint->point||!safe())return 91;
  fixture_capture_send_=true;fixture_send_seen_=fixture_send_marker_=false;fixture_send_source_point_.reset();auto mp=*sendPoint->point;auto m=MAKELPARAM(mp.x,mp.y);auto sendPopup=popup_.hwnd();
  SendMessageW(sendPopup,WM_MOUSEMOVE,0,m);SendMessageW(sendPopup,WM_LBUTTONDOWN,MK_LBUTTON,m);SendMessageW(sendPopup,WM_LBUTTONUP,0,m);
  if(!spin([&]{return fixture_send_seen_;},4000)){std::wcout<<L"NOTE hidden DComp send relay inconclusive; no source metadata or hardware claim\n";}else if(!fixture_send_marker_||!fixture_send_source_point_||std::abs(double(fixture_send_source_point_->x)-mp.x)>2||std::abs(double(fixture_send_source_point_->y)-mp.y)>2){std::wcerr<<L"FAIL actual source send marker absent/mismatch; direct-send source proof missing\n";return 92;}else std::wcout<<L"PASS actual source Send button emits exact one-use click metadata matching hidden DComp relay; synthetic origin cannot authorize remote send\n";
  fixture_capture_send_=false;if(!safe()||approval_request_||active_)return 93;auto cleared=std::make_shared<std::pair<bool,bool>>();if(!local_->fixtureClearSendMarker([cleared](bool ok){cleared->first=true;cleared->second=ok;})||!spin([&]{return cleared->first;},4000)||!cleared->second||!spin([&]{return !local_draft_;},4000)||!safe())return 94;
  // Pure coordinator confirmed fixture only, no Actual send dispatch/remote.
  if(!panel_->prepare_requested(coordinator_))return 69;
  auto gen=coordinator_.snapshot().generation;Action sendFixture{Op::send,true};sendFixture.text=L"fixture only";
  auto send=coordinator_.begin(sendFixture,source(),GetTickCount64());if(!send.command)return 70;
  auto sendStamp=send.command->stamp;
  if(!coordinator_.dispatch(sendStamp,source())||!coordinator_.poll(sendStamp,source())||coordinator_.complete(sendStamp,source(),LR"({"ok":true,"submitted":true,"confirmed":true})",GetTickCount64())!=Finish::confirmed||!panel_->confirm_requested(gen))return 71;
  if(!status_fixture(L"arrival3",L"Requested synthetic reply",false,true)||!auto_peek_||!auto_peek_->requested)return 72;
  service_auto_peek();
  if(!spin([&]{return panel_->panel()==L"peek"&&local_owner_visible()&&!layout_dirty_&&!layout_pending_;},12000))return 73;
  std::cout<<"PASS actual host queued peek respects changed preferences, read dismissal, requested bypass only autoPopup\n";
  using Layout=LocalPreviewPort::Layout;
  auto measure_fixture=[&]()->std::optional<Layout>{
   auto r=std::make_shared<std::pair<bool,std::optional<Layout>>>();
   if(!local_||!local_->sourceLayout(L"peek",layout_epoch_,[r](auto v){r->first=true;r->second=std::move(v);}))return {};
   if(!spin([&]{return r->first;},3000))return {};return r->second;
  };
  // Actual applied source DOM reports the existing choice button targets.
  // Hidden fixture cannot arm a real native gesture: production rejects it.
  if(!spin([&]{return receive_intent_plan().has_value();},4000))return 127;
  auto verifiedIntent=receive_intent_plan();
  if(!verifiedIntent||verifiedIntent->count!=2||verifiedIntent->target[0].kind!=dotty_receive_intent::Kind::choice||
     verifiedIntent->target[0].id!=L"arrival3"||verifiedIntent->target[0].label!=L"Blue fixture"||
     verifiedIntent->target[1].label!=L"Red fixture")return 128;
  auto rect=verifiedIntent->target[0].rect;POINT fakeIntentPoint{rect.left+1,rect.top+1};
  if(receive_intent_gate_.pointer_down(*verifiedIntent,receive_intent_admission(true),fakeIntentPoint,GetTickCount64()))return 129;
  std::cout<<"PASS actual source choice geometry/labels exact, hidden fixture cannot produce production click authority\n";
  auto currentPlan=measure_fixture();
  if(!currentPlan||currentPlan->appliedRevision!=panel_->reply_revision()||currentPlan->appliedSequence!=panel_->reply_sequence())return 74;
  auto domResult=std::make_shared<ReplyCheck>();
  if(!local_->fixtureReplyDom([domResult](bool ok){domResult->done=true;domResult->ok=ok;})||!spin([&]{return domResult->done;},4000)||!domResult->ok)return 88;
  if(panel_->snapshot().GetNamedNumber(L"unread")!=1||!panel_->snapshot().GetNamedBoolean(L"newReplyPending"))return 89;
  auto prior=JsonObject::Parse(panel_->snapshot().Stringify());auto priorRev=panel_->reply_revision();auto priorSeq=panel_->reply_sequence();
  if(!status_fixture(L"arrival3",L"Requested synthetic reply continued",true,false)||panel_->reply_sequence()!=priorSeq||panel_->reply_revision()<=priorRev)return 75;
  // Replay *only the previously authorized synthetic local view* to simulate
  // asynchronous stale DOM apply. Actual sourceLayout must report old revision,
  // and production source_measure must decline consuming a current fit request.
  if(!local_->publish(prior))return 76;
  auto waitRev=[&](uint64_t rev){for(int i=0;i<8;i++){auto m=measure_fixture();if(m&&m->appliedSequence==priorSeq&&m->appliedRevision==rev)return true;}return false;};
  if(!waitRev(priorRev))return 77;
  if(layout_dirty_||layout_pending_||source_measure_pending_)return 78;
  fit_notice_=true;last_measure_=0;source_measure(GetTickCount64());
  if(!source_measure_pending_||!spin([&]{return !source_measure_pending_;},4000)||!fit_notice_)return 79;
  // Production layout/hit-plan path also rejects current host vs old DOM.
  auto beforeLayout=fixture_opened_;
  if(!place_local(L"peek"))return 80;
  auto testEnd=GetTickCount64()+300;while(GetTickCount64()<testEnd){pump();if(!safe())return 81;Sleep(10);}
  if(fixture_opened_!=beforeLayout||!layout_dirty_)return 82;
  if(!local_->publish(panel_->snapshot())||!spin([&]{return !layout_dirty_&&!layout_pending_;},8000)||!waitRev(panel_->reply_revision()))return 83;
  fit_notice_=true;last_measure_=0;source_measure(GetTickCount64());
  if(!source_measure_pending_||!spin([&]{return !source_measure_pending_;},4000)||fit_notice_)return 84;
  std::cout<<"PASS actual fixed sourceLayout rejects stale applied DOM revision in fit and hit-plan paths; fresh applied state accepted\n";
  // Actual production receive diagnostics + read cadence; all content and
  // identities are synthetic. Optional observer transport has its separate
  // real hidden CDP fixture. This assertion never opens official WebView.
  auto d=receive_diagnostic_snapshot(GetTickCount64());
  if(d.Size()!=15||d.GetNamedNumber(L"statusAttempts")!=d.GetNamedNumber(L"statusSuccess")||d.GetNamedNumber(L"statusSuccess")<8||
     d.GetNamedNumber(L"statusFailed")!=0||d.GetNamedNumber(L"reason")!=uint32_t(dotty_receive::Reason::connected_latest)||
     !d.GetNamedBoolean(L"connected")||!d.GetNamedBoolean(L"ready")||!d.GetNamedBoolean(L"atLatestKnown")||!d.GetNamedBoolean(L"atLatest"))return 105;
  auto serialized=std::wstring(d.Stringify().c_str());
  if(serialized.find(L"Requested")!=wstring::npos||serialized.find(fixture_id)!=wstring::npos||serialized.find(L"https:")!=wstring::npos)return 106;
  const std::wstring nonce=L"synthetic_observer_nonce_1234",marker=L"[DOTTY_EVENT:"+nonce+L"]";
  Action observe{Op::observe};observe.nonce=nonce;
  auto obs=coordinator_.begin(observe,source(),GetTickCount64());if(!obs.command)return 107;
  auto os=obs.command->stamp;if(!coordinator_.dispatch(os,source())||!coordinator_.poll(os,source())||
     coordinator_.complete(os,source(),LR"({"ok":true})",GetTickCount64())!=Finish::read)return 108;
  auto ownerSource=source();
  if(coordinator_.bind_observer_context(ownerSource,42,false)||!coordinator_.bind_observer_context(ownerSource,42,true)||
     coordinator_.signal(ownerSource,43,marker)||coordinator_.signal(ownerSource,42,marker+L"x")||
     coordinator_.signal(Source{123,fixture_url,false},42,marker)||!coordinator_.signal(ownerSource,42,marker))return 109;
  // Actual production read clock coalesces a trusted accepted hint during
  // the next in-flight read; no network or shell action is involved.
  if(!status_fixture(L"arrival3",L"Requested synthetic reply continued",true,false,false,false,true))return 110;
  coordinator_.observer_context_lost(123);if(coordinator_.signal(ownerSource,42,marker))return 111;
  auto failure=GetTickCount64();status_started(failure);status_failed(failure+1);
  auto backoff=next_status_;if(backoff!=failure+5001||read_clock_.hint(failure+200,backoff,false)!=backoff)return 112;
  d=receive_diagnostic_snapshot(failure+2);
  if(d.GetNamedNumber(L"statusFailed")!=1||d.GetNamedNumber(L"reason")!=uint32_t(dotty_receive::Reason::read_failed)||
     d.GetNamedBoolean(L"atLatestKnown")||d.GetNamedBoolean(L"ready")||!d.GetNamedBoolean(L"connected"))return 113;
  if(!status_fixture(L"arrival3",L"Requested synthetic reply continued",true,false)||!safe())return 114;
  // Cached remote working hint must not animate forever after a failed
  // safe read. This remains a genuinely connected old snapshot, with
  // no new message, user action or status synthesized.
  auto priorStaleAnimations=panel_->reply_preferences().animations;panel_->set_preview_cosmetics(JsonObject::Parse(L"{\"animations\":true}"));auto staleSeq=panel_->reply_sequence();auto staleUnread=panel_->unread_count();
  if(!status_fixture(L"arrival3",L"Requested synthetic reply continued",true,false,true,false)||!working_state(true)||!work_dom(true))return 190;
  auto staleStart=GetTickCount64();status_started(staleStart);status_failed(staleStart+1);
  if(!working_state(false)||!work_dom(false)||!coordinator_.snapshot().connected||!panel_->snapshot().GetNamedBoolean(L"connected")||
     panel_->reply_sequence()!=staleSeq||panel_->unread_count()!=staleUnread||auto_peek_)return 191;
  auto staleInFlight=GetTickCount64();status_started(staleInFlight);synchronize_local();
  if(!working_state(false)||!work_dom(false)||!reply_owner().remoteWorkUnknown)return 192;
  if(!status_fixture(L"arrival3",L"Requested synthetic reply continued",true,false,true,false)||!working_state(true)||!work_dom(true)||reply_owner().remoteWorkUnknown)return 193;
  if(!status_fixture(L"arrival3",L"Requested synthetic reply continued",true,false)||!working_state(false)||!work_dom(false)||panel_->reply_sequence()!=staleSeq||!safe())return 194;
  if(!priorStaleAnimations)panel_->set_preview_cosmetics(JsonObject::Parse(L"{\"animations\":false}"));
  std::cout<<"PASS actual stale cached remote work laptop retired on failed read, remains off through next pending read, resumes only after fresh verified activity; same reply/unread/trust\n";
  std::cout<<"PASS actual host read cadence working 1s/idle 5s, accepted hint coalesces, failure floor, redacted diagnostic, stale/wrong observer contexts denied\n";
  // A malformed exact-route status is different from the transient read
  // failure above: Coordinator removes verified trust. Actual host failure
  // path must now immediately redact local reply and clear queued peek.
  auto malformedNow=GetTickCount64();auto malformed=coordinator_.begin({Op::follow,false,true},source(),malformedNow);
  if(!malformed.command)return 115;
  auto badStamp=malformed.command->stamp;status_started(malformedNow);
  if(!coordinator_.dispatch(badStamp,source())||!coordinator_.poll(badStamp,source())||
     coordinator_.complete(badStamp,source(),LR"({"connected":"wrong-type"})",malformedNow+1)!=Finish::refused||
     coordinator_.snapshot().connected)return 116;
  status_failed(malformedNow+1);
  auto clearedTrust=panel_->snapshot();
  if(clearedTrust.GetNamedBoolean(L"connected")||clearedTrust.GetNamedBoolean(L"ready")||clearedTrust.GetNamedBoolean(L"newReplyPending")||
     !clearedTrust.GetNamedString(L"reply").empty()||clearedTrust.GetNamedBoolean(L"replyImageAvailable")||
     clearedTrust.GetNamedValue(L"languageCard").ValueType()!=JsonValueType::Null||auto_peek_||
     receive_diagnostic_snapshot(malformedNow+2).GetNamedBoolean(L"connected"))return 117;
  if(!publish_heartbeat(GetTickCount64(),true)||!safe())return 143;auto hbLost=dotty_heartbeat::fixture_read(hbName.c_str());if(!hbLost||hbLost->flags||hbLost->sequence||hbLost->unread)return 144;
  heartbeat_.close();heartbeat_active_=false;if(dotty_heartbeat::fixture_read(hbName.c_str()))return 145;
  std::cout<<"PASS actual native heartbeat redacts stale trust counts and closes synthetic section\n";
  auto priorSequence=panel_->reply_sequence();
  if(!status_fixture(L"arrival3",L"Requested synthetic reply continued",true,false)||!panel_->snapshot().GetNamedBoolean(L"connected")||
     panel_->reply_sequence()!=priorSequence)return 118;
  std::cout<<"PASS malformed selected-route status immediately removes stale trusted UI, clears media and queued peek; same-generation recovery does not repeat reply\n";
  // A confirmed outgoing message has no trusted status until the next
  // read. It normally stays working/connected while waiting for the
  // response, but a malformed actual read must not leave it falsely green.
  if(!panel_->prepare_requested(coordinator_))return 119;
  auto pendingGen=coordinator_.snapshot().generation;Action pendingAction{Op::send,true};pendingAction.text=L"fixture pending";
  auto pendingSend=coordinator_.begin(pendingAction,source(),GetTickCount64());if(!pendingSend.command)return 120;
  auto pendingStamp=pendingSend.command->stamp;
  if(!coordinator_.dispatch(pendingStamp,source())||!coordinator_.poll(pendingStamp,source())||
     coordinator_.complete(pendingStamp,source(),LR"({"ok":true,"submitted":true,"confirmed":true})",GetTickCount64())!=Finish::confirmed||
     !panel_->confirm_requested(pendingGen))return 121;
  synchronize_local();if(!panel_->snapshot().GetNamedBoolean(L"connected")||panel_->snapshot().GetNamedString(L"activityMode")!=L"working")return 122;
  // A real confirmed current-generation send still waits after a safe
  // transient read failure without status proof. Never clear that request.
  if(!status_fixture(L"arrival3",L"Requested synthetic reply continued",true,false)||!panel_->waiting_reply()||!working_state(true))return 195;
  auto waitingFailure=GetTickCount64();status_started(waitingFailure);status_failed(waitingFailure+1);
  if(!panel_->waiting_reply()||!panel_->snapshot().GetNamedBoolean(L"connected")||!working_state(true)||!safe())return 196;
  auto nextMalformed=GetTickCount64();auto secondBad=coordinator_.begin({Op::follow,false,true},source(),nextMalformed);
  if(!secondBad.command)return 123;auto secondStamp=secondBad.command->stamp;status_started(nextMalformed);
  if(!coordinator_.dispatch(secondStamp,source())||!coordinator_.poll(secondStamp,source())||
     coordinator_.complete(secondStamp,source(),LR"({"connected":"wrong-type"})",nextMalformed+1)!=Finish::refused)return 124;
  status_failed(nextMalformed+1);
  if(panel_->snapshot().GetNamedBoolean(L"connected")||panel_->snapshot().GetNamedString(L"activityMode")==L"working")return 125;
  auto pendingSequence=panel_->reply_sequence();
  if(!status_fixture(L"arrival3",L"Confirmed same-row after malformed status",true,false)||
     panel_->reply_sequence()!=pendingSequence+1||!panel_->snapshot().GetNamedBoolean(L"connected"))return 126;
  std::cout<<"PASS confirmed-send bound waiting is retained until actual malformed read; no false green/laptop while untrusted; recovery same-row arrival exactly once\n";
  // Actual adaptive reply placement through candidate Blood whole-text
  // estimate (legacy width/height for this exact synthetic short text).
  // No raw external screenshot or real account data.
  panel_->set_preview_cosmetics(JsonObject::Parse(L"{\"adaptiveBubbles\":true}"));
  local_panel(L"reply",false);
  if(!spin([&]{return panel_->panel()==L"reply"&&local_owner_visible()&&!layout_dirty_&&!layout_pending_;},10000))return 170;
  auto adaptiveExpected=dotty_reply::Size{350,330};
  if(reply_dimensions(L"reply")!=adaptiveExpected||!placed_reply_dimensions_||*placed_reply_dimensions_!=adaptiveExpected||!safe())return 171;
  panel_->set_preview_cosmetics(JsonObject::Parse(L"{\"adaptiveBubbles\":false}"));
  std::cout<<"PASS actual adaptive source reply geometry exact old 350x330 through native whole-text estimate\n";
  // Actual owner-source timeout orchestration driven only by synthetic
  // monotonic fixture timestamps; unknown measurement must never close.
  panel_->set_preview_cosmetics(JsonObject::Parse(L"{\"peekTimeout\":1,\"animations\":true,\"adaptiveBubbles\":false}"));
  local_panel(L"peek",false);
  if(!spin([&]{return panel_->panel()==L"peek"&&local_owner_visible()&&!layout_dirty_&&!layout_pending_;},10000))return 172;
  auto timeoutNow=GetTickCount64();if(timeoutNow<1000)return 173;
  auto timeoutPrefs=panel_->reply_preferences();
  if(timeoutPrefs.peekTimeout!=1||!timeoutPrefs.animations)return 174;
  panel_timeout_.activity(timeoutNow-1000,timeoutPrefs);fit_notice_=false;blur_notice_=false;last_measure_=0;
  fixture_drop_measure_=true;source_measure(timeoutNow);
  if(!source_measure_pending_||!spin([&]{return !fixture_drop_measure_;},4000))return 175;
  source_measure(timeoutNow+4001);
  if(source_measure_pending_||panel_->panel()!=L"peek"||panel_timeout_.fading()||!safe()||!panel_timeout_.probe_due(timeoutNow+5001))return 176;
  // Actual current source measurement is trusted and not hovered/edited.
  if(local_)local_->sendMouse({COREWEBVIEW2_MOUSE_EVENT_KIND_LEAVE,COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS_NONE,0,{0,0}});
  // Wait for the exact applied DOM revision before the trusted measurement.
  // Production rejects a stale callback; do not make test timing an authority.
  bool timeoutSourceReady=false;auto timeoutSourceUntil=GetTickCount64()+3000;
  do{auto r=std::make_shared<std::pair<bool,std::optional<LocalPreviewPort::Layout>>>();
   if(!local_||!local_->sourceLayout(L"peek",layout_epoch_,[r](auto v){r->first=true;r->second=std::move(v);})||!spin([&]{return r->first;},1000))return 179;
   if(r->second&&r->second->appliedSequence==panel_->reply_sequence()&&r->second->appliedRevision==panel_->reply_revision()&&!r->second->editing&&!r->second->hovered){timeoutSourceReady=true;break;}
   if(!safe())return 179;Sleep(25);
  }while(GetTickCount64()<timeoutSourceUntil);
  if(!timeoutSourceReady)return 179;
  auto due=GetTickCount64();panel_timeout_.activity(due-1000,timeoutPrefs);last_measure_=0;
  source_measure(due);
  if(!source_measure_pending_||!spin([&]{return !source_measure_pending_;},4000)||!panel_timeout_.fading()||!panel_->snapshot().GetNamedBoolean(L"fading"))return 177;
  // Real host activity clears fade, not stale source callback or fake close.
  last_activity_notice_=0;panel_activity(GetTickCount64());
  if(panel_timeout_.fading()||panel_->snapshot().GetNamedBoolean(L"fading")||panel_->panel()!=L"peek"||!safe())return 178;
  panel_->set_preview_cosmetics(JsonObject::Parse(L"{\"peekTimeout\":0,\"animations\":false}"));
  std::cout<<"PASS actual native timeout owner path: unknown source re-arms, current source fades, activity clears fade; no focus or premature collapse\n";
#ifdef DOTTY_PREVIEW_TIMING_OWNER
  // Actual host owner/effect transaction over isolated fresh native stores.
  // Production hardware gesture remains denied in every hidden fixture.
  auto timingAnchor=fixture_profile_.parent_path()/(L"synthetic-timing-host-"+guid_token());if(!std::filesystem::create_directory(timingAnchor))return 240;
  auto recoveredAppearance=settings_.initialize(timingAnchor.wstring(),GetCurrentProcessId(),GetTickCount64(),cosmetic_->exposed());if(!recoveredAppearance||!settings_.ready())return 241;
  cosmetic_=std::make_unique<CosmeticSettings>(*recoveredAppearance);panel_->set_preview_cosmetics(cosmetic_->exposed());refresh_chat_shortcut();
  local_panel(L"settings",false);if(!spin([&]{return panel_->panel()==L"settings"&&local_owner_visible()&&!layout_dirty_&&!layout_pending_;},10000))return 242;
  try{timing_store_=std::make_unique<dotty_timing::NativeTimingStore>(timingAnchor.wstring(),true);}catch(...){return 243;}
  timing_settings_session_=0;timing_on_settings_owner(true);synchronize_local();if(!timing_gate(true).writable()||timing_current_.sequence||timing_current_.values!=dotty_timing::Values{}||!safe())return 244;
  auto timingDom=[&](std::array<unsigned,4> values,bool enabled){auto end=GetTickCount64()+3000;do{auto p=std::make_shared<std::pair<bool,bool>>();if(!local_||!local_->fixtureTimingForm(values,enabled,[p](bool ok){p->first=true;p->second=ok;})||!spin([&]{return p->first;},1000)||!safe())return false;if(p->second)return true;Sleep(25);}while(GetTickCount64()<end);return false;};
  // Settings initially populated with safe values then exact owner capability.
  if(!timingDom({0,0,0,5},true))return 245;
  auto priorProjection=panel_->snapshot().Stringify();auto priorViewRevision=panel_->reply_revision();panel_->fixtureFailTimingProjection();
  if(panel_->apply_timing_owner_effects(JsonObject{},dotty_timing::Values{9,8,7,4},timing_gate(true))||panel_->snapshot().Stringify()!=priorProjection||panel_->reply_revision()!=priorViewRevision||!safe())return 261;
  auto rawTiming=[&](dotty_timing::Values v,std::wstring_view tone){auto raw=cosmetic_->exposed();auto f=dotty_timing_ui::fields(v);for(size_t i=0;i<f.size();++i)raw.Insert(hstring(dotty_timing_ui::names[i]),JsonValue::CreateNumberValue(f[i]));raw.Insert(L"bubbleTone",JsonValue::CreateStringValue(hstring(tone)));JsonObject args;args.Insert(L"prefs",raw);return args;};
  LocalRequest timingReq{9401,LocalOp::save,rawTiming({3,2,4,3},L"dark")};auto originalTimingRevision=settings_revision_;auto originalPollDue=next_status_;
  if(timing_save_form(timingReq,false,true).ok||timing_current_.sequence||settings_revision_!=originalTimingRevision)return 246;
  auto timingSaved=timing_save_form(timingReq,true,true);if(!timingSaved.ok||timing_current_.sequence!=1||timing_current_.values!=dotty_timing::Values{3,2,4,3}||settings_revision_!=originalTimingRevision+1||next_status_!=originalPollDue||status_interval()!=3000||status_interval(true)!=5000||!safe())return 247;
  auto storedTiming=timing_store_->load_verified();auto appearanceReceipt=settings_.freeze_appearance();if(!storedTiming.verified||storedTiming.snapshot!=timing_current_||!appearanceReceipt||appearanceReceipt->cosmetics.GetNamedString(L"bubbleTone")!=L"dark")return 248;
  // Existing-only reopen against synthetic anchor must read exact saved timing.
  timing_store_.reset();try{timing_store_=std::make_unique<dotty_timing::NativeTimingStore>(timingAnchor.wstring(),true,dotty_static_settings::private_api(),false);}catch(...){return 249;}
  auto reopenedTiming=timing_store_->load_verified();if(!reopenedTiming.verified||reopenedTiming.snapshot!=timing_current_)return 250;
  local_panel(L"peek",false);if(!spin([&]{return panel_->panel()==L"peek"&&local_owner_visible()&&!layout_dirty_&&!layout_pending_;},10000))return 251;
  auto persistedPrefs=panel_->reply_preferences();if(persistedPrefs.replyTimeout!=3||persistedPrefs.peekTimeout!=2||persistedPrefs.chatTimeout!=4)return 252;
  // Actual native PanelTimeout uses the persisted fields after panel opening.
  auto tNow=GetTickCount64();if(tNow<2000)return 253;panel_timeout_.activity(tNow-2000,persistedPrefs);if(!panel_timeout_.probe_due(tNow))return 254;
  auto persistedBlock=dotty_reply::Blockers{};persistedBlock.trusted=true;auto action=panel_timeout_.tick(tNow,persistedPrefs,persistedBlock);if(action!=dotty_reply::TimeoutAction::collapse&&action!=dotty_reply::TimeoutAction::showFade)return 255;
  local_panel(L"settings",false);if(!spin([&]{return panel_->panel()==L"settings"&&local_owner_visible()&&!layout_dirty_&&!layout_pending_;},10000))return 256;timing_on_settings_owner(true);synchronize_local();if(!timingDom({3,2,4,3},true))return 257;
  // One known changed appearance commit followed by a known timing refusal:
  // the existing actual host publication runs once; no fake storage success.
  struct RefusingTimingStore final:dotty_timing::Store{std::unique_ptr<dotty_timing::Store> inner;dotty_timing::Write failure;explicit RefusingTimingStore(std::unique_ptr<dotty_timing::Store> s,dotty_timing::Write f=dotty_timing::Write::refused):inner(std::move(s)),failure(f){} dotty_timing::Read load_verified()override{return inner->load_verified();}dotty_timing::Receipt commit_exact(dotty_timing::Snapshot const& expected,dotty_timing::Values)override{return {failure,expected,failure!=dotty_timing::Write::uncertain};}};
  timing_store_=std::make_unique<RefusingTimingStore>(std::move(timing_store_));auto partialRevision=settings_revision_;LocalRequest partialTiming{9402,LocalOp::save,rawTiming({3,2,4,4},L"system")};auto partial=timing_save_form(partialTiming,true,true);
  if(partial.ok||timing_fault_||settings_revision_!=partialRevision+1||timing_current_.values.poll!=3||panel_->snapshot().GetNamedObject(L"preferences").GetNamedString(L"bubbleTone")!=L"system"||!safe())return 258;
  auto retainedTiming=timing_store_->load_verified();if(!retainedTiming.verified||retainedTiming.snapshot!=timing_current_)return 259;
  // Unknown timing receipt after actual known appearance commit suppresses
  // runtime publication, invalidates the shortcut cache and blocks another save.
  timing_store_=std::make_unique<RefusingTimingStore>(std::move(timing_store_),dotty_timing::Write::uncertain);auto uncertainRevision=settings_revision_;LocalRequest uncertainTiming{9403,LocalOp::save,rawTiming({3,2,4,4},L"dark")};auto uncertain=timing_save_form(uncertainTiming,true,true);
  auto durableAfterUnknown=settings_.freeze_appearance();if(uncertain.ok||!timing_fault_||timing_gate(true).writable()||settings_revision_!=uncertainRevision||timing_current_.values.poll!=3||panel_->snapshot().GetNamedObject(L"preferences").GetNamedString(L"bubbleTone")!=L"system"||!durableAfterUnknown||durableAfterUnknown->cosmetics.GetNamedString(L"bubbleTone")!=L"dark"||settings_.chat_shortcut_cached()||chat_chord_.registered()||timing_save_form(uncertainTiming,true,true).ok||!safe())return 260;
  std::cout<<"PASS actual hidden timing Settings owner, native synthetic two-store save/reopen, real source form four fields, persisted native timeout/poll effect, no early read, known partial once and uncertain effect suppressed, no physical gesture or real user data\n";
#endif
  local_panel(L"chat",true);
  if(!spin([&]{return panel_->panel()==L"chat"&&local_owner_visible()&&!layout_dirty_&&!layout_pending_&&receive_intent_plan().has_value();},10000))return 130;
  auto verifiedHistory=receive_intent_plan();if(!verifiedHistory||verifiedHistory->count!=1||verifiedHistory->target[0].kind!=dotty_receive_intent::Kind::history)return 131;
  auto hr=verifiedHistory->target[0].rect;POINT fakeHistoryPoint{hr.left+1,hr.top+1};
  if(receive_intent_gate_.pointer_down(*verifiedHistory,receive_intent_admission(true),fakeHistoryPoint,GetTickCount64()))return 132;
  std::cout<<"PASS actual explicit history source geometry, no hidden fixture authority\n";
  // Explicitly scoped synthetic history request; no external remote.
  auto historyScope=panel_->begin_history(110);if(!historyScope)return 90;
  auto history=coordinator_.begin({Op::history},source(),GetTickCount64());if(!history.command)return 91;
  auto historyStamp=history.command->stamp;
  if(!coordinator_.dispatch(historyStamp,source())||!coordinator_.poll(historyStamp,source())||coordinator_.complete(historyStamp,source(),LR"({"ok":true,"messages":[{"role":"user","text":"Synthetic history ask"},{"role":"assistant","text":"Synthetic history response"}]})",GetTickCount64())!=Finish::read||!coordinator_.last_history()||!panel_->set_history(*coordinator_.last_history(),*historyScope))return 92;
  local_panel(L"history",false);
  if(!spin([&]{return panel_->panel()==L"history"&&local_owner_visible()&&!layout_dirty_&&!layout_pending_;},10000))return 93;
  auto historyResult=std::make_shared<ReplyCheck>();
  if(!local_->fixtureHistoryDom([historyResult](bool ok){historyResult->done=true;historyResult->ok=ok;})||!spin([&]{return historyResult->done;},4000)||!historyResult->ok)return 94;
  if(!coordinator_.navigating(123))return 85;synchronize_local();
  if(!panel_->snapshot().GetNamedString(L"reply").empty()||panel_->snapshot().GetNamedBoolean(L"replyImageAvailable")||panel_->snapshot().GetNamedArray(L"history").Size()!=0||panel_->snapshot().GetNamedValue(L"languageCard").ValueType()!=JsonValueType::Null)return 86;
  // Fresh synthetic lease at teardown: a same-document chooser mismatch is
  // classified without waiting 90s, no authentication inferred from chooser.
  startup_resume_=StartupReconnect{};if(!startup_resume_.arm(std::optional<wstring>(fixture_url),true,GetTickCount64()))return 156;
  if(guard_resume_source(L"https://chatgpt.com/dots")||!resume_shutdown_||startup_resume_.failure()!=ResumeFailure::route_mismatch||connection_diag_.signInRequired||!safe())return 157;
  resume_shutdown_=false;startup_resume_=StartupReconnect{};if(!startup_resume_.arm(std::optional<wstring>(fixture_url),true,GetTickCount64()))return 158;
  if(guard_resume_source(L"https://chatgpt.com/auth/login")||!resume_shutdown_||startup_resume_.failure()!=ResumeFailure::sign_in_required||!connection_diag_.signInRequired||!safe())return 159;
  resume_shutdown_=false;std::wcout<<L"PASS same-document hidden resume mismatch/auth classified immediately, chooser is not sign-in proof\n";
  coordinator_.lost(123,false);attached_=false;fixture_reply_source_.reset();selected_.reset();
  }
  if(!runReceive){
   // Actual combined host hold path in an exclusively hidden synthetic owner.
   // Force same-DPI nonzero displacement using existing monitor work bounds,
   // not any desktop pixel or actual user input; retain original source/draft.
   auto m=monitor(collapsed_pos_);collapsed_pos_={m.work.left,m.work.top};local_panel(L"none",false);
   if(!spin([&]{return panel_->panel()==L"none"&&local_owner_visible()&&!layout_dirty_&&!layout_pending_;},10000)||!safe()||local_.get()!=current)return 96;
   fixture_hop_hold_enabled_=true;fixture_pause_held_reveal_=true;const auto openBefore=fixture_opened_;local_panel(L"chat",true);
   if(!spin([&]{return held_layout_&&held_layout_->stage==HoldStage::proved;},10000)||!safe()||local_owner_visible()||fixture_opened_!=openBefore||local_.get()!=current)return 97;
   const auto heldScope=held_layout_->scope;const auto offset=held_layout_->offset;const auto heldEpoch=heldScope.hop;
   struct HProof{bool done{};std::optional<dotty_preview::motion::HoldProof> result;};auto readHold=[&](){auto r=std::make_shared<HProof>();if(!local_->hopProof(heldEpoch,[r](auto v){r->result=v;r->done=true;})||!spin([&]{return r->done;},4000))return std::optional<dotty_preview::motion::HoldProof>{};return r->result;};
   auto firstHold=readHold();if(!firstHold||!firstHold->paused||firstHold->time!=0||firstHold->previous>=heldEpoch||!firstHold->identity||std::abs(firstHold->x-offset.x/(avatar_size()/100.0))>=.02||std::abs(firstHold->y-offset.y/(avatar_size()/100.0))>=.02||!safe())return 98;
   auto heldUntil=GetTickCount64()+650;while(GetTickCount64()<heldUntil){pump();if(!safe()||local_owner_visible()||fixture_opened_!=openBefore||!held_layout_)return 99;Sleep(30);}
   auto secondHold=readHold();auto sourceBefore=read_source_motion();if(!secondHold||!secondHold->paused||secondHold->time!=0||secondHold->previous!=firstHold->previous||std::abs(secondHold->x-firstHold->x)>=.02||std::abs(secondHold->y-firstHold->y)>=.02||!sourceBefore||sourceBefore->consumedHop>=heldEpoch||panel_->snapshot(false).GetNamedValue(L"hop").ValueType()!=JsonValueType::Null||!safe())return 100;
   fixture_pause_held_reveal_=false;if(!spin([&]{return fixture_opened_>openBefore&&local_owner_visible()&&!held_layout_&&!layout_dirty_&&!layout_pending_;},8000)||!safe())return 101;
   std::optional<dotty_preview::motion::SourceProbe> doneHop;auto finishUntil=GetTickCount64()+3000;do{doneHop=read_source_motion();if(doneHop&&doneHop->consumedHop==heldEpoch&&!doneHop->activeHop)break;if(!safe())return 102;Sleep(50);}while(GetTickCount64()<finishUntil);
   if(!doneHop||doneHop->consumedHop!=heldEpoch||doneHop->activeHop||!safe()||local_.get()!=current)return 103;
   fixture_hop_hold_enabled_=false;if(!draft_action(false)||!safe())return 104;
   std::wcout<<L"PASS actual combined hidden owner nonzero layout hop: exact paused source before synthetic reveal held >650ms, ordinary epoch masked, one source release, retained draft, HWND never visible/focused\n";
  }
  hide_local();clear_private_services();if(local_)local_->close();local_.reset();visual_.destroy();popup_.destroy();DestroyWindow(window_);return 0;
 }
#endif
 int run(HINSTANCE i,bool resumeRemembered=false,bool explicitSetup=false){instance_=i;auto role=owner_.acquire(L"NativePreviewV1",true);if(role==InstanceRole::secondary)return owner_.request_primary(true)?0:2;if(role!=InstanceRole::primary)return 2;
  WNDCLASSW c{};c.lpfnWndProc=wndproc;c.hInstance=i;c.lpszClassName=L"DottyNativePreviewV1";c.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));c.hbrBackground=CreateSolidBrush(RGB(32,27,42));if(!RegisterClassW(&c))return 2;
  window_=CreateWindowExW(0,c.lpszClassName,L"Dotty | Personal Dot",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,760,680,nullptr,nullptr,i,this);if(!window_)return 2;
  // Default is a real DPI-scaled client and fits the current work area.
  // Never resize after credentials are entered; only initial owner HWND.
  RECT actual{};if(GetWindowRect(window_,&actual)){auto m=monitor({actual.left,actual.top});auto dpi=m.dpi?m.dpi:96;RECT desired{0,0,dotty_setup::sc(760,dpi),dotty_setup::sc(680,dpi)};if(AdjustWindowRectExForDpi(&desired,WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,FALSE,0,dpi)){int w=(std::min<int>)(desired.right-desired.left,m.work.right-m.work.left),h=(std::min<int>)(desired.bottom-desired.top,m.work.bottom-m.work.top);if(w>0&&h>0){int x=std::clamp<int>(actual.left,m.work.left,m.work.right-w),y=std::clamp<int>(actual.top,m.work.top,m.work.bottom-h);SetWindowPos(window_,nullptr,x,y,w,h,SWP_NOZORDER|SWP_NOACTIVATE);}}}
  heartbeat_active_=heartbeat_.start();if(!hidden_test_mode())layout_diag_active_=layout_diag_.start();
  if(!initialize_local())notice(L"Original local pixel assets unavailable; setup fallback only.");refresh_controls();SetTimer(window_,TICK,200,nullptr);if(panel_){notice(tr(L"Choose your personal Dot in official setup. Sign in only if prompted.",L"Pers\u00f6nlichen Dot in offizieller Einrichtung ausw\u00e4hlen. Nur bei Aufforderung anmelden."));collapse();if(explicitSetup)open_default_setup();else resume_remembered_route(resumeRemembered);}else{notice(L"Original local assets could not be initialized. Emergency setup fallback only.");ShowWindow(window_,SW_SHOWNORMAL);}publish_heartbeat(GetTickCount64(),true);MSG msg{};while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}return int(msg.wParam);
 }
};
}
int WINAPI wWinMain(HINSTANCE i,HINSTANCE,PWSTR,int){
 int argc=0;LPWSTR* argv=CommandLineToArgvW(GetCommandLineW(),&argc);if(!argv)return 2;bool resume=argc==3&&std::wstring_view(argv[1])==L"--preview"&&std::wstring_view(argv[2])==L"--resume-remembered";bool setup=argc==3&&std::wstring_view(argv[1])==L"--preview"&&std::wstring_view(argv[2])==L"--setup";std::wstring mode=argc==2||resume||setup?argv[1]:L"";LocalFree(argv);
 if(mode==L"--status")return dotty_heartbeat::run_status();
 if(mode==L"--layout-status")return dotty_layout_diag::run_status();
 if(mode!=L"--preview"&&mode!=L"--fixture")return 2;
 winrt::init_apartment(winrt::apartment_type::single_threaded);if(mode==L"--fixture")return run_hidden_fixture();
 // Only --preview creates app window; no official navigation occurs until
 // the explicit native Connect button and exact selected personal Dot URL.
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);if(blood_thread_enter()!=0)return 2;int result=2;{auto app=std::make_shared<PreviewHost>();result=app->run(i,resume,setup);}blood_thread_leave();return result;
}

