#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#include "preview_visual.hpp"
#include "interaction.hpp"
#include "preview_asset_manifest.hpp"
#include "quiet-source-binding.generated.hpp"
#include "local-ui-script.h"
#include <WebView2.h>
#include "build/hit.h"
#include <bcrypt.h>
#include <windowsx.h>
#include <algorithm>
#include <array>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>
namespace dotty_preview {
using namespace dotty;
namespace fs=std::filesystem;
static std::string hash(std::span<const std::uint8_t> data){
 BCRYPT_ALG_HANDLE alg=nullptr;
 if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)return {};
 std::array<std::uint8_t,32> digest{};
 const auto hr=BCryptHash(alg,nullptr,0,const_cast<PUCHAR>(data.data()),static_cast<ULONG>(data.size()),digest.data(),static_cast<ULONG>(digest.size()));
 BCryptCloseAlgorithmProvider(alg,0);
 if(hr<0)return {};
 static constexpr char hex[]="0123456789abcdef";
 std::string out;out.reserve(64);for(auto b:digest){out.push_back(hex[b>>4]);out.push_back(hex[b&15]);}return out;
}
static bool regularNoLink(fs::path const& p,bool directory){
 const auto flags=GetFileAttributesW(p.c_str());
 if(flags==INVALID_FILE_ATTRIBUTES||(flags&FILE_ATTRIBUTE_REPARSE_POINT))return false;
 return bool(flags&FILE_ATTRIBUTE_DIRECTORY)==directory;
}
static std::string_view fileHash(std::string_view name){
 if(name=="manifest.json")return dotty_preview_assets::manifestSha;
 for(auto const& f:dotty_preview_assets::files)if(f.name==name)return f.sha;
 return {};
}
static std::vector<std::uint8_t> readAsset(fs::path const& dir,std::string_view name){
 const auto expected=fileHash(name);
 if(expected.empty()||name.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-.")!=std::string_view::npos||name.find("..")!=std::string_view::npos||!regularNoLink(dir,true))throw std::runtime_error("unverified atlas asset");
 const auto p=dir/fs::path(name);if(!regularNoLink(p,false))throw std::runtime_error("invalid atlas file");
 auto size=fs::file_size(p);if(!size||size>16*1024*1024)throw std::runtime_error("atlas size");
 std::ifstream f(p,std::ios::binary);if(!f)throw std::runtime_error("atlas open");
 std::vector<std::uint8_t> out(static_cast<std::size_t>(size));f.read(reinterpret_cast<char*>(out.data()),static_cast<std::streamsize>(out.size()));
 if(!f||f.peek()!=std::char_traits<char>::eof()||hash(out)!=expected)throw std::runtime_error("atlas hash mismatch");return out;
}
static bool verifyClosed(fs::path const& dir){
 try{
  if(!regularNoLink(dir,true))return false;
  std::size_t count=0;for(auto const& entry:fs::directory_iterator(dir)){
   const auto name=entry.path().filename().string();if(fileHash(name).empty()||!regularNoLink(entry.path(),false))return false;
   (void)readAsset(dir,name);++count;
  }
  return count==std::size(dotty_preview_assets::files)+1;
 }catch(...){return false;}
}

#include "quiet-asset-store.inc"
struct Tile{std::string file;std::uint64_t x,y,w,h;};
struct Record{std::string id,kind;PreviewKey key;Size dim;std::vector<Tile> tiles;};
struct Frame{
 std::vector<std::uint8_t> prem,mask,interactive;
 MemoryDib visualDib,inputDib;
};
class Store{
 fs::path dir_,quietDir_;std::vector<Record> records_,quietRecords_;
public:
 explicit Store(fs::path dir):dir_(std::move(dir)){
  if(!verifyClosed(dir_))throw std::runtime_error("unverified atlas");
  auto raw=readAsset(dir_,"cases.txt");std::istringstream in(std::string(raw.begin(),raw.end()));
  Record r;std::size_t count=0;
  while(in>>r.id>>r.kind>>r.key.avatar>>r.key.theme>>r.key.size>>r.key.dpi>>r.key.phase>>r.key.flags>>r.key.elapsed>>r.dim.w>>r.dim.h>>r.key.source>>count){
   if(count>128||r.id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-")!=std::string::npos||r.key.source!=dotty_preview_assets::sourceToken||find(r.key))throw std::runtime_error("atlas key");
   r.tiles.clear();for(std::size_t i=0;i<count;++i){Tile t;if(!(in>>t.file>>t.x>>t.y>>t.w>>t.h)||fileHash(t.file).empty())throw std::runtime_error("atlas tile");r.tiles.push_back(t);}
   records_.push_back(r);
  }
  if(records_.size()!=13)throw std::runtime_error("unexpected atlas keys");
  // Optional sibling atlas; missing/invalid quiet assets never disable legacy fallback.
  quietDir_=dir_.parent_path()/L"disconnected-quiet-assets";
  bool allowQuiet=dotty_quiet_current::productionEnabled;
#ifdef DOTTY_VISUAL_TAP_FIXTURE
  allowQuiet=true; // isolated hidden frame/tap fixture only
#endif
  if(allowQuiet&&verifyQuietSourceClosure(dir_.parent_path())&&verifyQuietClosed(quietDir_))for(auto const& q:dotty_quiet_current::keys)quietRecords_.push_back({std::string(q.id),"source-quiet",{0,0,q.size,q.dpi,0,q.flags,0,dotty_quiet_current::token},{int(q.w),int(q.h)}, {}});
 }
 const Record* find(PreviewKey k)const{for(auto const& r:records_)if(r.key==k)return &r;for(auto const& r:quietRecords_)if(r.key==k)return &r;return nullptr;}
  std::vector<PreviewKey> keys()const{std::vector<PreviewKey> out;for(auto const& r:records_)out.push_back(r.key);if(dotty_quiet_current::productionEnabled)for(auto const& r:quietRecords_)out.push_back(r.key);return out;}
 std::unique_ptr<Frame> render(PreviewKey k)const{
  const auto* c=find(k);if(!c)return {};
  try{
   std::size_t n=0;if(!layoutBytes(c->dim,n))return {};
   auto f=std::make_unique<Frame>();f->prem.resize(n);f->mask.resize(n/4);f->interactive.resize(n);
   auto sourceAlpha=c->kind=="source-quiet"?readQuietAsset(quietDir_,c->id+".alpha"):readAsset(dir_,c->id+".alpha");auto dom=c->kind=="source-quiet"?readQuietAsset(quietDir_,c->id+".dom"):readAsset(dir_,c->id+".dom");
   if(sourceAlpha.size()!=n||dom.size()!=n/4)return {};
   if(c->kind=="static"){
    if(k.phase!=0||k.dpi!=96)return {};
    auto rgba=readAsset(dir_,c->id+".base");std::vector<std::uint8_t> body(n);
    if(rgba.size()!=n||dotty_avatar_idle_raster(k.avatar,k.theme,k.size,body.data(),n)!=n)return {};
    for(std::size_t j=0;j<n;j+=4){if(body[j+3]==0)continue;if(body[j+3]!=255)return {};for(unsigned ch=0;ch<4;++ch)rgba[j+ch]=body[j+ch];}
    if(!premultiplyRGBA(rgba,f->prem))return {};
   }else if(c->kind=="source-quiet"){
    if(k.source!=dotty_quiet_current::token||k.avatar||k.theme||(k.size!=75&&k.size!=100&&k.size!=125&&k.size!=135)||(k.dpi!=96&&k.dpi!=144)||k.phase||(k.flags&~6u)||k.elapsed||!c->tiles.empty())return {};
    auto scene=readQuietAsset(quietDir_,c->id+".scene.pbgra"),hud=readQuietAsset(quietDir_,c->id+".hud.pbgra");if(scene.size()!=n||hud.size()!=n||std::any_of(hud.begin(),hud.end(),[](auto v){return v!=0;})||dotty_dynamic_compose(scene.data(),n,hud.data(),n,f->prem.data(),n)!=n)return {};
   }else if(c->kind=="dynamic"||c->kind=="source-idle"||c->kind=="source-hover"){
    // The exported fixture-only phase table is an exact asset key verifier.
    // Preview never promotes unsupported phases or guesses missing art.
    if(c->kind=="source-idle"){if(k.avatar!=0||k.theme!=0||k.size!=135||(k.dpi!=96&&k.dpi!=144)||k.phase||k.flags||k.elapsed||!c->tiles.empty())return {};}else if(c->kind=="source-hover"){if(k.avatar||k.theme||k.size!=135||(k.dpi!=96&&k.dpi!=144)||k.phase!=1||k.flags||k.elapsed!=300)return {};}else if(!dotty_exact_phase_key(true,k.source,k.phase,k.avatar,k.theme,k.size,k.dpi,k.flags,k.elapsed))return {};
    auto scene=readAsset(dir_,c->id+".scene.pbgra"),hud=readAsset(dir_,c->id+".hud.pbgra");
    if(scene.size()!=n||hud.size()!=n||dotty_dynamic_compose(scene.data(),n,hud.data(),n,f->prem.data(),n)!=n)return {};
    std::vector<std::uint8_t> occupancy(n/4);
    for(auto const& t:c->tiles){
     if(t.x>=static_cast<unsigned>(c->dim.w)||t.y>=static_cast<unsigned>(c->dim.h)||t.w>static_cast<unsigned>(c->dim.w)-t.x||t.h>static_cast<unsigned>(c->dim.h)-t.y)return {};
     auto data=readAsset(dir_,t.file);for(auto y=t.y;y<t.y+t.h;++y)for(auto x=t.x;x<t.x+t.w;++x){auto at=y*c->dim.w+x;if(occupancy[at])return {};occupancy[at]=1;}
     if(dotty_dynamic_tile(c->dim.w,c->dim.h,t.x,t.y,t.w,t.h,data.data(),data.size(),f->prem.data(),n)!=data.size())return {};
    }
   }else return {};
   if(blood_last_trap_code()!=0)return {};
   for(std::size_t j=0;j<n;j+=4)if(f->prem[j+3]!=sourceAlpha[j+3])return {};
   if(dotty_hit_gate(dom.data(),dom.size(),sourceAlpha.data(),n,f->mask.data(),f->mask.size())!=n/4)return {};
   if(c->kind=="source-quiet"&&(std::none_of(f->mask.begin(),f->mask.end(),[](auto v){return v==1;})||std::any_of(f->mask.begin(),f->mask.end(),[](auto v){return v>1;})))return {};
   std::vector<std::uint8_t> visual(n);
   if(!splitPremultiplied(f->prem,f->mask,visual,f->interactive)||!f->visualDib.create(c->dim)||!f->inputDib.create(c->dim)||
      !f->visualDib.uploadPremultiplied(visual)||!f->inputDib.uploadPremultiplied(f->interactive))return {};
   return f;
  }catch(...){return {};}
 }
};
static bool clampToWork(POINT& p,Size dim) noexcept{
 if(dim.w<=0||dim.h<=0)return false;
 HMONITOR mon=MonitorFromPoint(p,MONITOR_DEFAULTTONEAREST);
 MONITORINFO info{};info.cbSize=sizeof(info);
 if(!mon||!GetMonitorInfoW(mon,&info))return false;
 const auto& w=info.rcWork;
 if(std::int64_t(w.right)-w.left<dim.w||std::int64_t(w.bottom)-w.top<dim.h)return false;
 p.x=static_cast<LONG>(std::clamp(std::int64_t(p.x),std::int64_t(w.left),std::int64_t(w.right)-dim.w));
 p.y=static_cast<LONG>(std::clamp(std::int64_t(p.y),std::int64_t(w.top),std::int64_t(w.bottom)-dim.h));
 return true;
}
// Exact source-derived idle and 300ms hover snapshots only; this is not
// continuous animation parity. Never substitute arbitrary angle/phase/profile.
static bool is_exact_source135(PreviewKey const& key)noexcept{
 return key.source==dotty_preview_assets::sourceToken&&key.avatar==0&&key.theme==0&&key.size==135&&
  (key.dpi==96||key.dpi==144)&&key.flags==0&&((key.phase==0&&key.elapsed==0)||(key.phase==1&&key.elapsed==300));
}
static bool keep_exact_idle_on_passive_hover(PreviewKey const& key)noexcept{return is_exact_source135(key)&&key.phase==0;}
static std::optional<PreviewKey> exact_hover_target(PreviewKey key,bool hover)noexcept{
 if(!is_exact_source135(key))return {};key.phase=hover?1u:0u;key.elapsed=hover?300u:0u;return key;
}
struct PreviewVisualHost::Impl {
 struct WindowCtx{Impl* self{};bool visual{};};
 HINSTANCE module{};HWND visual{},interactive{};WindowCtx visualCtx{this,true},inputCtx{this,false};
 std::unique_ptr<Store> store;std::unique_ptr<Frame> frame;HiddenFixtureHost input;
 Callback callback;PreviewKey key{};RECT bounds{};bool shown{},updating{},registered{},visual_only{};
#ifdef DOTTY_VISUAL_TAP_FIXTURE
 bool fixture_close_request_{};
#endif
 DWORD ownerThread{};uint64_t visual_epoch=1;
 static constexpr UINT HoverGraceTimer=0x44a1;
 static constexpr wchar_t className[]=L"DottyNativePreviewVisualV1";
 void hide()noexcept{
  if(interactive)KillTimer(interactive,HoverGraceTimer);if((shown||frame)&&visual_epoch<UINT64_MAX)++visual_epoch;shown=false;visual_only=false;input.mapReady=false;input.cancel();input.lastTap=false;input.hovered=false;input.events.clear();
  if(interactive&&GetCapture()==interactive)ReleaseCapture();
  if(interactive)ShowWindow(interactive,SW_HIDE);
  if(visual)ShowWindow(visual,SW_HIDE);
  input.mask.clear();input.interactive.clear();frame.reset();
 }
 void dispose()noexcept{
  hide();if(interactive){DestroyWindow(interactive);interactive=nullptr;}if(visual){DestroyWindow(visual);visual=nullptr;}
  if(registered){UnregisterClassW(className,module);registered=false;}store.reset();callback={};ownerThread=0;

 }
 bool swap_exact_hover(bool hover){
  if(!shown||visual_only||updating||input.pressed||!frame||!store||!visual||!interactive)return false;
  auto wanted=exact_hover_target(key,hover);if(!wanted)return false;if(*wanted==key)return true;
  auto r=store->find(*wanted);if(!r||r->dim.w!=bounds.right-bounds.left||r->dim.h!=bounds.bottom-bounds.top||GetDpiForWindow(visual)!=wanted->dpi||GetDpiForWindow(interactive)!=wanted->dpi)return false;
  auto next=store->render(*wanted);if(!next)return false;
  // Same owner HWNDs, pixel bounds and noactivate; no hide/show/focus or
  // pointer capture on passive transition. Commit both DIBs then hit map.
  updating=true;const Point xy{bounds.left,bounds.top};bool ok=next->visualDib.present(visual,xy)&&next->inputDib.present(interactive,xy);
  if(ok){key=*wanted;frame=std::move(next);input.mask=frame->mask;input.interactive=frame->interactive;}
  else {const bool restored=frame->visualDib.present(visual,xy)&&frame->inputDib.present(interactive,xy);if(!restored)hide();}
  updating=false;return ok;
 }
 bool retain(PreviewKey expected,bool fixture){
  if(!shown||visual_only||updating||input.pressed||!frame||!store||!visual||!interactive||GetCurrentThreadId()!=ownerThread||GetCapture()==interactive||GetFocus()==interactive||GetForegroundWindow()==interactive)return false;
  if(fixture){if(IsWindowVisible(visual)||IsWindowVisible(interactive)||GetFocus()==visual||GetForegroundWindow()==visual||key!=expected)return false;}
  else {if(!IsWindowVisible(visual)||!IsWindowVisible(interactive)||GetFocus()==visual||GetForegroundWindow()==visual)return false;if(key!=expected&&(!is_exact_source135(key)||!swap_exact_hover(false)||key!=expected))return false;}
  if(key!=expected||key.phase!=0||key.elapsed!=0)return false;
  KillTimer(interactive,HoverGraceTimer);input.mapReady=false;input.cancel();input.lastTap=false;input.hovered=false;input.events.clear();
  if(GetCapture()==interactive)ReleaseCapture();visual_only=true;if(!fixture)ShowWindow(interactive,SW_HIDE);
  if(IsWindowVisible(interactive)||(!fixture&&!IsWindowVisible(visual))){hide();return false;}return true;
 }
 bool retained(PreviewKey expected,uint64_t epoch,bool fixture)const noexcept{
  if(GetCurrentThreadId()!=ownerThread||!shown||!visual_only||!frame||!visual||!interactive||key!=expected||visual_epoch!=epoch||input.mapReady||input.pressed||IsWindowVisible(interactive)||GetFocus()==interactive||GetForegroundWindow()==interactive||GetFocus()==visual||GetForegroundWindow()==visual)return false;
  if(fixture)return !IsWindowVisible(visual);RECT actual{};return IsWindowVisible(visual)&&GetDpiForWindow(visual)==key.dpi&&GetWindowRect(visual,&actual)&&EqualRect(&actual,&bounds);
 }
 void emit(PreviewIntent intent,bool handoff){
  // Copy callback: owner may synchronously destroy this visual host.
  auto cb=callback;if(handoff)hide();if(cb)cb(intent);
 }
 static LRESULT CALLBACK wnd(HWND w,UINT msg,WPARAM wp,LPARAM lp){
  if(msg==WM_NCCREATE){auto* c=reinterpret_cast<CREATESTRUCTW*>(lp);SetWindowLongPtrW(w,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(c->lpCreateParams));return TRUE;}
  auto* ctx=reinterpret_cast<WindowCtx*>(GetWindowLongPtrW(w,GWLP_USERDATA));if(!ctx||!ctx->self)return DefWindowProcW(w,msg,wp,lp);
  auto* self=ctx->self;
  // Both layered HWNDs are one presentation, not separate apps. A normal
  // Windows close request routes the stamped owner to graceful host quit.
  // Never let DefWindowProc destroy only one half or hide it before refusal.
  if(msg==WM_CLOSE){bool visible=IsWindowVisible(w)!=FALSE;
#ifdef DOTTY_VISUAL_TAP_FIXTURE
   visible=visible||self->fixture_close_request_;
#endif
   if(self->shown&&!self->updating&&visible)self->emit({PreviewIntentKind::Close,0,0,self->visual_epoch,self->key},false);return 0;
  }
  if(msg==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
  if(ctx->visual){if(msg==WM_NCHITTEST)return HTTRANSPARENT;return DefWindowProcW(w,msg,wp,lp);}
  if(msg==WM_DPICHANGED){
   if(self->shown&&!self->updating){self->emit({PreviewIntentKind::UnsupportedDpi},true);}
   return 0;
  }
  if(msg==WM_NCHITTEST)return self->updating||self->visual_only?HTTRANSPARENT:self->input.dispatch(msg,wp,lp);
  if(!self->shown||self->visual_only||self->updating)return DefWindowProcW(w,msg,wp,lp);
  // One bounded owned-window timer bridges the transparent gap between
  // mascot and tools. Actual re-enter cancels it; no global cursor query.
  if(msg==WM_TIMER&&wp==HoverGraceTimer){
   if(self->input.pressed)return 0;
   KillTimer(w,HoverGraceTimer);if(!self->input.hovered)self->swap_exact_hover(false);return 0;
  }
  switch(msg){
   case WM_MOUSEMOVE:{
#ifdef DOTTY_VISUAL_TAP_FIXTURE
    if(IsWindowVisible(w)){
#endif
    TRACKMOUSEEVENT tr{sizeof(tr),TME_LEAVE,w,0};TrackMouseEvent(&tr);
#ifdef DOTTY_VISUAL_TAP_FIXTURE
    }
#endif
    break;
   }
   case WM_LBUTTONDOWN:case WM_LBUTTONUP: self->input.clockMs=GetTickCount64();break;
   case WM_MOUSELEAVE:case WM_RBUTTONUP:case WM_CAPTURECHANGED:case WM_CANCELMODE:break;
   default:return DefWindowProcW(w,msg,wp,lp);
  }
  self->input.dispatch(msg,wp,lp);
  // WS_EX_NOACTIVATE pets cannot require foreground mouse capture for taps:
  // a background HWND may be denied capture, but an ordinary click wholly
  // inside the body or a tool still receives its button-up. Tool taps never
  // capture. Only an actual drag/resize attempts best-effort capture.
  if(msg==WM_MOUSEMOVE&&self->input.pressed&&self->input.moved&&
     (self->input.down==Hit::Body||self->input.down==Hit::Drag||self->input.down==Hit::Resize)&&!GetCapture()){
   SetCapture(w); // denial does not swallow the already typed drag or tap.
  }
  if(msg==WM_MOUSELEAVE&&self->input.pressed&&GetCapture()!=w)self->input.cancel();
  if(msg==WM_LBUTTONUP&&GetCapture()==w)ReleaseCapture();
  auto events=std::move(self->input.events);self->input.events.clear();
  // Prefer owner actions over hover fallback if same pointer message produced both.
  for(auto e:events){
   switch(e.type){
    case Intent::Chat:self->emit({PreviewIntentKind::Chat},false);return 0;
    case Intent::Reply:self->emit({PreviewIntentKind::Reply},false);return 0;
    case Intent::Brain:self->emit({PreviewIntentKind::Brain},false);return 0;
    case Intent::Coding:self->emit({PreviewIntentKind::Coding},false);return 0;
    case Intent::Settings:self->emit({PreviewIntentKind::Settings},false);return 0;
    case Intent::Voice:self->emit({PreviewIntentKind::Voice},false);return 0;
    case Intent::Vision:self->emit({PreviewIntentKind::Vision},false);return 0;
    case Intent::Menu:self->emit({PreviewIntentKind::Menu},false);return 0;
    case Intent::Close:self->emit({PreviewIntentKind::Close,0,0,self->visual_epoch,self->key},false);return 0;
    case Intent::Drag:self->emit({PreviewIntentKind::Drag,e.dx,e.dy},false);return 0;
    case Intent::Resize:self->emit({PreviewIntentKind::Resize,e.dx,e.dy},false);return 0;
    default:break;
   }
  }
  for(auto e:events){
   if(e.type==Intent::HoverEnter&&!self->input.pressed){
    KillTimer(w,HoverGraceTimer);
    // Retain original visible tool controls and exact hit map while the
    // original DComp source prewarms. This is a temporary source snapshot,
    // never the claimed live heart animation. No actual user input in fixture.
#ifdef DOTTY_VISUAL_TAP_FIXTURE
    if(IsWindowVisible(w)){
#endif
    if(is_exact_source135(self->key))self->swap_exact_hover(true);
#ifdef DOTTY_VISUAL_TAP_FIXTURE
    }
#endif
    self->emit({PreviewIntentKind::PetEnter,GET_X_LPARAM(lp),GET_Y_LPARAM(lp),self->visual_epoch,self->key},false);return 0;
   }
   if(e.type==Intent::HoverLeave){
    // Cancel pending local handoff immediately on actual leave, but keep
    // tool picture briefly over transparent gaps for ordinary human clicks.
#ifdef DOTTY_VISUAL_TAP_FIXTURE
    if(IsWindowVisible(w)){
#endif
    if(is_exact_source135(self->key)&&self->key.phase==1)SetTimer(w,HoverGraceTimer,350,nullptr);
#ifdef DOTTY_VISUAL_TAP_FIXTURE
    }
#endif
    self->emit({PreviewIntentKind::PetLeave,0,0,self->visual_epoch,self->key},false);return 0;
   }
  }
  if(msg==WM_LBUTTONDOWN&&self->input.pressed&&self->input.hovered){self->emit({PreviewIntentKind::PetLeave,0,0,self->visual_epoch,self->key},false);return 0;}
  if(msg==WM_MOUSEMOVE&&self->input.hovered&&!self->input.pressed){self->emit({PreviewIntentKind::PetMotion,GET_X_LPARAM(lp),GET_Y_LPARAM(lp),self->visual_epoch,self->key},false);return 0;}
  return 0;
 }
};
PreviewVisualHost::PreviewVisualHost():impl_(std::make_unique<Impl>()){}
PreviewVisualHost::~PreviewVisualHost(){destroy();}
bool PreviewVisualHost::init(HINSTANCE instance,const fs::path& dir,Callback callback){
 if(impl_->ownerThread&&impl_->ownerThread!=GetCurrentThreadId())return false;
 destroy();
 try{
  impl_->store=std::make_unique<Store>(dir);impl_->callback=std::move(callback);impl_->module=instance;
  // Combined native runtime is registered once by the owning entrypoint.
  impl_->ownerThread=GetCurrentThreadId();
  WNDCLASSEXW wc{};wc.cbSize=sizeof(wc);wc.lpfnWndProc=Impl::wnd;wc.hInstance=instance;wc.lpszClassName=Impl::className;wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
  if(!RegisterClassExW(&wc)){destroy();return false;}impl_->registered=true;
  impl_->visual=CreateWindowExW(VisualExStyle,Impl::className,L"Dotty preview visual",PetStyle,0,0,1,1,nullptr,nullptr,instance,&impl_->visualCtx);
  impl_->interactive=CreateWindowExW(InteractiveExStyle,Impl::className,L"Dotty preview input",PetStyle,0,0,1,1,nullptr,nullptr,instance,&impl_->inputCtx);
  if(!impl_->visual||!impl_->interactive){destroy();return false;}return true;
 }catch(...){destroy();return false;}
}
std::vector<PreviewKey> PreviewVisualHost::supportedKeys()const{return impl_->store?impl_->store->keys():std::vector<PreviewKey>{};}
std::optional<PreviewKey> PreviewVisualHost::idleKey(unsigned a,unsigned t,unsigned s,unsigned dpi,bool tools)const{
 PreviewKey k{a,t,s,dpi,0,tools?1u:0u,0,dotty_preview_assets::sourceToken};
 return impl_->store&&impl_->store->find(k)?std::optional<PreviewKey>{k}:std::nullopt;
}
std::optional<PreviewKey> PreviewVisualHost::quietIdleKey(unsigned dpi,bool systemDark)const{return quietIdleKey(135,true,dpi,systemDark);}
std::optional<PreviewKey> PreviewVisualHost::quietIdleKey(unsigned size,bool german,unsigned dpi,bool systemDark)const{
 if(!dotty_quiet_current::productionEnabled)return {};PreviewKey k{0,0,size,dpi,0,(systemDark?2u:0u)|(german?4u:0u),0,dotty_quiet_current::token};return impl_->store&&impl_->store->find(k)?std::optional<PreviewKey>{k}:std::nullopt;
}
#ifdef DOTTY_VISUAL_TAP_FIXTURE
std::optional<PreviewKey> PreviewVisualHost::fixtureQuietKey(unsigned dpi,bool systemDark)const{return fixtureQuietKey(135,true,dpi,systemDark);}
std::optional<PreviewKey> PreviewVisualHost::fixtureQuietKey(unsigned size,bool german,unsigned dpi,bool systemDark)const{
 PreviewKey k{0,0,size,dpi,0,(systemDark?2u:0u)|(german?4u:0u),0,dotty_quiet_current::token};return impl_->store&&impl_->store->find(k)?std::optional<PreviewKey>{k}:std::nullopt;
}
#endif
std::uint64_t PreviewVisualHost::sourceToken()const noexcept{return dotty_preview_assets::sourceToken;}
bool PreviewVisualHost::presentCollapsed(PreviewKey k,POINT pos,bool topmost,bool sampled){
 // Host must relinquish system WebView visual ownership before this call.
 if(GetCurrentThreadId()!=impl_->ownerThread||(!dotty_quiet_current::productionEnabled&&k.source==dotty_quiet_current::token))return false;
 hideAndRelease();
 if(GetCurrentThreadId()!=impl_->ownerThread||!impl_->store||!impl_->visual||!impl_->interactive||(!sampled&&k.phase!=0))return false;
 const auto* r=impl_->store->find(k);if(!r)return false;
 auto f=impl_->store->render(k);if(!f)return false;
 const Size dim=r->dim;if(!clampToWork(pos,dim))return false;impl_->updating=true;
 auto target=topmost?HWND_TOPMOST:HWND_NOTOPMOST;
 bool ok=SetWindowPos(impl_->visual,target,pos.x,pos.y,dim.w,dim.h,SWP_NOACTIVATE|SWP_NOOWNERZORDER)&&
         SetWindowPos(impl_->interactive,target,pos.x,pos.y,dim.w,dim.h,SWP_NOACTIVATE|SWP_NOOWNERZORDER);
 if(ok)ok=GetDpiForWindow(impl_->visual)==k.dpi&&GetDpiForWindow(impl_->interactive)==k.dpi;
 if(ok)ok=f->visualDib.present(impl_->visual,{pos.x,pos.y})&&f->inputDib.present(impl_->interactive,{pos.x,pos.y});
 impl_->updating=false;if(!ok){hideAndRelease();return false;}
 if(impl_->visual_epoch==UINT64_MAX){hideAndRelease();return false;}++impl_->visual_epoch;
 impl_->key=k;impl_->bounds={pos.x,pos.y,pos.x+dim.w,pos.y+dim.h};impl_->frame=std::move(f);
 impl_->input.dimensions=dim;impl_->input.origin={pos.x,pos.y};impl_->input.size=k.size;impl_->input.dpi=k.dpi;
 impl_->input.mask=impl_->frame->mask;impl_->input.interactive=impl_->frame->interactive;impl_->input.mapReady=true;
 impl_->updating=true;
 // These real presentation calls are compiled only in this stage. No test
 // calls presentCollapsed or moves/focuses a real desktop window.
 ShowWindow(impl_->visual,SW_SHOWNOACTIVATE);ShowWindow(impl_->interactive,SW_SHOWNOACTIVATE);
 impl_->updating=false;
 impl_->shown=IsWindowVisible(impl_->visual)&&IsWindowVisible(impl_->interactive)&&GetForegroundWindow()!=impl_->visual&&GetForegroundWindow()!=impl_->interactive&&GetFocus()!=impl_->visual&&GetFocus()!=impl_->interactive;
 if(!impl_->shown){hideAndRelease();return false;}
 return true;
}
bool PreviewVisualHost::moveNoActivate(POINT p){
 if(GetCurrentThreadId()!=impl_->ownerThread||!impl_->shown||impl_->visual_only)return false;
 const int w=impl_->bounds.right-impl_->bounds.left,h=impl_->bounds.bottom-impl_->bounds.top;if(!clampToWork(p,{w,h})){impl_->emit({PreviewIntentKind::UnsupportedDpi},true);return false;}impl_->updating=true;
 bool ok=SetWindowPos(impl_->visual,nullptr,p.x,p.y,0,0,SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOZORDER)&&
         SetWindowPos(impl_->interactive,nullptr,p.x,p.y,0,0,SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOZORDER);
 if(ok)ok=GetDpiForWindow(impl_->visual)==impl_->key.dpi&&GetDpiForWindow(impl_->interactive)==impl_->key.dpi;
 impl_->updating=false;if(!ok){impl_->emit({PreviewIntentKind::UnsupportedDpi},true);return false;}
 // Native source drag deltas are in screen coordinates. Rebase captured
 // client samples when the physical window moves, so movement is not double-counted.
 const int sx=impl_->input.origin.x-p.x,sy=impl_->input.origin.y-p.y;
 if(impl_->input.pressed){impl_->input.first.x+=sx;impl_->input.first.y+=sy;impl_->input.last.x+=sx;impl_->input.last.y+=sy;}
 if(impl_->input.lastTap){impl_->input.tap.x+=sx;impl_->input.tap.y+=sy;}
 impl_->bounds={p.x,p.y,p.x+w,p.y+h};impl_->input.origin={p.x,p.y};return true;
}
bool PreviewVisualHost::suspendInput(PreviewKey expected){return impl_&&impl_->retain(expected,false);}
bool PreviewVisualHost::retainedVisual(PreviewKey expected,uint64_t epoch)const noexcept{return impl_&&impl_->retained(expected,epoch,false);}
void PreviewVisualHost::hideAndRelease()noexcept{if(impl_&&(!impl_->ownerThread||impl_->ownerThread==GetCurrentThreadId()))impl_->hide();}
void PreviewVisualHost::destroy()noexcept{if(impl_&&(!impl_->ownerThread||impl_->ownerThread==GetCurrentThreadId()))impl_->dispose();}
HWND PreviewVisualHost::inputHwnd()const noexcept{return impl_->interactive;}
HWND PreviewVisualHost::visualHwnd()const noexcept{return impl_->visual;}
bool PreviewVisualHost::presented()const noexcept{return impl_->shown;}
RECT PreviewVisualHost::physicalBounds()const noexcept{return impl_->bounds;}
#ifdef DOTTY_VISUAL_TAP_FIXTURE
bool PreviewVisualHost::fixtureTap(PreviewKey key,unsigned hitCode,bool leaveBeforeUp){
 if(!impl_->store||!impl_->interactive||!impl_->visual||IsWindowVisible(impl_->interactive)||IsWindowVisible(impl_->visual)||GetCurrentThreadId()!=impl_->ownerThread)return false;
 auto r=impl_->store->find(key);auto f=impl_->store->render(key);if(!r||!f)return false;
 POINT p{-1,-1};
 // Choose an actual interior source semantic target, not a guessed coordinate.
 for(int y=1;y<r->dim.h-1&&p.x<0;++y)for(int x=1;x<r->dim.w-1;++x){
  bool same=true;for(int j=-1;j<=1;++j)for(int i=-1;i<=1;++i)if(f->mask[(y+j)*r->dim.w+x+i]!=hitCode)same=false;
  if(same){p={x,y};break;}
 }
 if(p.x<0)return false;
 impl_->hide();impl_->key=key;impl_->frame=std::move(f);impl_->shown=true;impl_->updating=false;
 impl_->bounds={0,0,r->dim.w,r->dim.h};impl_->input.dimensions=r->dim;impl_->input.origin={0,0};impl_->input.dpi=key.dpi;impl_->input.size=key.size;impl_->input.mask=impl_->frame->mask;impl_->input.interactive=impl_->frame->interactive;impl_->input.mapReady=true;
 auto hwnd=impl_->interactive;
 // There is no foreground capture opportunity: the actual owned HWND is hidden.
 SendMessageW(hwnd,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(p.x,p.y));
 if(leaveBeforeUp)SendMessageW(hwnd,WM_MOUSELEAVE,0,0);
 SendMessageW(hwnd,WM_LBUTTONUP,0,MAKELPARAM(p.x,p.y));
 bool safe=!IsWindowVisible(hwnd)&&!IsWindowVisible(impl_->visual)&&GetCapture()!=hwnd&&GetFocus()!=hwnd&&GetForegroundWindow()!=hwnd;
 impl_->hide();return safe;
}
bool PreviewVisualHost::fixtureCloseRequest(bool visualWindow){
 if(!impl_->shown||!impl_->visual||!impl_->interactive||IsWindowVisible(impl_->visual)||IsWindowVisible(impl_->interactive)||GetCurrentThreadId()!=impl_->ownerThread)return false;
 auto a=impl_->visual,b=impl_->interactive;impl_->fixture_close_request_=true;SendMessageW(visualWindow?a:b,WM_CLOSE,0,0);impl_->fixture_close_request_=false;
 return IsWindow(a)&&IsWindow(b)&&!IsWindowVisible(a)&&!IsWindowVisible(b)&&GetFocus()!=a&&GetFocus()!=b&&GetForegroundWindow()!=a&&GetForegroundWindow()!=b;
}
bool PreviewVisualHost::fixtureColdFrame(PreviewKey key){
 if(!impl_->store||!impl_->interactive||!impl_->visual||IsWindowVisible(impl_->interactive)||IsWindowVisible(impl_->visual)||GetCurrentThreadId()!=impl_->ownerThread||key.phase!=0||key.elapsed!=0)return false;
 auto r=impl_->store->find(key);auto f=impl_->store->render(key);if(!r||!f)return false;impl_->hide();impl_->key=key;impl_->frame=std::move(f);impl_->shown=true;
 impl_->bounds={0,0,r->dim.w,r->dim.h};impl_->input.dimensions=r->dim;impl_->input.origin={0,0};impl_->input.dpi=key.dpi;impl_->input.size=key.size;impl_->input.mask=impl_->frame->mask;impl_->input.interactive=impl_->frame->interactive;impl_->input.mapReady=true;return true;
}
bool PreviewVisualHost::fixtureSuspendInput(PreviewKey expected){return impl_&&impl_->retain(expected,true);}
bool PreviewVisualHost::fixtureRetainedVisual(PreviewKey expected,uint64_t epoch)const noexcept{return impl_&&impl_->retained(expected,epoch,true);}
bool PreviewVisualHost::fixtureHover(PreviewKey key){
 if(!impl_->store||!impl_->interactive||!impl_->visual||IsWindowVisible(impl_->interactive)||IsWindowVisible(impl_->visual)||GetCurrentThreadId()!=impl_->ownerThread)return false;
 auto r=impl_->store->find(key);auto f=impl_->store->render(key);if(!r||!f)return false;
 POINT p{-1,-1};
 for(int y=1;y<r->dim.h-1&&p.x<0;++y)for(int x=1;x<r->dim.w-1;++x){
  bool same=true;for(int j=-1;j<=1;++j)for(int i=-1;i<=1;++i)if(f->mask[(y+j)*r->dim.w+x+i]!=1)same=false;
  if(same){p={x,y};break;}
 }
 if(p.x<0)return false;impl_->hide();impl_->key=key;impl_->frame=std::move(f);impl_->shown=true;impl_->updating=false;
 impl_->bounds={0,0,r->dim.w,r->dim.h};impl_->input.dimensions=r->dim;impl_->input.origin={0,0};impl_->input.dpi=key.dpi;impl_->input.size=key.size;impl_->input.mask=impl_->frame->mask;impl_->input.interactive=impl_->frame->interactive;impl_->input.mapReady=true;
 auto hwnd=impl_->interactive;auto epoch=impl_->visual_epoch;
 SendMessageW(hwnd,WM_MOUSEMOVE,0,MAKELPARAM(p.x,p.y));if(!ownedHover()||ownedPress()||visualEpoch()!=epoch)return false;
 SendMessageW(hwnd,WM_MOUSEMOVE,0,MAKELPARAM(p.x+1,p.y));if(!ownedHover()||visualEpoch()!=epoch)return false;
 SendMessageW(hwnd,WM_MOUSELEAVE,0,0);bool safe=!ownedHover()&&!ownedPress()&&visualEpoch()==epoch&&!IsWindowVisible(hwnd)&&!IsWindowVisible(impl_->visual)&&GetCapture()!=hwnd&&GetFocus()!=hwnd&&GetForegroundWindow()!=hwnd;
 impl_->hide();return safe;
}
#endif

bool PreviewVisualHost::ownedHover()const noexcept{return impl_&&impl_->shown&&!impl_->visual_only&&impl_->input.hovered&&!impl_->updating;}
bool PreviewVisualHost::ownedPress()const noexcept{return impl_&&impl_->shown&&!impl_->visual_only&&impl_->input.pressed;}
uint64_t PreviewVisualHost::visualEpoch()const noexcept{return impl_?impl_->visual_epoch:0;}

}
