#define _WIN32_WINNT 0x0A00
#include "local-preview-port.hpp"
#include "preview_visual.hpp"
#include "runtime-core.h"
#include "preview-policy.hpp"
#include <wrl.h>
#include <WebView2EnvironmentOptions.h>
#include <shlobj.h>
#include <shellapi.h>
#include <memory>
#include <filesystem>
#include <utility>
#include <cwchar>
using Microsoft::WRL::ComPtr;using Microsoft::WRL::Make;
using namespace dotty_bridge;using namespace dotty_transport;using namespace dotty_controller;using namespace dotty_shell;using namespace dotty_preview;
namespace {
constexpr UINT TICK=1;constexpr int ROUTE=100,CONNECT=101,OFFICIAL=102,REFRESH=103,DRAFT=104,SEND=105,REPLY=106,STATUS=107,LOCAL=108;
std::wstring guid_token(){GUID g{};if(FAILED(CoCreateGuid(&g)))return{};wchar_t text[40]{};if(!StringFromGUID2(g,text,40))return{};std::wstring r;for(wchar_t c:std::wstring_view(text))if(iswxdigit(c))r+=c;return r;}
std::wstring view_source(ICoreWebView2* web){LPWSTR p=nullptr;if(!web||FAILED(web->get_Source(&p))||!p)return{};std::wstring s(p);CoTaskMemFree(p);return s;}
std::wstring get_text(HWND hwnd,size_t limit){int n=GetWindowTextLengthW(hwnd);if(n<0||size_t(n)>limit)return{};std::wstring s(size_t(n)+1,L'\0');if(GetWindowTextW(hwnd,s.data(),n+1)!=n)return{};s.resize(n);return s;}
std::optional<std::wstring> user_data_folder(){
 PWSTR p=nullptr;if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&p))||!p)return{};std::wstring root(p);CoTaskMemFree(p);
 root+=L"\\DottyNativePreview";auto sid=current_owner_sid();if(!sid)return{};OwnerSecurity security;if(!security.create(*sid))return{};
 if(!CreateDirectoryW(root.c_str(),&security.attrs)&&GetLastError()!=ERROR_ALREADY_EXISTS)return{};
 auto safe_dir=[](std::wstring const& f){auto a=GetFileAttributesW(f.c_str());return a!=INVALID_FILE_ATTRIBUTES&&(a&FILE_ATTRIBUTE_DIRECTORY)&&!(a&FILE_ATTRIBUTE_REPARSE_POINT);};
 if(!safe_dir(root))return{};root+=L"\\OfficialWebView2";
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
int run_hidden_fixture(){int r=run_one_hidden_fixture(L"runtime-local-panel-fixture.exe");return r?r:run_one_hidden_fixture(L"preview-local-port-fixture.exe");}
class PreviewHost:public std::enable_shared_from_this<PreviewHost>{
 HWND window_=nullptr,route_=nullptr,connect_=nullptr,official_=nullptr,refresh_=nullptr,draft_=nullptr,send_=nullptr,reply_=nullptr,status_=nullptr,local_button_=nullptr;
 HINSTANCE instance_{};OwnerInstance owner_;Coordinator coordinator_;
 ComPtr<ICoreWebView2Environment> env_;ComPtr<ICoreWebView2Controller> controller_;ComPtr<ICoreWebView2> web_;
 std::optional<SelectedRoute> selected_;std::wstring initial_url_=L"https://chatgpt.com/dots";std::optional<Stamp> active_;std::wstring submitted_;bool official_visible_=false,creating_=false,started_=false,polling_=false,closing_=false,attached_=false;
 uint64_t next_status_=0,controller_id_=0;
 std::shared_ptr<LocalPreviewPort> local_;std::unique_ptr<PanelState> panel_;JsonObject presets_;PreviewVisualHost visual_;
 bool local_visible_=false,local_creating_=false,visual_ok_=false,initial_local_=false,confirming_=false;
 POINT collapsed_pos_{20,20};std::optional<LocalRequest> local_pending_;uint32_t local_pending_gen_=0;std::wstring pending_panel_=L"chat";
 std::filesystem::path module_dir_;std::wstring local_nonce_;
 EventRegistrationToken nav_start_{},nav_done_{},src_change_{},failed_{},permission_{},popup_{},download_{};
 ComPtr<ICoreWebView2_4> web4_;
 static LRESULT CALLBACK wndproc(HWND h,UINT m,WPARAM w,LPARAM l){
  PreviewHost* self=reinterpret_cast<PreviewHost*>(GetWindowLongPtrW(h,GWLP_USERDATA));
  if(m==WM_NCCREATE){auto cs=reinterpret_cast<CREATESTRUCTW*>(l);self=static_cast<PreviewHost*>(cs->lpCreateParams);SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self));self->window_=h;}
  if(self)return self->message(m,w,l);return DefWindowProcW(h,m,w,l);
 }
 void notice(std::wstring const& s){if(status_)SetWindowTextW(status_,s.c_str());}
 Source source()const{return {controller_id_,view_source(web_.Get()),true};}
 bool exact()const{return selected_&&web_&&attached_&&exact_route(view_source(web_.Get()),selected_->id);}
 void refresh_controls(){
  if(!window_)return;auto s=coordinator_.last_status();bool ready=exact()&&s&&s->connected&&s->ready&&s->call==Call::inactive&&!s->draft&&!s->attachments&&!coordinator_.snapshot().review_required&&!active_;
  EnableWindow(send_,ready);EnableWindow(refresh_,exact()&&!active_);EnableWindow(connect_,!creating_&&!active_);EnableWindow(official_,bool(web_));EnableWindow(local_button_,bool(panel_));
 }
 void layout(){if(!window_)return;RECT r{};GetClientRect(window_,&r);int w=(std::max)(r.right-r.left,520L),h=(std::max)(r.bottom-r.top,300L);
  MoveWindow(route_,12,12,w-142,27,TRUE);MoveWindow(connect_,w-124,12,112,27,TRUE);MoveWindow(official_,12,48,180,28,TRUE);MoveWindow(refresh_,200,48,130,28,TRUE);MoveWindow(local_button_,338,48,130,28,TRUE);
  MoveWindow(status_,12,82,w-24,45,TRUE);MoveWindow(draft_,12,h-70,w-112,58,TRUE);MoveWindow(send_,w-92,h-70,80,58,TRUE);MoveWindow(reply_,12,130,w-24,h-211,TRUE);
  if(controller_){RECT b{12,130,w-12,h-81};controller_->put_Bounds(b);}if(local_)local_->bounds(r);
 }
 void show_official(bool show){if(show){visual_.hideAndRelease();if(local_)local_->show(false);local_visible_=false;native_controls(true);ShowWindow(window_,SW_SHOWNOACTIVATE);}official_visible_=show&&bool(controller_);if(controller_)controller_->put_IsVisible(official_visible_);ShowWindow(reply_,official_visible_?SW_HIDE:SW_SHOW);SetWindowTextW(official_,official_visible_?L"Hide official chat":L"Show official chat");layout();}
 HWND child(wchar_t const* cls,wchar_t const* txt,DWORD style,int id,DWORD ex=0){auto h=CreateWindowExW(ex,cls,txt,WS_CHILD|WS_VISIBLE|style,0,0,0,0,window_,reinterpret_cast<HMENU>(INT_PTR(id)),instance_,nullptr);if(h)SendMessageW(h,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),TRUE);return h;}
 bool create_controls(){
  route_=child(L"EDIT",L"",ES_AUTOHSCROLL|WS_TABSTOP,ROUTE,WS_EX_CLIENTEDGE);connect_=child(L"BUTTON",L"Connect Dot",BS_PUSHBUTTON|WS_TABSTOP,CONNECT);
  official_=child(L"BUTTON",L"Show official chat",BS_PUSHBUTTON|WS_TABSTOP,OFFICIAL);refresh_=child(L"BUTTON",L"Check connection",BS_PUSHBUTTON|WS_TABSTOP,REFRESH);local_button_=child(L"BUTTON",L"Open Dotty",BS_PUSHBUTTON|WS_TABSTOP,LOCAL);
  status_=child(L"STATIC",L"Preview: Connect opens official Dot selection. You can also paste your exact personal Dot URL. No account opens before your action.",SS_LEFT,STATUS);
  reply_=child(L"EDIT",L"",ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL,REPLY,WS_EX_CLIENTEDGE);
  draft_=child(L"EDIT",L"",ES_MULTILINE|ES_AUTOVSCROLL|WS_VSCROLL|WS_TABSTOP,DRAFT,WS_EX_CLIENTEDGE);send_=child(L"BUTTON",L"Send",BS_PUSHBUTTON|WS_TABSTOP,SEND);
  if(!route_||!connect_||!official_||!refresh_||!status_||!reply_||!draft_||!send_||!local_button_)return false;
  SendMessageW(route_,EM_SETLIMITTEXT,550,0);SendMessageW(draft_,EM_SETLIMITTEXT,8000,0);SendMessageW(reply_,EM_SETLIMITTEXT,12000,0);refresh_controls();layout();return true;
 }
 void native_controls(bool visible){for(auto h:{route_,connect_,official_,refresh_,status_,draft_,send_,reply_,local_button_})if(h)ShowWindow(h,visible?SW_SHOW:SW_HIDE);}
 static std::wstring read_known(std::filesystem::path const& p,size_t cap){if(!no_link_file(p,false)||std::filesystem::file_size(p)>cap)return{};std::ifstream in(p,std::ios::binary);if(!in)return{};std::string bytes((std::istreambuf_iterator<char>(in)),{});return std::wstring(to_hstring(bytes));}
 bool initialize_local(){try{
  wchar_t name[32768]{};auto n=GetModuleFileNameW(nullptr,name,32768);if(!n||n>=32768)return false;module_dir_=std::filesystem::path(name).parent_path();
  auto seed=read_known(module_dir_/L"preview-state.json",32768),p=read_known(module_dir_/L"synthetic-presets.json",100000);if(seed.empty()||p.empty())return false;
  panel_=std::make_unique<PanelState>(seed);presets_=JsonObject::Parse(hstring(p));auto s=panel_->snapshot();if(s.GetNamedBoolean(L"connected")||s.GetNamedBoolean(L"ready")||!s.GetNamedString(L"reply").empty())return false;
  auto w=weak_from_this();visual_ok_=visual_.init(instance_,module_dir_/L"atlas",[w](PreviewIntent const& intent){if(auto self=w.lock())self->visual_intent(intent);});
  RECT work{};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);collapsed_pos_={work.right-145,work.bottom-180};return true;
 }catch(...){return false;}}
 void synchronize_local(){if(panel_){panel_->synchronize(coordinator_);if(local_&&local_->ready())local_->publish(panel_->snapshot());}}
 void local_reply(LocalRequest const& req,IJsonValue const& answer){if(local_&&local_->ready())local_->respond(req,answer,local_->boundary().generation());}
 void finish_local(Finish f){if(!local_pending_)return;auto req=*local_pending_;local_pending_.reset();if(!local_||!local_->ready()||local_->boundary().generation()!=local_pending_gen_)return;
  auto ok=f==Finish::confirmed||f==Finish::read;IJsonValue result=dotty_local::result(ok,ok?L"Confirmed by selected Dot":L"Operation not confirmed; review official chat. No retry.",ok&&req.op==LocalOp::send);
  if(req.op==LocalOp::choice)result=JsonValue::CreateBooleanValue(ok);
  if(req.op==LocalOp::panel){if(ok&&coordinator_.last_history()){panel_->set_history(*coordinator_.last_history());panel_->set_panel(L"history");}else result=dotty_local::result(false,L"History unavailable");}
  local_->respond(req,result,local_pending_gen_);synchronize_local();
 }
 bool approve(LocalRequest const& req,Permit permit,std::wstring const& prompt){
  if(!local_||!local_->ready()||!local_visible_||confirming_)return false;auto gen=local_->boundary().generation();auto remote=coordinator_.snapshot().generation;
  confirming_=true;int choice=MessageBoxW(window_,prompt.c_str(),L"Dotty native preview – owner confirmation",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2);confirming_=false;
  if(choice!=IDYES||closing_||!local_||!local_->ready()||!local_visible_||local_->boundary().generation()!=gen||coordinator_.snapshot().generation!=remote)return false;
  auto now=GetTickCount64();auto src=local_->source();return local_->boundary().arm(src,permit,now,true)&&local_->boundary().take(src,permit,now);
 }
 void local_panel(std::wstring name){if(!panel_)return;pending_panel_=std::move(name);visual_.hideAndRelease();if(controller_)controller_->put_IsVisible(FALSE);official_visible_=false;ShowWindow(window_,SW_SHOWNOACTIVATE);native_controls(false);local_visible_=true;
  if(local_&&local_->ready()){panel_->set_panel(pending_panel_);synchronize_local();local_->show(true);layout();return;}
  if(local_creating_)return;local_creating_=true;local_=std::make_shared<LocalPreviewPort>();
  auto root=user_data_folder();if(!root){local_creating_=false;local_visible_=false;native_controls(true);notice(L"Could not isolate local panel profile.");return;}
  auto path=std::filesystem::path(*root).parent_path()/L"LocalPanelWebView2";if(!CreateDirectoryW(path.c_str(),nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS){local_creating_=false;local_visible_=false;native_controls(true);return;}if(!no_link_file(path,true)){local_creating_=false;local_visible_=false;native_controls(true);return;}
  local_nonce_=guid_token();auto w=weak_from_this();if(!local_->open(window_,module_dir_/L"ui-assets",path,local_nonce_,[w](bool ok){if(auto self=w.lock()){self->local_creating_=false;if(!ok){self->local_visible_=false;self->native_controls(true);self->notice(L"Original local panel failed; setup fallback only.");return;}self->panel_->set_panel(self->pending_panel_);self->synchronize_local();self->layout();self->local_->show(self->local_visible_);}})){local_creating_=false;local_visible_=false;native_controls(true);notice(L"Original local panel unavailable; setup fallback only.");}
 }
 void collapse(){if(!panel_)return;panel_->set_panel(L"none");synchronize_local();if(local_)local_->show(false);if(controller_)controller_->put_IsVisible(FALSE);local_visible_=official_visible_=false;
  auto p=panel_->snapshot().GetNamedObject(L"preferences");auto a=std::wstring(p.GetNamedString(L"avatarStyle")),t=std::wstring(p.GetNamedString(L"theme"));unsigned avatar=99,theme=99;
  std::array<std::wstring_view,7> av{L"bunny",L"blob",L"robot",L"cat",L"ghost",L"clippy",L"hal"};std::array<std::wstring_view,6> th{L"lilac",L"ocean",L"mint",L"rose",L"amber",L"slate"};for(unsigned i=0;i<av.size();i++)if(a==av[i])avatar=i;for(unsigned i=0;i<th.size();i++)if(t==th[i])theme=i;
  auto size=unsigned(p.GetNamedNumber(L"size",75)),dpi=GetDpiForWindow(window_);bool top=p.GetNamedBoolean(L"avatarTop",true);
  // Only pinned exact native collapsed key; otherwise show original local
  // system WebView avatar. Never show two mascots and never substitute Electron.
  auto key=visual_ok_?visual_.idleKey(avatar,theme,size,dpi,p.GetNamedBoolean(L"hideToolsOnIdle",false)==false):std::nullopt;
  if(!key&&visual_ok_)key=visual_.idleKey(avatar,theme,size,dpi,false);
  if(key&&visual_.presentCollapsed(*key,collapsed_pos_,top)){ShowWindow(window_,SW_HIDE);return;}
  visual_.hideAndRelease();local_visible_=true;ShowWindow(window_,SW_SHOWNOACTIVATE);native_controls(false);if(local_&&local_->ready())local_->show(true);else local_panel(L"none");
 }
 void visual_intent(PreviewIntent intent){switch(intent.kind){case PreviewIntentKind::Chat:local_panel(L"chat");break;case PreviewIntentKind::Reply:local_panel(L"reply");break;case PreviewIntentKind::Brain:local_panel(L"brain");break;case PreviewIntentKind::Coding:local_panel(L"coding");break;case PreviewIntentKind::Settings:local_panel(L"settings");break;
  case PreviewIntentKind::Drag:collapsed_pos_.x+=intent.dx;collapsed_pos_.y+=intent.dy;if(visual_.moveNoActivate(collapsed_pos_)){auto r=visual_.physicalBounds();collapsed_pos_={r.left,r.top};}break;
  case PreviewIntentKind::Close:PostMessageW(window_,WM_CLOSE,0,0);break;
  case PreviewIntentKind::Menu:show_official(true);break;
  case PreviewIntentKind::Vision:case PreviewIntentKind::Voice:local_panel(L"chat");break; // devices remain disabled, original controls show explicit refusal
  default:local_panel(L"none");break;}}
 void process_local(){if(!local_||!local_->ready()||confirming_||closing_)return;auto req=local_->pop();if(!req)return;
  auto deny=[&](std::wstring_view msg){local_reply(*req,dotty_local::result(false,msg));};
  switch(req->op){
   case LocalOp::state:local_reply(*req,panel_->snapshot());break;
   case LocalOp::panel:{auto n=field(req->args,L"name",16);if(n==L"history"){
      if(!active_&&exact()&&approve(*req,Permit::history,L"Read recent history from your selected personal Dot?")){local_pending_=*req;local_pending_gen_=local_->boundary().generation();start({Op::history});if(!active_)finish_local(Finish::refused);}else deny(L"History read not authorized or connection unavailable.");
     }else{panel_->set_panel(n);local_reply(*req,dotty_local::result(true,L"Panel"));synchronize_local();if(n==L"none")collapse();}break;}
   case LocalOp::send:{auto text=field(req->args,L"text",8000);bool reviewable=text.size()<=1000&&std::none_of(text.begin(),text.end(),[](wchar_t c){return (c<32&&c!=L'\r'&&c!=L'\n'&&c!=L'\t')||(c>=127&&c<=159)||(c>=0x202a&&c<=0x202e)||(c>=0x2066&&c<=0x2069);});if(!reviewable){deny(L"Preview confirmation accepts up to 1000 visible characters. Please use official chat for longer or non-visible content.");break;}if(!active_&&exact()&&(panel_->panel()==L"chat"||panel_->panel()==L"reply")&&approve(*req,Permit::send,L"Send this exact message to the selected personal Dot?\n\n"+text)){
     local_pending_=*req;local_pending_gen_=local_->boundary().generation();Action a{Op::send,true,!official_visible_};a.text=text;start(a);if(!active_)finish_local(Finish::refused);
    }else deny(L"Message not sent; no authorization or selected connection.");break;}
   case LocalOp::choice:{auto id=field(req->args,L"id",512),label=field(req->args,L"label",160);auto s=coordinator_.last_status();if(!active_&&s&&s->card&&s->card->id==id&&approve(*req,Permit::choice,L"Select this exact option on the current Dot card?\n\n"+label)){
      auto latest=coordinator_.last_status();if(!latest||!latest->card||latest->card->id!=id){local_reply(*req,JsonValue::CreateBooleanValue(false));break;}local_pending_=*req;local_pending_gen_=local_->boundary().generation();Action a{Op::choice,true,!official_visible_};a.label=label;start(a);if(!active_)finish_local(Finish::refused);
    }else local_reply(*req,JsonValue::CreateBooleanValue(false));break;}
   case LocalOp::save:if(panel_->panel()==L"settings"&&approve(*req,Permit::save,L"Apply these local appearance preferences for this preview session?")&&panel_->save_cosmetic(req->args.GetNamedObject(L"prefs"))){local_reply(*req,panel_->snapshot());synchronize_local();}else deny(L"Settings not saved; storage and permissions are not enabled in preview.");break;
   case LocalOp::brain_state:local_reply(*req,panel_->brain(presets_));break;
   case LocalOp::voices:local_reply(*req,JsonArray{});break;
   case LocalOp::dictate:{JsonObject a;a.Insert(L"ok",JsonValue::CreateBooleanValue(false));a.Insert(L"reason",JsonValue::CreateStringValue(L"engine"));local_reply(*req,a);break;}
   case LocalOp::reply_image:local_reply(*req,JsonValue::CreateNullValue());break;
   case LocalOp::official:local_reply(*req,dotty_local::result(true,L"Official view"));show_official(true);break;
   case LocalOp::close_native:local_reply(*req,dotty_local::result(true,L"Closing"));PostMessageW(window_,WM_CLOSE,0,0);break;
   default:deny(panel_->localized(L"Not available in native preview. No device, file, account or remote action occurred.",L"In der nativen Vorschau nicht verfügbar. Kein Geräte-, Datei-, Konto- oder Fernzugriff."));break;
  }
 }
 void clear_active(){active_.reset();started_=polling_=false;submitted_.clear();}
 void render_status(){auto s=coordinator_.last_status();synchronize_local();if(!s||!s->connected){notice(L"Selected Dot not verified. Open official chat to sign in or correct the URL; no automatic send.");return;}
  SetWindowTextW(reply_,s->assistant_text.c_str());
  if(coordinator_.snapshot().review_required){notice(L"A submitted action is uncertain. Review actual official chat before doing anything else; no retry.");show_official(true);}
  else if(s->card){notice(L"Connected. Choice card available in official chat; preview does not answer cards automatically.");}
  else if(s->draft||s->attachments){notice(L"Connected, but official composer has a draft or attachment. Review it in official chat.");}
  else if(s->busy||s->pending){notice(L"Connected. Dot is working or responding.");}
  else notice(L"Connected to selected personal Dot. Text send only; devices/files/coding are not enabled in preview."); if(!initial_local_&&panel_&&s->connected){initial_local_=true;local_panel(L"chat");}
 }
 void on_navigation(){if(attached_)coordinator_.navigating(controller_id_);finish_local(Finish::review);clear_active();SetWindowTextW(reply_,L"");synchronize_local();refresh_controls();}
 void bind_navigation(){if(closing_||!attached_)return;if(!selected_){auto candidate=selected_route(view_source(web_.Get()));notice(candidate?L"Personal Dot page selected in official UI. Click Connect Dot again to bind it to this preview.":L"Choose your personal Dot in official ChatGPT, then click Connect Dot to confirm.");refresh_controls();return;}auto ok=coordinator_.navigation_complete(source());if(ok){notice(L"Official Dot page loaded. Checking exact personal Dot composer...");next_status_=0;}else notice(L"Official sign-in or another page. Native chat remains disabled until selected exact Dot is verified.");refresh_controls();}
 void shutdown_controller(bool crash){
  finish_local(Finish::review);clear_active();if(attached_){coordinator_.lost(controller_id_,crash);attached_=false;}
  if(web_){web_->remove_NavigationStarting(nav_start_);web_->remove_NavigationCompleted(nav_done_);web_->remove_SourceChanged(src_change_);web_->remove_ProcessFailed(failed_);web_->remove_PermissionRequested(permission_);web_->remove_NewWindowRequested(popup_);if(web4_)web4_->remove_DownloadStarting(download_);}
  if(controller_)controller_->Close();web4_.Reset();web_.Reset();controller_.Reset();env_.Reset();official_visible_=false;creating_=false;refresh_controls();
 }
 void attach_controller(ICoreWebView2Controller* value){
  controller_=value;if(!controller_||FAILED(controller_->get_CoreWebView2(web_.GetAddressOf()))||!web_){shutdown_controller(false);notice(L"WebView2 controller unavailable.");return;}
  ComPtr<ICoreWebView2Settings> settings;if(FAILED(web_->get_Settings(settings.GetAddressOf()))||!settings||FAILED(settings->put_AreHostObjectsAllowed(FALSE))||FAILED(settings->put_IsWebMessageEnabled(FALSE))||FAILED(settings->put_AreDevToolsEnabled(FALSE))){shutdown_controller(false);notice(L"WebView2 isolation setup failed.");return;}
  settings->put_AreDefaultContextMenusEnabled(FALSE);
  auto w=weak_from_this();auto nav=Microsoft::WRL::Callback<ICoreWebView2NavigationStartingEventHandler>([w](ICoreWebView2*,ICoreWebView2NavigationStartingEventArgs* e)->HRESULT{if(auto self=w.lock()){
    LPWSTR p=nullptr;if(FAILED(e->get_Uri(&p))||!p)return e->put_Cancel(TRUE);std::wstring url(p);CoTaskMemFree(p);
    if(!allowed_official_navigation(url)){self->notice(L"External navigation blocked in preview. Only direct official sign-in and ChatGPT are allowed.");return e->put_Cancel(TRUE);}self->on_navigation();}return S_OK;});
  auto done=Microsoft::WRL::Callback<ICoreWebView2NavigationCompletedEventHandler>([w](ICoreWebView2*,ICoreWebView2NavigationCompletedEventArgs* e)->HRESULT{if(auto self=w.lock()){BOOL ok=FALSE;e->get_IsSuccess(&ok);if(ok)self->bind_navigation();else self->notice(L"Official navigation failed. Use Connect Dot again; no action retried.");}return S_OK;});
  auto changed=Microsoft::WRL::Callback<ICoreWebView2SourceChangedEventHandler>([w](ICoreWebView2*,ICoreWebView2SourceChangedEventArgs* e)->HRESULT{if(auto self=w.lock()){BOOL new_doc=TRUE;if(SUCCEEDED(e->get_IsNewDocument(&new_doc))&&!new_doc){self->on_navigation();self->bind_navigation();}}return S_OK;});
  auto failed=Microsoft::WRL::Callback<ICoreWebView2ProcessFailedEventHandler>([w](ICoreWebView2*,ICoreWebView2ProcessFailedEventArgs*)->HRESULT{if(auto self=w.lock()){self->shutdown_controller(true);self->notice(L"WebView2 process lost. Any uncertain action requires official review; reconnect manually.");}return S_OK;});
  auto perm=Microsoft::WRL::Callback<ICoreWebView2PermissionRequestedEventHandler>([](ICoreWebView2*,ICoreWebView2PermissionRequestedEventArgs* e)->HRESULT{return e->put_State(COREWEBVIEW2_PERMISSION_STATE_DENY);});
  auto pop=Microsoft::WRL::Callback<ICoreWebView2NewWindowRequestedEventHandler>([](ICoreWebView2*,ICoreWebView2NewWindowRequestedEventArgs* e)->HRESULT{return e->put_Handled(TRUE);});
  auto dl=Microsoft::WRL::Callback<ICoreWebView2DownloadStartingEventHandler>([](ICoreWebView2*,ICoreWebView2DownloadStartingEventArgs* e)->HRESULT{e->put_Handled(TRUE);return e->put_Cancel(TRUE);});
  if(FAILED(web_->add_NavigationStarting(nav.Get(),&nav_start_))||FAILED(web_->add_NavigationCompleted(done.Get(),&nav_done_))||FAILED(web_->add_SourceChanged(changed.Get(),&src_change_))||FAILED(web_->add_ProcessFailed(failed.Get(),&failed_))||FAILED(web_->add_PermissionRequested(perm.Get(),&permission_))||FAILED(web_->add_NewWindowRequested(pop.Get(),&popup_))||FAILED(web_.As(&web4_))||FAILED(web4_->add_DownloadStarting(dl.Get(),&download_))){shutdown_controller(false);notice(L"Required native WebView2 boundary could not be installed.");return;}
  if(!coordinator_.attach(++controller_id_,guid_token())){shutdown_controller(false);notice(L"Controller isolation binding failed.");return;}
  attached_=true;creating_=false;show_official(true);refresh_controls();
  if(FAILED(web_->Navigate(initial_url_.c_str())))notice(L"Official navigation request failed.");
 }
 void open_controller(){
  if(creating_||closing_)return;auto path=user_data_folder();if(!path){notice(L"Could not initialize separate preview profile.");return;}creating_=true;refresh_controls();notice(L"Opening separate native WebView2 preview profile...");
  auto w=weak_from_this();auto cb=Microsoft::WRL::Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>([w](HRESULT hr,ICoreWebView2Environment* e)->HRESULT{if(auto self=w.lock()){if(self->closing_)return S_OK;if(FAILED(hr)||!e){self->creating_=false;self->refresh_controls();self->notice(L"Installed WebView2 runtime unavailable.");return S_OK;}self->env_=e;
   auto c=Microsoft::WRL::Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>([w](HRESULT h,ICoreWebView2Controller* v)->HRESULT{if(auto host=w.lock()){if(host->closing_){if(v)v->Close();return S_OK;}if(FAILED(h)||!v){host->creating_=false;host->refresh_controls();host->notice(L"WebView2 controller creation failed.");return S_OK;}host->attach_controller(v);}return S_OK;});
   if(FAILED(e->CreateCoreWebView2Controller(self->window_,c.Get()))){self->creating_=false;self->refresh_controls();self->notice(L"WebView2 controller initialization failed.");}}
   return S_OK;});
  auto opts=Make<CoreWebView2EnvironmentOptions>();if(FAILED(CreateCoreWebView2EnvironmentWithOptions(nullptr,path->c_str(),opts.Get(),cb.Get()))){creating_=false;refresh_controls();notice(L"WebView2 environment initialization failed.");}
 }
 void connect(){if(creating_||active_)return;auto pasted=get_text(route_,550);std::optional<SelectedRoute> r;
  if(pasted.empty()&&web_)r=selected_route(view_source(web_.Get()));else if(!pasted.empty())r=selected_route(pasted);
  if(!pasted.empty()&&!r){notice(L"Paste an exact HTTPS personal Dot URL, not overview/settings or another website.");return;}
  if(!r){if(selected_){notice(L"To change Dot, select a new exact personal Dot URL in official ChatGPT and click Connect.");show_official(true);return;}initial_url_=L"https://chatgpt.com/dots";if(web_){show_official(true);if(FAILED(web_->Navigate(initial_url_.c_str())))notice(L"Official Dot chooser navigation failed.");}else open_controller();return;}
  if(!coordinator_.select(r->id,true)){notice(L"Invalid selected Dot route.");return;}selected_=*r;initial_url_=r->url;SetWindowTextW(reply_,L"");
  // User's explicit second click on an exact current personal Dot binds it;
  // do not infer selection from page history, cookies or unsolicited URL changes.
  if(web_){show_official(true);if(view_source(web_.Get())==selected_->url){bind_navigation();}else if(FAILED(web_->Navigate(initial_url_.c_str())))notice(L"Official navigation failed.");}else open_controller();
 }
 void start(Action a){if(!exact()||active_||closing_)return;auto b=coordinator_.begin(a,source(),GetTickCount64());if(!b.command){if(a.op==Op::send){notice(L"Send refused by selected Dot guard. Review official composer; not retried.");show_official(true);}refresh_controls();return;}
  auto stamp=b.command->stamp;active_=stamp;started_=polling_=false;if(a.op==Op::send)submitted_=a.text;refresh_controls();
  auto w=weak_from_this();auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([w,stamp](HRESULT hr,LPCWSTR json)->HRESULT{if(auto self=w.lock()){if(!self->active_||*self->active_!=stamp)return S_OK;if(FAILED(hr)||!json||std::wstring_view(json)!=L"true"){self->coordinator_.cancel(stamp,self->source());self->finish_local(Finish::refused);self->clear_active();self->notice(L"Operation not confirmed. No automatic retry.");self->refresh_controls();}else self->started_=true;}return S_OK;});
  ComPort port(coordinator_,web_.Get(),controller_id_);if(FAILED(port.start(stamp,cb.Get()))){clear_active();notice(L"Selected route or operation guard refused. No retry.");refresh_controls();}
 }
 void timer(){if(owner_.consume_wake())ShowWindow(window_,SW_SHOWNOACTIVATE);if(closing_||confirming_)return;process_local();
  uint64_t now=GetTickCount64();auto tick=coordinator_.tick(now);if(tick!=Finish::ignored&&active_){finish_local(tick);clear_active();notice(L"Operation timed out. No automatic retry; review official chat.");if(tick==Finish::review)show_official(true);refresh_controls();}
  if(active_&&started_&&!polling_&&web_){auto stamp=*active_;polling_=true;auto w=weak_from_this();auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([w,stamp](HRESULT hr,LPCWSTR json)->HRESULT{if(auto self=w.lock()){if(!self->active_||*self->active_!=stamp||!self->web_)return S_OK;self->polling_=false;ComPort port(self->coordinator_,self->web_.Get(),self->controller_id_);auto finish=port.complete_poll(stamp,hr,json,GetTickCount64());if(finish==Finish::waiting)return S_OK;
    if(finish==Finish::confirmed&&stamp.operation==uint32_t(Op::send)){if(get_text(self->draft_,8000)==self->submitted_)SetWindowTextW(self->draft_,L"");self->notice(L"Message confirmed by selected personal Dot. Waiting for reply.");}
    else if(finish==Finish::read)self->render_status();else {self->notice(L"Operation not confirmed; review official chat. No retry.");if(finish==Finish::review)self->show_official(true);}
    self->finish_local(finish);self->clear_active();self->next_status_=GetTickCount64()+((finish==Finish::confirmed)?300:3000);self->refresh_controls();}return S_OK;});
   ComPort port(coordinator_,web_.Get(),controller_id_);if(FAILED(port.poll(stamp,cb.Get()))){coordinator_.cancel(stamp,source());finish_local(Finish::refused);clear_active();notice(L"Complete result unavailable. No retry.");refresh_controls();}return;
  }
  if(!active_&&exact()&&now>=next_status_){next_status_=now+20000;auto link=coordinator_.snapshot().link;if(link==Link::bound||link==Link::verified)start({Op::status});}
 }
 LRESULT message(UINT m,WPARAM w,LPARAM l){switch(m){case WM_CREATE:return create_controls()?0:-1;case WM_SIZE:layout();return 0;case WM_TIMER:if(w==TICK)timer();return 0;
  case WM_COMMAND:if(HIWORD(w)==BN_CLICKED){auto child=reinterpret_cast<HWND>(l);int id=LOWORD(w);
   if(id==CONNECT&&child==connect_)connect();else if(id==OFFICIAL&&child==official_)show_official(!official_visible_);else if(id==REFRESH&&child==refresh_)start({Op::status});else if(id==LOCAL&&child==local_button_)local_panel(L"chat");
   else if(id==SEND&&child==send_&&IsWindowEnabled(send_)){auto text=get_text(draft_,8000);if(!text.empty()){Action a{Op::send,true,!official_visible_};a.text=std::move(text);start(std::move(a));}}}return 0;
  case WM_CLOSE:closing_=true;visual_.destroy();if(local_)local_->close();KillTimer(window_,TICK);shutdown_controller(false);DestroyWindow(window_);return 0;
  case WM_DESTROY:PostQuitMessage(0);return 0;default:return DefWindowProcW(window_,m,w,l);}}
 public:
 int run(HINSTANCE i){instance_=i;auto role=owner_.acquire(L"NativePreviewV1",true);if(role==InstanceRole::secondary)return owner_.request_primary(true)?0:2;if(role!=InstanceRole::primary)return 2;
  WNDCLASSW c{};c.lpfnWndProc=wndproc;c.hInstance=i;c.lpszClassName=L"DottyNativePreviewV1";c.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));c.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_WINDOW+1);if(!RegisterClassW(&c))return 2;
  window_=CreateWindowExW(0,c.lpszClassName,L"Dotty native preview (no Electron)",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,760,680,nullptr,nullptr,i,this);if(!window_)return 2;
  if(!initialize_local())notice(L"Original local pixel assets unavailable; setup fallback only.");refresh_controls();SetTimer(window_,TICK,200,nullptr);ShowWindow(window_,SW_SHOWNORMAL);MSG msg{};while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}return int(msg.wParam);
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
