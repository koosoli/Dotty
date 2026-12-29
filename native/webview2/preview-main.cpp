#define _WIN32_WINNT 0x0A00
#include "local-preview-port.hpp"
#include "preview_visual.hpp"
#include "runtime-core.h"
#include "preview-cosmetic.hpp"
#include "preview-placement.hpp"
#include "preview-policy.hpp"
#include "official-auth-popup.hpp"
#include <map>
#include <wrl.h>
#include <WebView2EnvironmentOptions.h>
#include <shlobj.h>
#include <shellapi.h>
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
constexpr UINT TICK=1;constexpr int ROUTE=100,CONNECT=101,OFFICIAL=102,REFRESH=103,DRAFT=104,SEND=105,REPLY=106,STATUS=107,LOCAL=108,REMEMBER=109,APPROVE_EDIT=110,APPROVE_YES=111,APPROVE_NO=112;
std::wstring guid_token(){GUID g{};if(FAILED(CoCreateGuid(&g)))return{};wchar_t text[40]{};if(!StringFromGUID2(g,text,40))return{};std::wstring r;for(wchar_t c:std::wstring_view(text))if(iswxdigit(c))r+=c;return r;}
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
 HINSTANCE instance_{};OwnerInstance owner_;Coordinator coordinator_;
 ComPtr<ICoreWebView2Environment> env_;ComPtr<ICoreWebView2Controller> controller_;ComPtr<ICoreWebView2> web_;
 std::optional<SelectedRoute> selected_;std::wstring initial_url_=L"https://chatgpt.com/dots";std::optional<Stamp> active_;std::wstring submitted_;bool official_visible_=false,creating_=false,started_=false,polling_=false,closing_=false,attached_=false,auth_setup_=false;
 uint64_t next_status_=0,controller_id_=0;
 std::shared_ptr<LocalPreviewPort> local_;std::unique_ptr<PanelState> panel_;JsonObject presets_;PreviewVisualHost visual_;
 bool local_visible_=false,local_creating_=false,visual_ok_=false,initial_local_=false,confirming_=false;
 std::unique_ptr<CosmeticSettings> cosmetic_;ApprovalStripGate approval_gate_;std::optional<LocalRequest> approval_request_;Permit approval_permit_=Permit::none;uint64_t settings_revision_=1;std::optional<std::wstring> remembered_route_hint_;
 std::shared_ptr<dotty_official_permission::PermissionEvents> official_deny_;bool official_permission_fault_=false,official_nav_pending_=false;uint64_t official_deny_deadline_=0;std::filesystem::path official_udf_;std::shared_ptr<dotty_auth_popup::OfficialAuthPopup> auth_popup_;HWND auth_popup_hwnd_{};uint64_t auth_setup_epoch_=0,auth_setup_deadline_=0;
 dotty_preview::launch::Ownership ownership_;
 presentation::CompositionPopup popup_;uint64_t layout_epoch_=1,layout_deadline_=0;bool layout_dirty_=false,layout_pending_=false;
 RECT setup_bounds_{};LONG_PTR setup_style_=WS_OVERLAPPEDWINDOW,setup_ex_=0;bool have_setup_bounds_=false,local_draft_=false;
 std::map<std::wstring,dotty_preview::launch::Size> panel_overrides_;
 uint64_t focus_until_=0,local_open_deadline_=0;
 const wchar_t* panel_stage_=L"idle";bool reporting_failure_=false;
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
 bool hidden_fixture_=false;std::filesystem::path fixture_profile_;unsigned fixture_opened_=0,fixture_failed_=0;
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
 Source source()const{return {controller_id_,view_source(web_.Get()),true};}
 bool exact()const{return selected_&&web_&&attached_&&exact_route(view_source(web_.Get()),selected_->id);}
 const wchar_t* tr(const wchar_t* en,const wchar_t* de)const{return panel_&&panel_->locale()==L"de"?de:en;}
 void refresh_controls(){
  if(!window_)return;auto s=coordinator_.last_status();bool ready=exact()&&s&&s->connected&&s->ready&&s->call==Call::inactive&&!s->draft&&!s->attachments&&!coordinator_.snapshot().review_required&&!active_;
  EnableWindow(send_,ready);EnableWindow(refresh_,exact()&&!active_);EnableWindow(connect_,!creating_&&!active_&&!official_nav_pending_);EnableWindow(official_,bool(web_));EnableWindow(local_button_,bool(panel_));auto current=web_?selected_route(view_source(web_.Get())):std::nullopt;
  SetWindowTextW(connect_,current&&official_visible_?tr(L"Bind this Dot",L"Diesen Dot verbinden"):tr(L"Sign in / Connect",L"Anmelden / Verbinden"));SetWindowTextW(refresh_,tr(L"Check connection",L"Verbindung pr\u00fcfen"));SetWindowTextW(local_button_,tr(L"Back to Dotty",L"Zur\u00fcck zu Dotty"));SetWindowTextW(remember_,tr(L"Remember in session",L"F\u00fcr diese Sitzung merken"));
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
 void remember_setup(){if(window_&&ownership_.current==dotty_preview::launch::Surface::setup){have_setup_bounds_=GetWindowRect(window_,&setup_bounds_);setup_style_=GetWindowLongPtrW(window_,GWL_STYLE);setup_ex_=GetWindowLongPtrW(window_,GWL_EXSTYLE);}}
 void hide_local(){++layout_epoch_;layout_dirty_=layout_pending_=false;layout_deadline_=0;popup_.hide();if(local_){local_->show(false);local_->discard();}local_visible_=false;}
 void setup_surface(bool showOfficial=false){
  cancel_approval();visual_.hideAndRelease();hide_local();if(controller_)controller_->put_IsVisible(FALSE);official_visible_=false;
  ownership_.change(showOfficial&&controller_?dotty_preview::launch::Surface::official:dotty_preview::launch::Surface::setup);
  SetWindowLongPtrW(window_,GWL_STYLE,setup_style_);SetWindowLongPtrW(window_,GWL_EXSTYLE,setup_ex_);
  if(have_setup_bounds_)SetWindowPos(window_,HWND_NOTOPMOST,setup_bounds_.left,setup_bounds_.top,setup_bounds_.right-setup_bounds_.left,setup_bounds_.bottom-setup_bounds_.top,SWP_NOACTIVATE|SWP_FRAMECHANGED);
  native_controls(true);if(!hidden_test_mode())ShowWindow(window_,SW_SHOWNOACTIVATE);layout();
 }
 bool ensure_popup(){
  if(popup_.hwnd())return true;auto weak=weak_from_this();presentation::Hooks hooks;
  hooks.mouse=[weak](auto const& m){if(auto self=weak.lock();self&&self->ownership_.localRequests()&&self->local_)self->local_->sendMouse(m);};
  hooks.focus=[weak](){if(auto self=weak.lock();self&&self->ownership_.localRequests()&&self->local_)self->local_->focusIntent();};
  hooks.close=[weak](){if(auto self=weak.lock())PostMessageW(self->window_,WM_CLOSE,0,0);};
  hooks.wake=[weak](){if(auto self=weak.lock())PostMessageW(self->window_,LocalRequestWake,0,0);};
  hooks.bounds=[weak](RECT r){if(auto self=weak.lock();self&&self->local_)self->local_->bounds(r);};
  hooks.dpi=[weak](UINT){if(auto self=weak.lock();self&&self->ownership_.localWanted())PostMessageW(self->window_,WM_APP+0x452,0,0);};
  return popup_.create(instance_,std::move(hooks),hidden_test_mode());
 }
 bool place_local(std::wstring name){
  using namespace dotty_preview::launch;
  if(!panel_||!ensure_popup())return false;auto m=monitor(collapsed_pos_);auto a=base(avatar_size(),m.dpi);
  auto it=panel_overrides_.find(name);auto logical=logicalPanel(name,avatar_size(),it==panel_overrides_.end()?Size{}:it->second);
  if(logical.w<=0||logical.h<=0||!validWork(m.work))return false;
  Size client{scale(logical.w,m.dpi),scale(logical.h,m.dpi)};
  auto outer=outerAtAnchor({collapsed_pos_.x,collapsed_pos_.y},a,client,{0,0,0,0},m.work);
  if(outer.right<=outer.left||outer.bottom<=outer.top)return false;
  bool top=panel_->snapshot().GetNamedObject(L"preferences").GetNamedBoolean(name==L"none"?L"avatarTop":L"chatTop",true);
  if(!popup_.place({outer.left,outer.top,outer.right,outer.bottom},top))return false;
  RECT r{};GetClientRect(popup_.hwnd(),&r);if(local_)local_->bounds(r);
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
 void poll_layout(){
  if(!ownership_.localWanted()||closing_)return;
  if(local_creating_&&local_open_deadline_&&GetTickCount64()>=local_open_deadline_){panel_failure(L"local controller timeout");return;}
  if(!layout_dirty_||local_creating_)return;
  if(GetTickCount64()>layout_deadline_){panel_failure(L"local layout timeout");return;}
  if(layout_pending_||!local_||!local_->ready())return;panel_stage_=L"layout";
  auto epoch=layout_epoch_;auto name=std::wstring(panel_->panel());auto weak=weak_from_this();
  layout_pending_=true;
  if(!local_->sourceLayout(name,epoch,[weak,epoch,name](auto plan){if(auto self=weak.lock()){
   if(self->closing_||!self->ownership_.localWanted()||epoch!=self->layout_epoch_||!self->local_||!self->local_->ready())return;
   self->layout_pending_=false;
   if(!plan||!self->popup_.setHitPlan(plan->regions,plan->count,epoch))return; // retry until bounded deadline
   bool otherReleased=!self->visual_.presented()&&!self->official_visible_&&!self->approval_gate_.pending();
   bool already=IsWindowVisible(self->popup_.hwnd())!=FALSE;
   if(!already&&!otherReleased)return;
   self->local_->show(true);self->panel_stage_=L"present";
   bool presented=false;
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
   if(self->hidden_fixture_)presented=self->popup_.acceptHiddenFixture(name!=L"none",epoch,!self->visual_.presented()&&!self->official_visible_);else
#endif
   presented=self->popup_.present(name!=L"none",epoch,!self->visual_.presented()&&!self->official_visible_);
   if(!presented){self->local_->show(false);return;}
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
   if(self->hidden_fixture_)++self->fixture_opened_;
#endif
   self->layout_dirty_=false;self->ownership_.change(dotty_preview::launch::Surface::local);self->local_visible_=true;
   // An unsolicited reply does not acquire focus. Actual later pointer click
   // on the composition popup transfers native WebView keyboard focus.
   self->focus_until_=0;
  }}))layout_pending_=false;
 }
 void show_ready_local(){
  if(!local_||!local_->ready()||!ownership_.localWanted()||closing_)return;
  panel_->set_panel(pending_panel_);synchronize_local();native_controls(false);
  if(!place_local(pending_panel_)){panel_failure(L"local popup geometry");return;}
  // The composition controller may defer a viewport reallocation while its
  // controller visibility is false. Activate the controller, not its HWND;
  // the latter stays hidden until the exact source layout/ownership gate.
  if(!local_->prearm()){panel_failure(L"local composition prearm");return;}
  poll_layout();
 }
 bool exact_native_config(JsonObject const& state){
  using namespace dotty_preview::launch;auto p=state.GetNamedObject(L"preferences");
  NativeConfig c;
  c.pixel=p.GetNamedString(L"uiStyle")==L"pixel";c.sourceName=p.GetNamedString(L"name")==L"Dotty";c.sourceLanguage=p.GetNamedString(L"language")==L"en";
  c.controlsExact=p.GetNamedBoolean(L"showWrite")&&p.GetNamedBoolean(L"showVoice")&&p.GetNamedBoolean(L"enableVision")&&p.GetNamedBoolean(L"showBrain")&&p.GetNamedBoolean(L"showCoding");
  c.greetingOff=!p.GetNamedBoolean(L"greeting");c.animationsOff=!p.GetNamedBoolean(L"animations");
  c.idle=state.GetNamedString(L"activityMode")==L"idle"&&state.GetNamedNumber(L"pose")==0&&!state.GetNamedBoolean(L"busy")&&!state.GetNamedBoolean(L"calling")&&!state.GetNamedBoolean(L"seeing")&&!state.GetNamedBoolean(L"sleeping")&&!state.GetNamedBoolean(L"fading")&&!state.GetNamedBoolean(L"localSpeaking");
  c.noUnread=state.GetNamedNumber(L"unread")==0&&!state.GetNamedBoolean(L"newReplyPending");c.noHop=state.GetNamedValue(L"hop").ValueType()==JsonValueType::Null;c.systemDarkOff=!state.GetNamedBoolean(L"systemDark");
  // Separate exact source key for the generic German 135% idle bunny.
  // Active states, animated hover or unverified appearance always use original local UI.
  const bool de135=c.pixel&&c.sourceName&&p.GetNamedString(L"language")==L"de"&&c.controlsExact&&
    p.GetNamedString(L"avatarStyle")==L"bunny"&&p.GetNamedString(L"theme")==L"lilac"&&p.GetNamedNumber(L"size")==135&&
    p.GetNamedBoolean(L"greeting")&&p.GetNamedBoolean(L"animations")&&p.GetNamedBoolean(L"hideToolsOnIdle")&&p.GetNamedString(L"bubbleTone")==L"system"&&
    c.idle&&c.noUnread&&c.noHop&&c.systemDarkOff;
  return de135||(p.GetNamedNumber(L"size")!=135&&c.exact());
 }
 void move_avatar(int dx,int dy){
  using namespace dotty_preview::launch;auto old=monitor(collapsed_pos_);auto a=base(avatar_size(),old.dpi);
  POINT proposal{collapsed_pos_.x+scale(std::clamp(dx,-1000,1000),old.dpi),collapsed_pos_.y+scale(std::clamp(dy,-1000,1000),old.dpi)};
  auto next=monitor(proposal);auto pos=clampAnchor({proposal.x,proposal.y},base(avatar_size(),next.dpi),next.work);
  collapsed_pos_={pos.x,pos.y};
  if(ownership_.nativeRequests()){if(visual_.moveNoActivate(collapsed_pos_)){auto r=visual_.physicalBounds();collapsed_pos_={r.left,r.top};}}
  else if(ownership_.localRequests())place_local(std::wstring(panel_->panel()));
 }
 void resize_avatar(int dx,int dy){
  using namespace dotty_preview::launch;if(!panel_||panel_->panel()!=L"none")return;
  auto old=avatar_size(),next=dotty_avatar_resize(old,dx,dy);if(old==next)return;
  auto m=monitor(collapsed_pos_);auto pos=resizeTopRight({collapsed_pos_.x,collapsed_pos_.y},base(old,m.dpi),base(next,m.dpi),m.work);
  JsonObject update;update.Insert(L"size",JsonValue::CreateNumberValue(next));if(!cosmetic_||settings_revision_==UINT64_MAX||!cosmetic_->apply(update,panel_->snapshot().GetNamedObject(L"preferences")))return;settings_revision_++;panel_->set_preview_cosmetics(cosmetic_->exposed());
  collapsed_pos_={pos.x,pos.y};synchronize_local();
  if(ownership_.nativeRequests())collapse();else if(ownership_.localRequests())place_local(L"none");
 }
 void resize_panel(int dx,int dy){
  using namespace dotty_preview::launch;if(!ownership_.localRequests()||!panel_||approval_gate_.pending())return;auto name=std::wstring(panel_->panel());if(name==L"none")return;
  auto min=minimumPanel(name);if(!min.w)return;auto m=monitor(collapsed_pos_);auto a=base(avatar_size(),96);
  auto old=panel_overrides_.contains(name)?panel_overrides_[name]:logicalPanel(name,avatar_size());
  if(!panel_overrides_.contains(name))old.h=old.h-a.h+106;
  auto maxw=std::max(min.w,std::min(1100,(m.work.right-m.work.left)*96/int(m.dpi)));
  auto maxh=std::max(min.h,std::min(1400,(m.work.bottom-m.work.top)*96/int(m.dpi)-a.h+106));
  panel_overrides_[name]={std::clamp(old.w-dx,min.w,maxw),std::clamp(old.h-dy,min.h,maxh)};place_local(name);
 }
 void layout(){if(!window_)return;RECT r{};GetClientRect(window_,&r);if(ownership_.localWanted()){if(approval_gate_.pending()){MoveWindow(approve_edit_,6,4,r.right-12,(std::max)(30L,r.bottom-44),TRUE);MoveWindow(approve_yes_,r.right-204,r.bottom-36,94,30,TRUE);MoveWindow(approve_no_,r.right-104,r.bottom-36,92,30,TRUE);}return;}int w=(std::max)(r.right-r.left,520L),h=(std::max)(r.bottom-r.top,300L);
  MoveWindow(route_,12,12,w-198,27,TRUE);MoveWindow(connect_,w-180,12,168,27,TRUE);MoveWindow(official_,12,48,180,28,TRUE);MoveWindow(refresh_,200,48,130,28,TRUE);MoveWindow(local_button_,338,48,130,28,TRUE);MoveWindow(remember_,476,48,w-488,28,TRUE);if(approval_gate_.pending()){MoveWindow(approve_edit_,12,h-125,w-24,78,TRUE);MoveWindow(approve_yes_,w-204,h-40,94,30,TRUE);MoveWindow(approve_no_,w-104,h-40,92,30,TRUE);}
  MoveWindow(status_,12,82,w-24,45,TRUE);MoveWindow(draft_,12,h-70,w-112,58,TRUE);MoveWindow(send_,w-92,h-70,80,58,TRUE);MoveWindow(reply_,12,130,w-24,h-211,TRUE);
  if(controller_){RECT b{12,130,w-12,h-81};controller_->put_Bounds(b);}
 }
 bool auth_scope_active()const{return dotty_preview::setup_scope_active(auth_setup_,official_visible_&&IsWindowVisible(window_),closing_,GetTickCount64(),auth_setup_deadline_);}
 void revoke_auth_scope(){auth_setup_=false;auth_setup_deadline_=0;if(auth_popup_)auth_popup_->cancel();}
 void show_official(bool show){if(!show)revoke_auth_scope();if(show){cancel_approval();remember_setup();setup_surface(true);}else if(!ownership_.localWanted()&&!ownership_.nativeRequests())ownership_.change(dotty_preview::launch::Surface::setup);official_visible_=show&&bool(controller_);if(controller_)controller_->put_IsVisible(official_visible_);if(!ownership_.localWanted()&&!ownership_.nativeRequests())ShowWindow(reply_,official_visible_?SW_HIDE:SW_SHOW);SetWindowTextW(official_,official_visible_?L"Hide official chat":L"Show official chat");layout();}
 HWND child(wchar_t const* cls,wchar_t const* txt,DWORD style,int id,DWORD ex=0){auto h=CreateWindowExW(ex,cls,txt,WS_CHILD|WS_VISIBLE|style,0,0,0,0,window_,reinterpret_cast<HMENU>(INT_PTR(id)),instance_,nullptr);if(h)SendMessageW(h,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),TRUE);return h;}
 bool create_controls(){
  route_=child(L"EDIT",L"",ES_AUTOHSCROLL|WS_TABSTOP,ROUTE,WS_EX_CLIENTEDGE);connect_=child(L"BUTTON",L"Connect Dot",BS_PUSHBUTTON|WS_TABSTOP,CONNECT);
  official_=child(L"BUTTON",L"Show official chat",BS_PUSHBUTTON|WS_TABSTOP,OFFICIAL);refresh_=child(L"BUTTON",L"Check connection",BS_PUSHBUTTON|WS_TABSTOP,REFRESH);local_button_=child(L"BUTTON",L"Open Dotty",BS_PUSHBUTTON|WS_TABSTOP,LOCAL);remember_=child(L"BUTTON",L"Remember for session",BS_AUTOCHECKBOX|WS_TABSTOP,REMEMBER);approve_edit_=child(L"EDIT",L"",ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL,APPROVE_EDIT,WS_EX_CLIENTEDGE);approve_yes_=child(L"BUTTON",L"Approve",BS_PUSHBUTTON|WS_TABSTOP,APPROVE_YES);approve_no_=child(L"BUTTON",L"Cancel",BS_PUSHBUTTON|WS_TABSTOP,APPROVE_NO);for(auto h:{approve_edit_,approve_yes_,approve_no_})ShowWindow(h,SW_HIDE);
  status_=child(L"STATIC",tr(L"Step 1: Sign in and open your personal Dot. Step 2: Bind this Dot.",L"Schritt 1: Anmelden und pers\u00f6nlichen Dot \u00f6ffnen. Schritt 2: Diesen Dot verbinden."),SS_LEFT,STATUS);
  reply_=child(L"EDIT",L"",ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL,REPLY,WS_EX_CLIENTEDGE);
  draft_=child(L"EDIT",L"",ES_MULTILINE|ES_AUTOVSCROLL|WS_VSCROLL|WS_TABSTOP,DRAFT,WS_EX_CLIENTEDGE);send_=child(L"BUTTON",L"Send",BS_PUSHBUTTON|WS_TABSTOP,SEND);
  if(!route_||!connect_||!official_||!refresh_||!status_||!reply_||!draft_||!send_||!local_button_||!remember_||!approve_edit_||!approve_yes_||!approve_no_)return false;
  SendMessageW(route_,EM_SETLIMITTEXT,550,0);SendMessageW(draft_,EM_SETLIMITTEXT,8000,0);SendMessageW(reply_,EM_SETLIMITTEXT,12000,0);refresh_controls();layout();return true;
 }
 void native_controls(bool visible){for(auto h:{route_,connect_,official_,refresh_,status_,draft_,send_,reply_,local_button_,remember_})if(h)ShowWindow(h,visible?SW_SHOW:SW_HIDE);}
 static std::wstring read_known(std::filesystem::path const& p,size_t cap){if(!no_link_file(p,false)||std::filesystem::file_size(p)>cap)return{};std::ifstream in(p,std::ios::binary);if(!in)return{};std::string bytes((std::istreambuf_iterator<char>(in)),{});return std::wstring(to_hstring(bytes));}
 bool initialize_local(){try{
  wchar_t name[32768]{};auto n=GetModuleFileNameW(nullptr,name,32768);if(!n||n>=32768)return false;module_dir_=std::filesystem::path(name).parent_path();
  auto seed=read_known(module_dir_/L"preview-state.json",32768),p=read_known(module_dir_/L"synthetic-presets.json",100000);if(seed.empty()||p.empty())return false;
  panel_=std::make_unique<PanelState>(seed);cosmetic_=std::make_unique<CosmeticSettings>(panel_->snapshot().GetNamedObject(L"preferences"));panel_->set_preview_cosmetics(cosmetic_->exposed());presets_=JsonObject::Parse(hstring(p));auto s=panel_->snapshot();if(s.GetNamedBoolean(L"connected")||s.GetNamedBoolean(L"ready")||!s.GetNamedString(L"reply").empty())return false;
  auto w=weak_from_this();visual_ok_=visual_.init(instance_,module_dir_/L"atlas",[w](PreviewIntent const& intent){if(auto self=w.lock())self->visual_intent(intent);});
  remember_setup();RECT placed{};GetWindowRect(window_,&placed);auto m=monitor({placed.left,placed.top});auto pos=dotty_preview::launch::dock(m.work,dotty_preview::launch::base(avatar_size(),m.dpi),m.dpi);collapsed_pos_={pos.x,pos.y};return true;
 }catch(...){return false;}}
 void synchronize_local(){if(panel_){panel_->synchronize(coordinator_);if(local_&&local_->ready())local_->publish(panel_->snapshot());}}
 void local_reply(LocalRequest const& req,IJsonValue const& answer){if(local_&&local_->ready())local_->respond(req,answer,local_->boundary().generation());}
 void finish_local(Finish f){if(!local_pending_)return;auto req=*local_pending_;local_pending_.reset();if(!local_||!local_->ready()||local_->boundary().generation()!=local_pending_gen_)return;
  auto ok=f==Finish::confirmed||f==Finish::read;IJsonValue result=dotty_local::result(ok,ok?L"Confirmed by selected Dot":L"Operation not confirmed; review official chat. No retry.",ok&&req.op==LocalOp::send);
  if(req.op==LocalOp::choice)result=JsonValue::CreateBooleanValue(ok);
  if(req.op==LocalOp::panel){if(ok&&coordinator_.last_history()){panel_->set_history(*coordinator_.last_history());panel_->set_panel(L"history");place_local(L"history");}else result=dotty_local::result(false,L"History unavailable");}
  local_->respond(req,result,local_pending_gen_);synchronize_local();
 }
 ApprovalContext approval_context(LocalRequest const& req){return {local_?local_->boundary().generation():0,coordinator_.snapshot().generation,req.id,settings_revision_,local_&&local_->ready(),local_visible_&&(IsWindowVisible(popup_.hwnd())!=FALSE),panel_?std::wstring(panel_->panel()):std::wstring(L"none")};}
 void hide_approval(){bool had=approval_gate_.pending()||approval_request_.has_value()||IsWindowVisible(approve_yes_);approval_gate_.cancel();approval_request_.reset();approval_permit_=Permit::none;for(auto h:{approve_edit_,approve_yes_,approve_no_})ShowWindow(h,SW_HIDE);SetWindowTextW(approve_edit_,L"");if(had&&local_visible_&&panel_)place_local(std::wstring(panel_->panel()));layout();}
 void cancel_approval(){if(approval_request_){auto req=*approval_request_;if(req.op==LocalOp::choice)local_reply(req,JsonValue::CreateBooleanValue(false));else local_reply(req,dotty_local::result(false,L"Owner approval cancelled or expired. No action."));}hide_approval();}
 bool inline_approval(LocalRequest const& req,Permit permit,std::wstring const& prompt){if(!local_||!local_->ready()||!local_visible_||!ownership_.localRequests()||!IsWindowVisible(popup_.hwnd())||approval_request_||!approval_gate_.begin(approval_context(req),approve_yes_,GetTickCount64()))return false;
  approval_request_=req;approval_permit_=permit;SetWindowTextW(approve_edit_,prompt.c_str());for(auto h:{approve_edit_,approve_yes_,approve_no_})ShowWindow(h,SW_SHOW);place_local(std::wstring(panel_->panel()));layout();return true;}
 void accept_approval(HWND actual,int notification){
  if(!approval_request_||!local_||!local_->ready()||!approval_gate_.accept(approval_context(*approval_request_),actual,notification,GetTickCount64()))return;
  auto req=*approval_request_;auto permit=approval_permit_;auto now=GetTickCount64();auto src=local_->source();bool allowed=local_->boundary().arm(src,permit,now,true)&&local_->boundary().take(src,permit,now);hide_approval();
  if(!allowed){local_reply(req,dotty_local::result(false,L"Native permission not confirmed"));return;}
  if(req.op==LocalOp::save){if(panel_->panel()==L"settings"&&cosmetic_&&settings_revision_!=UINT64_MAX&&cosmetic_->apply(req.args.GetNamedObject(L"prefs"),panel_->snapshot().GetNamedObject(L"preferences"))){settings_revision_++;panel_->set_preview_cosmetics(cosmetic_->exposed());local_reply(req,panel_->snapshot());synchronize_local();}else local_reply(req,dotty_local::result(false,L"Only verified local appearance changes are supported; device/route settings unchanged."));return;}
  if(active_||!exact()){local_reply(req,dotty_local::result(false,L"Selected Dot changed or is busy. No action."));return;}
  local_pending_=req;local_pending_gen_=local_->boundary().generation();
  if(req.op==LocalOp::send){Action a{Op::send,true,!official_visible_};a.text=field(req.args,L"text",8000);start(a);}
  else if(req.op==LocalOp::choice){auto s=coordinator_.last_status();if(!s||!s->card||s->card->id!=field(req.args,L"id",512)){finish_local(Finish::refused);return;}Action a{Op::choice,true,!official_visible_};a.label=field(req.args,L"label",160);start(a);}
  else if(req.op==LocalOp::panel&&field(req.args,L"name",16)==L"history")start({Op::history});
  if(!active_)finish_local(Finish::refused);
 }
 void panel_failure(const wchar_t* stage){
  if(reporting_failure_||closing_)return;reporting_failure_=true;panel_stage_=stage;
  bool requested=pending_panel_!=L"none";local_creating_=false;local_open_deadline_=0;hide_local();
  auto dead=std::move(local_);if(dead)dead->close();
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
  if(hidden_fixture_){++fixture_failed_;ownership_.change(dotty_preview::launch::Surface::native);reporting_failure_=false;return;}
#endif
  collapse(false);std::wstring text=L"Dotty could not open the panel ("+std::wstring(stage)+L"). No message or file was sent.";notice(text);
  if(requested)MessageBoxW(window_,text.c_str(),L"Dotty: panel unavailable",MB_OK|MB_ICONWARNING|MB_SETFOREGROUND);
  reporting_failure_=false;
 }
 void local_panel(std::wstring name,bool explicitFocus=false){
  if(!panel_||closing_)return;
  panel_stage_=L"intent";cancel_approval();remember_setup();pending_panel_=std::move(name);focus_until_=explicitFocus?GetTickCount64()+600:0;
  revoke_auth_scope();visual_.hideAndRelease();if(controller_)controller_->put_IsVisible(FALSE);official_visible_=false;
  if(local_&&local_->ready()){if(!IsWindowVisible(popup_.hwnd())){ownership_.change(dotty_preview::launch::Surface::pending_local);local_visible_=false;}show_ready_local();return;}
  // Keep the setup window hidden while local source assets/controller initialize;
  // no large blank plain parent in the desktop companion workflow.
  ownership_.change(dotty_preview::launch::Surface::pending_local);local_visible_=false;ShowWindow(window_,SW_HIDE);
  if(local_creating_)return;local_creating_=true;local_open_deadline_=GetTickCount64()+30000;local_=std::make_shared<LocalPreviewPort>();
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
   if(!self->ownership_.localWanted()){p->show(false);p->discard();return;}
   if(!ok){self->panel_failure(p->stage());return;}
   self->panel_stage_=L"ready";self->show_ready_local();
  }})){auto stage=local_->stage();panel_failure(stage);}
 }
 void collapse(bool allowLocal=true){
  if(!panel_||closing_)return;cancel_approval();remember_setup();panel_->set_panel(L"none");synchronize_local();hide_local();
  if(controller_)controller_->put_IsVisible(FALSE);official_visible_=false;visual_.hideAndRelease();
  auto state=panel_->snapshot();auto p=state.GetNamedObject(L"preferences");auto a=std::wstring(p.GetNamedString(L"avatarStyle")),t=std::wstring(p.GetNamedString(L"theme"));unsigned avatar=99,theme=99;
  std::array<std::wstring_view,7> av{L"bunny",L"blob",L"robot",L"cat",L"ghost",L"clippy",L"hal"};std::array<std::wstring_view,6> th{L"lilac",L"ocean",L"mint",L"rose",L"amber",L"slate"};for(unsigned i=0;i<av.size();i++)if(a==av[i])avatar=i;for(unsigned i=0;i<th.size();i++)if(t==th[i])theme=i;
  auto size=avatar_size();auto m=monitor(collapsed_pos_);bool top=p.GetNamedBoolean(L"avatarTop",true);
  // Exact source-key configuration and actual target monitor; no tool/skin substitution.
  auto key=visual_ok_&&exact_native_config(state)?visual_.idleKey(avatar,theme,size,m.dpi,!p.GetNamedBoolean(L"hideToolsOnIdle")):std::nullopt;
  ShowWindow(window_,SW_HIDE);
  if(!hidden_test_mode()&&key&&visual_.presentCollapsed(*key,collapsed_pos_,top)){auto r=visual_.physicalBounds();collapsed_pos_={r.left,r.top};ownership_.change(dotty_preview::launch::Surface::native);return;}
  if(allowLocal)local_panel(L"none");else ownership_.change(dotty_preview::launch::Surface::setup);
 }
 void visual_intent(PreviewIntent intent){
  if(closing_||!ownership_.nativeRequests())return;
  switch(intent.kind){
  case PreviewIntentKind::Chat:local_panel(L"chat",true);break;case PreviewIntentKind::Reply:local_panel(L"reply",true);break;
  case PreviewIntentKind::Brain:local_panel(L"brain");break;case PreviewIntentKind::Coding:local_panel(L"coding");break;case PreviewIntentKind::Settings:local_panel(L"settings");break;
  case PreviewIntentKind::Drag:move_avatar(intent.dx,intent.dy);break;case PreviewIntentKind::Resize:resize_avatar(intent.dx,intent.dy);break;
  case PreviewIntentKind::Close:PostMessageW(window_,WM_CLOSE,0,0);break;case PreviewIntentKind::Menu:local_panel(L"settings");break;
  case PreviewIntentKind::Vision:case PreviewIntentKind::Voice:local_panel(L"chat");break;
  default:local_panel(L"none");break;
  }
 }
 void process_local(){if(!local_||!local_->ready()||confirming_||closing_)return;auto req=local_->pop();if(!req)return;
  auto deny=[&](std::wstring_view msg){local_reply(*req,dotty_local::result(false,msg));};
  if(!ownership_.localRequests()||!local_visible_||!IsWindowVisible(popup_.hwnd())){if(req->op==LocalOp::state)local_reply(*req,panel_->snapshot());else deny(L"Local panel is not visible; request discarded.");return;}
  switch(req->op){
   case LocalOp::state:local_reply(*req,panel_->snapshot());break;
   case LocalOp::drag:local_reply(*req,dotty_local::result(true,L"Local gesture"));move_avatar(int(req->args.GetNamedNumber(L"x")),int(req->args.GetNamedNumber(L"y")));break;
   case LocalOp::resize_avatar:local_reply(*req,dotty_local::result(true,L"Local gesture"));resize_avatar(int(req->args.GetNamedNumber(L"x")),int(req->args.GetNamedNumber(L"y")));break;
   case LocalOp::resize_panel:local_reply(*req,dotty_local::result(true,L"Local gesture"));resize_panel(int(req->args.GetNamedNumber(L"x")),int(req->args.GetNamedNumber(L"y")));break;
   case LocalOp::draft_status:local_draft_=req->args.GetNamedBoolean(L"present");local_reply(*req,dotty_local::result(true,L"Draft state"));break;
   case LocalOp::panel:{auto n=field(req->args,L"name",16);if(n==L"history"){
      if(active_||!exact()||!inline_approval(*req,Permit::history,L"Approve reading recent history from your selected personal Dot."))deny(L"History read not authorized or connection unavailable.");
     }else{cancel_approval();panel_->set_panel(n);local_reply(*req,dotty_local::result(true,L"Panel"));synchronize_local();if(n==L"none")collapse();else{pending_panel_=std::wstring(n);place_local(pending_panel_);}}break;}
   case LocalOp::send:{auto text=field(req->args,L"text",8000);bool reviewable=text.size()<=1000&&std::none_of(text.begin(),text.end(),[](wchar_t c){return (c<32&&c!=L'\r'&&c!=L'\n'&&c!=L'\t')||(c>=127&&c<=159)||(c>=0x202a&&c<=0x202e)||(c>=0x2066&&c<=0x2069);});if(!reviewable){deny(L"Preview confirmation accepts up to 1000 visible characters. Please use official chat for longer or non-visible content.");break;}
     if(active_||!exact()||!(panel_->panel()==L"chat"||panel_->panel()==L"reply")||!inline_approval(*req,Permit::send,L"Send this exact message to the selected personal Dot?\n\n"+text))deny(L"Message not sent; no authorization or selected connection.");break;}
   case LocalOp::choice:{auto id=field(req->args,L"id",512),label=field(req->args,L"label",160);auto s=coordinator_.last_status();if(active_||!s||!s->card||s->card->id!=id||!inline_approval(*req,Permit::choice,L"Select this exact option on the current Dot card?\n\n"+label))local_reply(*req,JsonValue::CreateBooleanValue(false));break;}
   case LocalOp::save:if(panel_->panel()!=L"settings"||!inline_approval(*req,Permit::save,L"Apply local appearance preferences? Permissions and account settings remain disabled."))deny(L"Settings not saved; storage and permissions are not enabled in preview.");break;
   case LocalOp::brain_state:local_reply(*req,panel_->brain(presets_));break;
   case LocalOp::voices:local_reply(*req,JsonArray{});break;
   case LocalOp::dictate:{JsonObject a;a.Insert(L"ok",JsonValue::CreateBooleanValue(false));a.Insert(L"reason",JsonValue::CreateStringValue(L"engine"));local_reply(*req,a);break;}
   case LocalOp::reply_image:local_reply(*req,JsonValue::CreateNullValue());break;
   case LocalOp::connect_official:if(panel_->panel()==L"chat"&&!active_){local_reply(*req,dotty_local::result(true,L"Opening official Dot selection"));show_official(true);connect();}else deny(L"Connect unavailable in current panel");break;
   case LocalOp::official:local_reply(*req,dotty_local::result(true,L"Official view"));show_official(true);break;
   case LocalOp::close_native:local_reply(*req,dotty_local::result(true,L"Closing"));PostMessageW(window_,WM_CLOSE,0,0);break;
   default:deny(panel_->localized(L"Not available in native preview. No device, file, account or remote action occurred.",L"In der nativen Vorschau nicht verf\u00fcgbar. Kein Ger\u00e4te-, Datei-, Konto- oder Fernzugriff."));break;
  }
 }
 void clear_active(){active_.reset();started_=polling_=false;submitted_.clear();}
 void render_status(){auto s=coordinator_.last_status();synchronize_local();if(!s||!s->connected){notice(tr(L"Not connected yet. Sign in, open your personal Dot and click Bind this Dot.",L"Noch nicht verbunden. Anmelden, pers\u00f6nlichen Dot \u00f6ffnen und Diesen Dot verbinden anklicken."));return;}
  revoke_auth_scope();SetWindowTextW(reply_,s->assistant_text.c_str());
  if(coordinator_.snapshot().review_required){notice(L"A submitted action is uncertain. Review actual official chat before doing anything else; no retry.");show_official(true);}
  else if(s->card){notice(L"Connected. Choice card available in official chat; preview does not answer cards automatically.");}
  else if(s->draft||s->attachments){notice(L"Connected, but official composer has a draft or attachment. Review it in official chat.");}
  else if(s->busy||s->pending){notice(L"Connected. Dot is working or responding.");}
  else notice(L"Connected to selected personal Dot. Text send only; devices/files/coding are not enabled in preview."); if(!initial_local_&&panel_&&s->connected){auth_setup_=false;initial_local_=true;local_panel(L"chat");}
 }
 void on_navigation(){cancel_approval();if(attached_)coordinator_.navigating(controller_id_);finish_local(Finish::review);clear_active();SetWindowTextW(reply_,L"");synchronize_local();refresh_controls();}
 void bind_navigation(){if(closing_||!attached_)return;if(!selected_){auto candidate=selected_route(view_source(web_.Get()));notice(candidate?tr(L"Step 2: Your personal Dot is open. Click Bind this Dot above.",L"Schritt 2: Dein pers\u00f6nlicher Dot ist ge\u00f6ffnet. Klicke oben auf Diesen Dot verbinden."):tr(L"Step 1: Sign in and open your personal Dot here. Then click Bind this Dot above.",L"Schritt 1: Melde dich hier an und \u00f6ffne deinen pers\u00f6nlichen Dot. Klicke dann oben auf Diesen Dot verbinden."));refresh_controls();return;}auto ok=coordinator_.navigation_complete(source());if(ok){notice(tr(L"Checking this exact Dot connection\u2026",L"Diese Dot-Verbindung wird gepr\u00fcft\u2026"));next_status_=0;}else notice(tr(L"Sign in and open your personal Dot here, then click Bind this Dot. Mini chat is not connected yet.",L"Melde dich an und \u00f6ffne deinen pers\u00f6nlichen Dot. Klicke dann auf Diesen Dot verbinden. Mini-Chat ist noch nicht verbunden."));refresh_controls();}
 void shutdown_controller(bool crash){auth_setup_=false;if(auth_popup_){auth_popup_->shutdown();auth_popup_.reset();}
  finish_local(Finish::review);clear_active();if(attached_){coordinator_.lost(controller_id_,crash);attached_=false;}
  if(web_){web_->remove_NavigationStarting(nav_start_);web_->remove_NavigationCompleted(nav_done_);web_->remove_SourceChanged(src_change_);web_->remove_ProcessFailed(failed_);web_->remove_PermissionRequested(permission_);web_->remove_NewWindowRequested(new_window_);if(web4_)web4_->remove_DownloadStarting(download_);if(web18_)web18_->remove_LaunchingExternalUriScheme(external_uri_);}
  if(controller_)controller_->Close();if(official_deny_){official_deny_->detach_after_controller_closed();official_deny_.reset();}official_nav_pending_=false;official_deny_deadline_=0;web18_.Reset();web4_.Reset();web_.Reset();controller_.Reset();env_.Reset();official_visible_=false;creating_=false;refresh_controls();
 }
 static LRESULT CALLBACK auth_window_proc(HWND h,UINT m,WPARAM w,LPARAM l){auto self=reinterpret_cast<PreviewHost*>(GetWindowLongPtrW(h,GWLP_USERDATA));if(m==WM_NCCREATE){auto cs=reinterpret_cast<CREATESTRUCTW*>(l);self=static_cast<PreviewHost*>(cs->lpCreateParams);SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self));}if(m==WM_CLOSE&&self&&self->auth_popup_){self->auth_popup_->cancel();return 0;}if(m==WM_DESTROY)return 0;return DefWindowProcW(h,m,w,l);}
 HWND create_auth_window(){if(hidden_test_mode()||auth_popup_hwnd_||!auth_scope_active())return nullptr;
  WNDCLASSW c{};c.lpfnWndProc=auth_window_proc;c.hInstance=instance_;c.lpszClassName=L"DottyOfficialSignInPopup";c.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));c.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_WINDOW+1);
  if(!RegisterClassW(&c)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return nullptr;RECT owner{};GetWindowRect(window_,&owner);auto m=monitor({owner.left,owner.top});int w=(std::min)(m.work.right-m.work.left,640),h=(std::min)(m.work.bottom-m.work.top,760);if(w<320||h<320)return nullptr;int x=std::clamp<int>(int(owner.left+(owner.right-owner.left-w)/2),m.work.left,m.work.right-w),y=std::clamp<int>(int(owner.top+(owner.bottom-owner.top-h)/2),m.work.top,m.work.bottom-h);
  auth_popup_hwnd_=CreateWindowExW(WS_EX_TOOLWINDOW,c.lpszClassName,tr(L"Official sign-in \u00b7 Dotty",L"Offizielle Anmeldung \u00b7 Dotty"),WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,x,y,w,h,window_,nullptr,instance_,this);return auth_popup_hwnd_;
 }
 void auth_unavailable(){notice(tr(L"Sign-in popup was refused or unavailable. Try direct sign-in in this official window, or click Sign in / Connect again.",L"Anmeldefenster wurde blockiert oder ist nicht verf\u00fcgbar. Versuche die direkte Anmeldung hier oder klicke erneut auf Anmelden / Verbinden."));}
 void create_auth_popup_adapter(){auto w=weak_from_this();dotty_auth_popup::PopupHooks h;
  h.current=[w](){if(auto self=w.lock())return dotty_auth_popup::Context{self->auth_scope_active(),self->official_visible_&&IsWindowVisible(self->window_)!=FALSE,self->auth_setup_epoch_};return dotty_auth_popup::Context{};};
  h.make_blank_host=[w](){if(auto self=w.lock())return self->create_auth_window();return HWND(nullptr);};
  h.show=[w](HWND window){if(auto self=w.lock();self&&window==self->auth_popup_hwnd_&&self->auth_scope_active()&&!self->hidden_test_mode()){ShowWindow(window,SW_SHOWNORMAL);return IsWindowVisible(window)!=FALSE;}return false;};
  h.close_window=[w](HWND window){if(auto self=w.lock();self&&window==self->auth_popup_hwnd_){self->auth_popup_hwnd_=nullptr;SetWindowLongPtrW(window,GWLP_USERDATA,0);DestroyWindow(window);}};
  h.unavailable=[w](){if(auto self=w.lock())self->auth_unavailable();};auth_popup_=std::make_shared<dotty_auth_popup::OfficialAuthPopup>(env_.Get(),web_.Get(),official_udf_,std::move(h));
 }
 void attach_controller(ICoreWebView2Controller* value){
  controller_=value;if(!controller_||FAILED(controller_->get_CoreWebView2(web_.GetAddressOf()))||!web_){shutdown_controller(false);notice(L"WebView2 controller unavailable.");return;}
  ComPtr<ICoreWebView2Settings> settings;if(FAILED(web_->get_Settings(settings.GetAddressOf()))||!settings||FAILED(settings->put_AreHostObjectsAllowed(FALSE))||FAILED(settings->put_IsWebMessageEnabled(FALSE))||FAILED(settings->put_AreDevToolsEnabled(FALSE))){shutdown_controller(false);notice(L"WebView2 isolation setup failed.");return;}
  dotty_official_permission::Hooks hooks;auto deny_weak=weak_from_this();hooks.queue_stop_or_close=[deny_weak](){if(auto self=deny_weak.lock())self->official_permission_fault_=true;};
  official_deny_=dotty_official_permission::attach_preview_default_deny(web_.Get(),dotty_official_permission::Role::official_remote,official_udf_,std::move(hooks));
  if(!official_deny_){shutdown_controller(false);notice(L"Native permission boundary unavailable. No official navigation.");return;}
  official_deny_deadline_=GetTickCount64()+15000;
  settings->put_AreDefaultContextMenusEnabled(FALSE);
  auto w=weak_from_this();auto nav=Microsoft::WRL::Callback<ICoreWebView2NavigationStartingEventHandler>([w](ICoreWebView2*,ICoreWebView2NavigationStartingEventArgs* e)->HRESULT{if(auto self=w.lock()){
    LPWSTR p=nullptr;if(FAILED(e->get_Uri(&p))||!p)return e->put_Cancel(TRUE);std::wstring url(p);CoTaskMemFree(p);
    if(!allowed_official_navigation(url,self->auth_scope_active())){self->notice(self->tr(L"This navigation is outside the permitted sign-in setup. Click Sign in / Connect to try again.",L"Diese Navigation liegt au\u00dferhalb der erlaubten Anmeldung. Klicke erneut auf Anmelden / Verbinden."));return e->put_Cancel(TRUE);}self->on_navigation();}return S_OK;});
  auto done=Microsoft::WRL::Callback<ICoreWebView2NavigationCompletedEventHandler>([w](ICoreWebView2*,ICoreWebView2NavigationCompletedEventArgs* e)->HRESULT{if(auto self=w.lock()){BOOL ok=FALSE;e->get_IsSuccess(&ok);if(ok)self->bind_navigation();else self->notice(L"Official navigation failed. Use Connect Dot again; no action retried.");}return S_OK;});
  auto changed=Microsoft::WRL::Callback<ICoreWebView2SourceChangedEventHandler>([w](ICoreWebView2*,ICoreWebView2SourceChangedEventArgs* e)->HRESULT{if(auto self=w.lock()){BOOL new_doc=TRUE;if(SUCCEEDED(e->get_IsNewDocument(&new_doc))&&!new_doc){self->on_navigation();self->bind_navigation();}}return S_OK;});
  auto failed=Microsoft::WRL::Callback<ICoreWebView2ProcessFailedEventHandler>([w](ICoreWebView2*,ICoreWebView2ProcessFailedEventArgs*)->HRESULT{if(auto self=w.lock()){self->shutdown_controller(true);self->notice(L"WebView2 process lost. Any uncertain action requires official review; reconnect manually.");}return S_OK;});
  auto perm=Microsoft::WRL::Callback<ICoreWebView2PermissionRequestedEventHandler>([](ICoreWebView2*,ICoreWebView2PermissionRequestedEventArgs* e)->HRESULT{return e->put_State(COREWEBVIEW2_PERMISSION_STATE_DENY);});
  auto pop=Microsoft::WRL::Callback<ICoreWebView2NewWindowRequestedEventHandler>([w](ICoreWebView2* sender,ICoreWebView2NewWindowRequestedEventArgs* e)->HRESULT{if(!e)return E_POINTER;if(auto self=w.lock();self&&self->auth_popup_){BOOL user=FALSE;e->get_IsUserInitiated(&user);auto hr=self->auth_popup_->requested(sender,e);if(user&&self->auth_scope_active()&&!self->auth_popup_->active())self->auth_unavailable();return hr;}return e->put_Handled(TRUE);});
  auto external=Microsoft::WRL::Callback<ICoreWebView2LaunchingExternalUriSchemeEventHandler>([](ICoreWebView2*,ICoreWebView2LaunchingExternalUriSchemeEventArgs* e)->HRESULT{return e?e->put_Cancel(TRUE):E_POINTER;});
  auto dl=Microsoft::WRL::Callback<ICoreWebView2DownloadStartingEventHandler>([](ICoreWebView2*,ICoreWebView2DownloadStartingEventArgs* e)->HRESULT{e->put_Handled(TRUE);return e->put_Cancel(TRUE);});
  if(FAILED(web_->add_NavigationStarting(nav.Get(),&nav_start_))||FAILED(web_->add_NavigationCompleted(done.Get(),&nav_done_))||FAILED(web_->add_SourceChanged(changed.Get(),&src_change_))||FAILED(web_->add_ProcessFailed(failed.Get(),&failed_))||FAILED(web_->add_PermissionRequested(perm.Get(),&permission_))||FAILED(web_->add_NewWindowRequested(pop.Get(),&new_window_))||FAILED(web_.As(&web4_))||FAILED(web4_->add_DownloadStarting(dl.Get(),&download_))||FAILED(web_.As(&web18_))||FAILED(web18_->add_LaunchingExternalUriScheme(external.Get(),&external_uri_))){shutdown_controller(false);notice(L"Required native WebView2 boundary could not be installed.");return;}
  create_auth_popup_adapter();
  if(!coordinator_.attach(++controller_id_,guid_token())){shutdown_controller(false);notice(L"Controller isolation binding failed.");return;}
  attached_=true;creating_=false;show_official(true);refresh_controls();
  official_nav_pending_=true;notice(L"Verifying separate named WebView2 permission isolation before navigation...");
 }
 void open_controller(){
  if(creating_||closing_)return;auto path=user_data_folder();if(!path){notice(L"Could not initialize separate preview profile.");return;}creating_=true;official_udf_=*path;official_permission_fault_=false;refresh_controls();notice(L"Opening separate native WebView2 preview profile...");
  auto w=weak_from_this();auto cb=Microsoft::WRL::Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>([w](HRESULT hr,ICoreWebView2Environment* e)->HRESULT{if(auto self=w.lock()){if(self->closing_)return S_OK;if(FAILED(hr)||!e){self->creating_=false;self->refresh_controls();self->notice(L"Installed WebView2 runtime unavailable.");return S_OK;}self->env_=e;
   auto c=Microsoft::WRL::Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>([w](HRESULT h,ICoreWebView2Controller* v)->HRESULT{if(auto host=w.lock()){if(host->closing_){if(v)v->Close();return S_OK;}if(FAILED(h)||!v){host->creating_=false;host->refresh_controls();host->notice(L"WebView2 controller creation failed.");return S_OK;}host->attach_controller(v);}return S_OK;});
   ComPtr<ICoreWebView2Environment10> e10;ComPtr<ICoreWebView2ControllerOptions> controller_options;if(FAILED(self->env_.As(&e10))||FAILED(dotty_official_permission::make_preview_profile_options(e,dotty_official_permission::Role::official_remote,controller_options.GetAddressOf()))||FAILED(e10->CreateCoreWebView2ControllerWithOptions(self->window_,controller_options.Get(),c.Get()))){self->creating_=false;self->refresh_controls();self->notice(L"WebView2 controller initialization failed.");}}
   return S_OK;});
  auto opts=Make<CoreWebView2EnvironmentOptions>();if(FAILED(CreateCoreWebView2EnvironmentWithOptions(nullptr,path->c_str(),opts.Get(),cb.Get()))){creating_=false;refresh_controls();notice(L"WebView2 environment initialization failed.");}
 }
 void connect(){if(creating_||active_||official_nav_pending_||auth_setup_epoch_==UINT64_MAX)return;if(auth_popup_)auth_popup_->cancel();++auth_setup_epoch_;auth_setup_=true;auth_setup_deadline_=GetTickCount64()+900000;initial_local_=false;auto pasted=get_text(route_,550);std::optional<SelectedRoute> r;
  r=dotty_preview::setup_route(web_&&official_visible_?view_source(web_.Get()):L"",pasted,web_&&official_visible_,selected_?selected_->url:L"");
  if(!pasted.empty()&&!r&&(!selected_||pasted!=selected_->url)){revoke_auth_scope();notice(L"Paste an exact HTTPS personal Dot URL, not overview/settings or another website.");return;}
  if(!r){if(selected_){notice(L"To change Dot, select a new exact personal Dot URL in official ChatGPT and click Connect.");show_official(true);return;}initial_url_=L"https://chatgpt.com/dots";if(web_){show_official(true);if(FAILED(web_->Navigate(initial_url_.c_str())))notice(L"Official Dot chooser navigation failed.");}else open_controller();return;}
  if(!coordinator_.select(r->id,true)){revoke_auth_scope();notice(L"Invalid selected Dot route.");return;}selected_=*r;initial_url_=r->url;SetWindowTextW(route_,r->url.c_str());remembered_route_hint_=SendMessageW(remember_,BM_GETCHECK,0,0)==BST_CHECKED?std::optional<std::wstring>(r->url):std::nullopt;SetWindowTextW(reply_,L"");
  // User's explicit second click on an exact current personal Dot binds it;
  // do not infer selection from page history, cookies or unsolicited URL changes.
  if(web_){show_official(true);if(view_source(web_.Get())==selected_->url){bind_navigation();}else if(FAILED(web_->Navigate(initial_url_.c_str())))notice(L"Official navigation failed.");}else open_controller();
 }
 void start(Action a){if(!exact()||active_||closing_)return;auto b=coordinator_.begin(a,source(),GetTickCount64());if(!b.command){if(a.op==Op::send){notice(L"Send refused by selected Dot guard. Review official composer; not retried.");show_official(true);}refresh_controls();return;}
  auto stamp=b.command->stamp;active_=stamp;started_=polling_=false;if(a.op==Op::send)submitted_=a.text;refresh_controls();
  auto w=weak_from_this();auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([w,stamp](HRESULT hr,LPCWSTR json)->HRESULT{if(auto self=w.lock()){if(!self->active_||*self->active_!=stamp)return S_OK;if(FAILED(hr)||!json||std::wstring_view(json)!=L"true"){self->coordinator_.cancel(stamp,self->source());self->finish_local(Finish::refused);self->clear_active();self->notice(L"Operation not confirmed. No automatic retry.");self->refresh_controls();}else self->started_=true;}return S_OK;});
  ComPort port(coordinator_,web_.Get(),controller_id_);if(FAILED(port.start(stamp,cb.Get()))){clear_active();notice(L"Selected route or operation guard refused. No retry.");refresh_controls();}
 }
 void timer(){if(owner_.consume_wake()){if(ownership_.nativeRequests())local_panel(L"chat",true);else if(ownership_.localRequests()){if(popup_.hwnd())ShowWindow(popup_.hwnd(),SW_SHOWNOACTIVATE);}else if(official_visible_)ShowWindow(window_,SW_SHOWNOACTIVATE);else if(!ownership_.localWanted())collapse();}if(closing_)return;if(auth_setup_&&auth_setup_deadline_&&GetTickCount64()>=auth_setup_deadline_){revoke_auth_scope();notice(tr(L"Sign-in setup expired. Click Sign in / Connect again.",L"Anmeldung abgelaufen. Klicke erneut auf Anmelden / Verbinden."));}if(auth_popup_)auth_popup_->tick();if(local_)local_->poll();poll_layout();if(official_permission_fault_||(official_deny_deadline_&&GetTickCount64()>=official_deny_deadline_)){official_permission_fault_=false;shutdown_controller(false);notice(L"Permission isolation could not be verified; no official navigation.");return;}if(official_nav_pending_&&official_deny_&&official_deny_->ready_for_navigation()){official_nav_pending_=false;official_deny_deadline_=0;if(FAILED(web_->Navigate(initial_url_.c_str())))notice(L"Official navigation request failed.");}if(approval_gate_.expired(GetTickCount64()))cancel_approval();process_local();
  uint64_t now=GetTickCount64();auto tick=coordinator_.tick(now);if(tick!=Finish::ignored&&active_){finish_local(tick);clear_active();notice(L"Operation timed out. No automatic retry; review official chat.");if(tick==Finish::review)show_official(true);refresh_controls();}
  if(active_&&started_&&!polling_&&web_){auto stamp=*active_;polling_=true;auto w=weak_from_this();auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([w,stamp](HRESULT hr,LPCWSTR json)->HRESULT{if(auto self=w.lock()){if(!self->active_||*self->active_!=stamp||!self->web_)return S_OK;self->polling_=false;ComPort port(self->coordinator_,self->web_.Get(),self->controller_id_);auto finish=port.complete_poll(stamp,hr,json,GetTickCount64());if(finish==Finish::waiting)return S_OK;
    if(finish==Finish::confirmed&&stamp.operation==uint32_t(Op::send)){if(get_text(self->draft_,8000)==self->submitted_)SetWindowTextW(self->draft_,L"");self->notice(L"Message confirmed by selected personal Dot. Waiting for reply.");}
    else if(finish==Finish::read)self->render_status();else {self->notice(L"Operation not confirmed; review official chat. No retry.");if(finish==Finish::review)self->show_official(true);}
    self->finish_local(finish);self->clear_active();self->next_status_=GetTickCount64()+((finish==Finish::confirmed)?300:3000);self->refresh_controls();}return S_OK;});
   ComPort port(coordinator_,web_.Get(),controller_id_);if(FAILED(port.poll(stamp,cb.Get()))){coordinator_.cancel(stamp,source());finish_local(Finish::refused);clear_active();notice(L"Complete result unavailable. No retry.");refresh_controls();}return;
  }
  if(!active_&&!approval_request_&&exact()&&now>=next_status_){next_status_=now+20000;auto link=coordinator_.snapshot().link;if(link==Link::bound||link==Link::verified)start({official_visible_?Op::status:Op::follow,false,!official_visible_});}
 }
 LRESULT message(UINT m,WPARAM w,LPARAM l){switch(m){case WM_CREATE:return create_controls()?0:-1;case WM_SIZE:layout();return 0;case WM_TIMER:if(w==TICK)timer();return 0;case LocalRequestWake:process_local();return 0;case WM_APP+0x452:if(ownership_.localWanted()&&panel_)place_local(std::wstring(panel_->panel()));return 0;case WM_ERASEBKGND:return DefWindowProcW(window_,m,w,l);
  case WM_COMMAND:if(HIWORD(w)==BN_CLICKED){auto child=reinterpret_cast<HWND>(l);int id=LOWORD(w);
   if(id==APPROVE_YES&&child==approve_yes_)accept_approval(child,HIWORD(w));else if(id==APPROVE_NO&&child==approve_no_)cancel_approval();else if(id==CONNECT&&child==connect_)connect();else if(id==OFFICIAL&&child==official_)show_official(!official_visible_);else if(id==REFRESH&&child==refresh_)start({Op::status});else if(id==LOCAL&&child==local_button_)local_panel(L"chat");
   else if(id==SEND&&child==send_&&IsWindowEnabled(send_)){auto text=get_text(draft_,8000);if(!text.empty()){Action a{Op::send,true,!official_visible_};a.text=std::move(text);start(std::move(a));}}}return 0;
  case WM_CLOSE:if(closing_)return 0;if((active_||local_pending_||local_draft_||!get_text(draft_,8000).empty())&&MessageBoxW(window_,L"An unsent draft or pending action may be lost. Quit Dotty? Submitted actions are never retried.",L"Quit Dotty",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES)return 0;closing_=true;cancel_approval();ownership_.change(dotty_preview::launch::Surface::closed);visual_.destroy();popup_.hide();if(local_)local_->close();popup_.destroy();KillTimer(window_,TICK);shutdown_controller(false);DestroyWindow(window_);return 0;
  case WM_DESTROY:PostQuitMessage(0);return 0;default:return DefWindowProcW(window_,m,w,l);}}
 public:
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
 int hiddenPanelFixture(HINSTANCE i,std::filesystem::path profile){
  hidden_fixture_=true;fixture_profile_=std::move(profile);instance_=i;
  if(fixture_profile_.empty()||GetFileAttributesW(fixture_profile_.c_str())!=INVALID_FILE_ATTRIBUTES)return 2;
  WNDCLASSW c{};c.lpfnWndProc=wndproc;c.hInstance=i;c.lpszClassName=L"DottyHiddenHostLifecycleFixture";c.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));if(!RegisterClassW(&c))return 2;
  window_=CreateWindowExW(WS_EX_NOACTIVATE,c.lpszClassName,L"Hidden Dotty host lifecycle",WS_OVERLAPPEDWINDOW,0,0,760,680,nullptr,nullptr,i,this);
  if(!window_||!initialize_local())return 2;
  auto safe=[&]{auto p=popup_.hwnd();return !IsWindowVisible(window_)&&(!p||!IsWindowVisible(p))&&GetFocus()!=window_&&GetForegroundWindow()!=window_&&(!p||GetFocus()!=p&&GetForegroundWindow()!=p)&&!official_visible_&&!web_;};
  auto pump=[&]{MSG m;while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){if(m.message==WM_QUIT)break;TranslateMessage(&m);DispatchMessageW(&m);}if(local_)local_->poll();poll_layout();};
  auto key=visual_.idleKey(0,0,135,96,false);if(!key||!safe())return 2;
  LocalPreviewPort* first=nullptr;
  struct Case{unsigned hit;const wchar_t* panel;};
  for(auto q:{Case{1,L"chat"},Case{7,L"settings"},Case{5,L"brain"},Case{6,L"coding"},Case{2,L"chat"}}){
   if(local_){panel_->set_panel(L"none");synchronize_local();hide_local();}ownership_.change(dotty_preview::launch::Surface::native);
   auto frame=*key;if(q.hit!=1){frame.phase=1;frame.elapsed=300;}
   auto expected=fixture_opened_+1;if(!visual_.fixtureTap(frame,q.hit)||!safe())return 3;
   auto end=GetTickCount64()+35000;while(fixture_opened_<expected&&!fixture_failed_&&GetTickCount64()<end){pump();if(!safe())return 4;Sleep(10);}
   if(fixture_opened_!=expected||fixture_failed_||!local_||!local_->ready()||panel_->panel()!=q.panel||!ownership_.localRequests()||!safe()){std::wcerr<<L"FAIL host stage "<<panel_stage_<<L" expected "<<q.panel<<L"\n";return 5;}
   if(!first)first=local_.get();else if(first!=local_.get())return 6;
   std::wcout<<L"PASS actual native hit -> host -> DComp hidden "<<q.panel<<L"\n";
  }
  hide_local();if(local_)local_->close();local_.reset();visual_.destroy();popup_.destroy();DestroyWindow(window_);return 0;
 }
#endif
 int run(HINSTANCE i){instance_=i;auto role=owner_.acquire(L"NativePreviewV1",true);if(role==InstanceRole::secondary)return owner_.request_primary(true)?0:2;if(role!=InstanceRole::primary)return 2;
  WNDCLASSW c{};c.lpfnWndProc=wndproc;c.hInstance=i;c.lpszClassName=L"DottyNativePreviewV1";c.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));c.hbrBackground=CreateSolidBrush(RGB(32,27,42));if(!RegisterClassW(&c))return 2;
  window_=CreateWindowExW(0,c.lpszClassName,L"Dotty native preview (no Electron)",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,760,680,nullptr,nullptr,i,this);if(!window_)return 2;
  if(!initialize_local())notice(L"Original local pixel assets unavailable; setup fallback only.");refresh_controls();SetTimer(window_,TICK,200,nullptr);if(panel_){collapse();}else{notice(L"Original local assets could not be initialized. Emergency setup fallback only.");ShowWindow(window_,SW_SHOWNORMAL);}MSG msg{};while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}return int(msg.wParam);
 }
};
}
int WINAPI wWinMain(HINSTANCE i,HINSTANCE,PWSTR,int){
 int argc=0;LPWSTR* argv=CommandLineToArgvW(GetCommandLineW(),&argc);if(!argv)return 2;std::wstring mode=argc==2?argv[1]:L"";LocalFree(argv);
 if(mode!=L"--preview"&&mode!=L"--fixture")return 2;
 winrt::init_apartment(winrt::apartment_type::single_threaded);if(mode==L"--fixture")return run_hidden_fixture();
 // Only --preview creates app window; no official navigation occurs until
 // the explicit native Connect button and exact selected personal Dot URL.
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);if(blood_thread_enter()!=0)return 2;int result=2;{auto app=std::make_shared<PreviewHost>();result=app->run(i);}blood_thread_leave();return result;
}


