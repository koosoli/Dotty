#pragma once
// Native app-owned local system WebView. No synthetic source mapping, external
// content, private APIs, host objects or remote-account cookies in this view.
#include "local-panel.cpp"
#include "card-frame-cache.hpp"
#include "runtime-core.h"
#include "reply-fit.hpp"
#include "motion-source-probe.hpp"
#include "manual-gesture.hpp"
#include "receive-intent.hpp"
#include "open-focus-admission.hpp"
#include "hop-hold-gate.hpp"
#include "local-retirement.hpp"
#include "webview_permission.cpp"
#include <wrl.h>
#include <dcomp.h>
#include "composition-surface.hpp"
#include <cmath>
#include <WebView2EnvironmentOptions.h>
#include <filesystem>
#include <memory>
#include <fstream>
#include <functional>
namespace dotty_preview {
using Microsoft::WRL::ComPtr;using Microsoft::WRL::Make;
using namespace dotty_local;using namespace dotty_bridge;
inline constexpr UINT LocalRequestWake=WM_APP+0x451;
static constexpr std::wstring_view local_files[]={L"avatar.html",L"avatar.css",L"avatar.js",L"sound-presets.js",L"navigation.js",L"film.js",L"scene.js",L"protocol.js",L"fonts/DottyPixels.ttf"};
inline bool local_resource(std::wstring_view url){for(auto f:local_files)if(url==std::wstring(L"https://dotty-ui.invalid/")+std::wstring(f))return true;return false;}
inline bool no_link_file(std::filesystem::path const& p,bool directory){auto a=GetFileAttributesW(p.c_str());return a!=INVALID_FILE_ATTRIBUTES&&!(a&FILE_ATTRIBUTE_REPARSE_POINT)&&bool(a&FILE_ATTRIBUTE_DIRECTORY)==directory;}
inline bool local_assets_ok(std::filesystem::path const& p){
 if(!no_link_file(p,true)||!no_link_file(p/L"fonts",true))return false;
 for(auto f:local_files)if(!no_link_file(p/std::wstring(f),false))return false;
 // Only closed local source assets may be mapped. No app/project/profile file.
 try{size_t count=0;for(auto const& entry:std::filesystem::recursive_directory_iterator(p)){if(entry.is_directory()){if(entry.path()!=p/L"fonts"||!no_link_file(entry.path(),true))return false;continue;}auto rel=entry.path().lexically_relative(p).generic_wstring();bool ok=false;for(auto f:local_files)ok|=rel==f;if(!ok||!no_link_file(entry.path(),false)||++count>std::size(local_files))return false;}return count==std::size(local_files);}catch(...){return false;}
}
inline std::wstring local_read_source(ICoreWebView2* w){LPWSTR p=nullptr;if(!w||FAILED(w->get_Source(&p))||!p)return{};std::wstring s(p);CoTaskMemFree(p);return s;}
class LocalPreviewPort:public std::enable_shared_from_this<LocalPreviewPort>{
 LocalBoundary boundary_;ComPtr<ICoreWebView2Environment> env_;ComPtr<ICoreWebView2Controller> ctl_;ComPtr<ICoreWebView2> web_;ComPtr<ICoreWebView2_4> web4_;
 ComPtr<ICoreWebView2CompositionController> composition_;ComPtr<IDCompositionDevice> dcomp_;ComPtr<IDCompositionTarget> target_;ComPtr<IDCompositionVisual> root_visual_;
 HWND hwnd_{};bool building_=false,ready_=false,closed_=false,first_navigation_=true;uint32_t generation_=0;std::wstring owner_;std::filesystem::path assets_,profile_;RECT bounds_{};
 std::shared_ptr<dotty_official_permission::PermissionEvents> deny_events_;bool deny_fault_=false,begin_nav_=false;uint64_t deny_deadline_=0;std::function<void(bool)> callback_;EventRegistrationToken nav_{},done_{},frame_{},message_{},resource_{},permission_{},popup_{},download_{},failed_{},got_focus_{},lost_focus_{};
 std::function<void(bool)> focus_changed_;std::function<void(bool)> manual_enter_;EventRegistrationToken accelerator_{};bool accelerator_bound_=false;bool got_focus_bound_=false,lost_focus_bound_=false;bool observed_focus_=false;
 const wchar_t* stage_=L"preflight";uint32_t executing_{};
 // Private fixed-script accounting only; no new renderer or external API.
 HRESULT executeTracked(const wchar_t* code,ICoreWebView2ExecuteScriptCompletedHandler* callback){
  if(!web_||!code||!callback||executing_>=64)return E_FAIL;auto weak=weak_from_this();ComPtr<ICoreWebView2ExecuteScriptCompletedHandler> inner(callback);++executing_;
  auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([weak,inner](HRESULT hr,LPCWSTR json)->HRESULT{if(auto self=weak.lock();self&&self->executing_)--self->executing_;return inner->Invoke(hr,json);});
  auto hr=web_->ExecuteScript(code,cb.Get());if(FAILED(hr)&&executing_)--executing_;return hr;
 }
 void notify(bool ok){if(callback_)callback_(ok);}
 public:
 const wchar_t* stage()const noexcept{return stage_;}
 bool compositionReady()const {return composition_&&dcomp_&&target_&&root_visual_;}
 bool hidden()const {BOOL visible=TRUE;return ctl_&&SUCCEEDED(ctl_->get_IsVisible(&visible))&&!visible;}
#ifdef DOTTY_PREVIEW_FIXTURE
 // Fixed hidden-fixture-only DOM checks. Production cannot invoke arbitrary JS
 // or these probes; they are not exported or compiled into PreviewHost.
 bool probe_de135(bool chat,std::function<void(bool)> done){if(!ready()||!hidden())return false;
  const wchar_t* code=chat?LR"((()=>{const p=document.querySelector('.panel'),m=document.querySelector('.mascot-wrap'),b=document.querySelector('#connect-dot'),r=m.getBoundingClientRect(),q=p.getBoundingClientRect();return document.documentElement.lang==='de'&&document.body.dataset.panel==='chat'&&document.body.dataset.avatar==='bunny'&&document.body.dataset.theme==='lilac'&&Math.abs(Number(document.body.style.getPropertyValue('--mascot-scale'))-1.35)<.001&&!b.hidden&&b.textContent.includes('Mit ChatGPT verbinden')&&getComputedStyle(p).display!=='none'&&q.height>180&&q.bottom<=innerHeight+1&&r.bottom<=innerHeight+1&&r.right<=innerWidth+1;})())":LR"((()=>{const p=document.querySelector('.panel'),m=document.querySelector('.mascot-wrap'),r=m.getBoundingClientRect();return document.documentElement.lang==='de'&&document.body.dataset.panel==='none'&&document.body.dataset.avatar==='bunny'&&document.body.dataset.theme==='lilac'&&Math.abs(Number(document.body.style.getPropertyValue('--mascot-scale'))-1.35)<.001&&getComputedStyle(p).display==='none'&&r.width>180&&r.height>245&&r.left>=-1&&r.top>=-1&&r.bottom<=innerHeight+1&&r.right<=innerWidth+1;})())";
  auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{done(SUCCEEDED(hr)&&json&&std::wstring_view(json)==L"true");return S_OK;});return SUCCEEDED(executeTracked(code,cb.Get()));}
 bool fixture_layout_details(std::function<void(std::wstring)> done){if(!ready()||!hidden())return false;auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{done(SUCCEEDED(hr)&&json?std::wstring(json):L"failed");return S_OK;});return SUCCEEDED(executeTracked(L"JSON.stringify({lang:document.documentElement.lang,panel:document.body.dataset.panel,avatar:document.body.dataset.avatar,theme:document.body.dataset.theme,scale:document.body.style.getPropertyValue('--mascot-scale'),inner:[innerWidth,innerHeight],mascot:document.querySelector('.mascot-wrap').getBoundingClientRect().toJSON(),panelRect:document.querySelector('.panel').getBoundingClientRect().toJSON(),button:document.querySelector('#connect-dot').textContent,hidden:document.querySelector('#connect-dot').hidden,display:getComputedStyle(document.querySelector('.panel')).display})",cb.Get()));}
 bool click_connect_fixture(std::function<void(bool)> done){if(!ready()||!hidden())return false;auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{done(SUCCEEDED(hr)&&json&&std::wstring_view(json)==L"true");return S_OK;});return SUCCEEDED(executeTracked(L"(()=>{const b=document.querySelector('#connect-dot');if(!b||b.hidden)return false;b.click();return true})()",cb.Get()));}
#endif
 // Fixed source-only geometry contract, never arbitrary renderer eval. No
 // screenshots or desktop input. Rectangles are conservative hit regions for
 // expanded local panels; the exact native collapsed key has pixel hit masks.
 struct Layout {std::array<RECT,8> regions{};unsigned count=0;uint64_t epoch=0,appliedRevision=0;uint32_t appliedSequence=0;std::optional<dotty_reply::FitMeasurement> fit;std::optional<dotty_manual::Rect> manualRect,closeRect;dotty_receive_intent::SourcePlan receiveIntents;std::array<std::optional<dotty_preview::focus::Rect>,2> openRects{};bool manualInputFocused=false,hitSettled=false;bool editing=false,hovered=false,dialog=false,focused=false;};
 bool sourceLayout(std::wstring panel,uint64_t epoch,std::function<void(std::optional<Layout>)> done){
  if(!ready()||!composition_||!epoch)return false;
  auto weak=weak_from_this();auto generation=boundary_.generation();auto expected=bounds_;
  constexpr wchar_t script[]=LR"((()=>{const visible=n=>{if(!n||n.hidden)return false;const s=getComputedStyle(n),r=n.getBoundingClientRect();return s.display!=='none'&&s.visibility!=='hidden'&&r.width>0&&r.height>0;};const panelNode=document.querySelector('.panel');let inverse=null,hitSettled=true;
 if(visible(panelNode)){try{const cs=getComputedStyle(panelNode),m=new DOMMatrixReadOnly(cs.transform==='none'?'matrix(1,0,0,1,0,0)':cs.transform),o=cs.transformOrigin.split(' ').map(parseFloat),r=panelNode.getBoundingClientRect();hitSettled=Math.abs(m.a-1)<.0001&&Math.abs(m.d-1)<.0001&&Math.abs(m.e)<.01&&Math.abs(m.f)<.01;if(m.is2D&&Math.abs(m.b)<.0001&&Math.abs(m.c)<.0001&&m.a>=.8&&m.a<=1.2&&m.d>=.8&&m.d<=1.2&&Math.abs(m.e)<=32&&Math.abs(m.f)<=32&&o.length>=2&&o.slice(0,2).every(Number.isFinite)){inverse={x:r.left-o[0]*(1-m.a)-m.e,y:r.top-o[1]*(1-m.d)-m.f,l:r.left,t:r.top,sx:m.a,sy:m.d};}}catch{hitSettled=false;}}
 const finalRect=(n,r)=>inverse&&panelNode.contains(n)?{left:inverse.x+(r.left-inverse.l)/inverse.sx,top:inverse.y+(r.top-inverse.t)/inverse.sy,right:inverse.x+(r.right-inverse.l)/inverse.sx,bottom:inverse.y+(r.bottom-inverse.t)/inverse.sy}:r;
 const rects=[];for(const selector of ['.panel','.mascot-wrap','dialog[open]']){const n=document.querySelector(selector);if(!visible(n))continue;const r=n.getBoundingClientRect();let f=n===panelNode?finalRect(n,r):r;if(selector==='.mascot-wrap'&&typeof activeHop!=='undefined'&&activeHop){try{const m=new DOMMatrixReadOnly(getComputedStyle(n).transform),scale=Math.max(.5,Math.min(1.5,(Number(s?.preferences?.size)||75)/100));if(m.is2D&&Math.abs(m.a-1)<.0001&&Math.abs(m.d-1)<.0001&&Math.abs(m.b)<.0001&&Math.abs(m.c)<.0001)f={left:r.left-m.m41*scale,top:r.top-m.m42*scale,right:r.right-m.m41*scale,bottom:r.bottom-m.m42*scale};}catch{}}rects.push([Math.max(0,Math.min(r.left,f.left)),Math.max(0,Math.min(r.top,f.top)),Math.min(innerWidth,Math.max(r.right,f.right)),Math.min(innerHeight,Math.max(r.bottom,f.bottom))]);}const panel=document.body.dataset.panel;if(typeof activeHop!=='undefined'&&activeHop)hitSettled=false;let fit=null;
 const editing=[...document.querySelectorAll('textarea,input[type=text]')].some(e=>e.getClientRects().length&&e.value.trim());
 const hovered=!!document.querySelector('.panel:hover'),dialog=!!document.querySelector('dialog[open]');
 if((panel==='reply'||panel==='peek')&&document.body.dataset.fading!=='true'){
  const el=document.getElementById(panel==='reply'?'reply':'peek-text');
  if(el&&el.clientHeight>=12){let h=el.scrollHeight;try{const range=document.createRange();range.selectNodeContents(el);const b=range.getBoundingClientRect(),cs=getComputedStyle(el);h=Math.ceil(b.height+parseFloat(cs.paddingTop||0)+parseFloat(cs.paddingBottom||0));if(el.scrollHeight>el.clientHeight+1)h=Math.max(h,el.scrollHeight);}catch{}fit={viewport:el.clientHeight,content:h};}
 }
 let action=null,inputFocused=false;const button=panel==='chat'?document.getElementById('send-chat'):panel==='reply'?document.getElementById('send-reply'):panel==='settings'?document.querySelector('#settings-form button[type=submit][data-i18n=save]'):null;const input=panel==='chat'?document.getElementById('chat-input'):panel==='reply'?document.getElementById('reply-input'):null;
 if(visible(button)&&!dialog){const r=finalRect(button,button.getBoundingClientRect());action=[r.left,r.top,r.right,r.bottom];}inputFocused=!!(visible(input)&&!input.disabled&&document.activeElement===input&&!dialog);
 let closeAction=null;const closeButton=panel==='peek'?document.getElementById('peek-dismiss'):panel!=='none'?document.getElementById('collapse'):null;if(visible(closeButton)&&!dialog){const r=finalRect(closeButton,closeButton.getBoundingClientRect());closeAction=[r.left,r.top,r.right,r.bottom];}
 const intentRect=(n,allowDisabled=false)=>{if(dialog||!visible(n)||(!allowDisabled&&n.disabled))return null;const r=finalRect(n,n.getBoundingClientRect());return [r.left,r.top,r.right,r.bottom];};
 const historyIntent=panel==='chat'||panel==='reply'?intentRect(document.getElementById(panel+'-history')):null;
 const choices=[];const bar=['chat','reply','peek'].includes(panel)?document.getElementById(panel+'-languages'):null;
 if(visible(bar)&&bar.children.length<=8){for(const node of bar.children){const rect=node.tagName==='BUTTON'&&intentRect(node,true);const label=node.textContent;if(!rect||typeof label!=='string'||!label||label.length>160){choices.length=0;break;}choices.push({label,rect});}}
 const openRect=id=>{const n=document.getElementById(id);if(dialog||!visible(n)||n.disabled)return null;const r=n.getBoundingClientRect();return [r.left,r.top,r.right,r.bottom];};const openBody=openRect('mascot'),openWrite=openRect('write-btn');
 return {panel,w:innerWidth,h:innerHeight,dpr:devicePixelRatio,rects,fit,editing,hovered,dialog,focused:document.hasFocus(),action,inputFocused,closeAction,openBody,openWrite,historyIntent,choices,hitSettled,appliedSequence:Number(document.body.dataset.replySequence||0),appliedRevision:Number(document.body.dataset.replyRevision||0)};})())";
  auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([weak,generation,expected,panel=std::move(panel),epoch,done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{
   std::optional<Layout> result;
   if(auto self=weak.lock();self&&SUCCEEDED(hr)&&json&&self->ready()&&self->boundary_.generation()==generation&&EqualRect(&expected,&self->bounds_)){
    try{
     auto q=JsonObject::Parse(hstring(json));auto width=q.GetNamedNumber(L"w"),height=q.GetNamedNumber(L"h"),dpr=q.GetNamedNumber(L"dpr");
     const double pw=expected.right-expected.left,ph=expected.bottom-expected.top;
     if(q.GetNamedString(L"panel")==panel&&std::isfinite(width)&&std::isfinite(height)&&std::isfinite(dpr)&&width>0&&height>0&&dpr>=.5&&dpr<=8&&std::abs(width*dpr-pw)<=1.5&&std::abs(height*dpr-ph)<=1.5){
      auto rects=q.GetNamedArray(L"rects");if(rects.Size()>0&&rects.Size()<=8){Layout l;l.epoch=epoch;bool valid=true;
       for(auto value:rects){auto r=value.GetArray();if(r.Size()!=4){valid=false;break;}double x[4];for(unsigned j=0;j<4;++j){x[j]=r.GetNumberAt(j);if(!std::isfinite(x[j]))valid=false;}if(!valid)break;
        RECT scaled{LONG(std::floor(x[0]*pw/width)),LONG(std::floor(x[1]*ph/height)),LONG(std::ceil(x[2]*pw/width)),LONG(std::ceil(x[3]*ph/height))};
        if(scaled.left<0||scaled.top<0||scaled.right>pw||scaled.bottom>ph||scaled.right<=scaled.left||scaled.bottom<=scaled.top){valid=false;break;}l.regions[l.count++]=scaled;
       }if(valid&&l.count){
        l.editing=q.GetNamedBoolean(L"editing");l.hovered=q.GetNamedBoolean(L"hovered");l.dialog=q.GetNamedBoolean(L"dialog");l.focused=q.GetNamedBoolean(L"focused");
        auto actionRect=[&](wchar_t const* name)->std::optional<dotty_manual::Rect>{auto a=q.GetNamedValue(name);if(a.ValueType()!=JsonValueType::Array)return{};auto r=a.GetArray();if(r.Size()!=4)return{};double x[4];for(unsigned i=0;i<4;i++){x[i]=r.GetNumberAt(i);if(!std::isfinite(x[i]))return{};}if(x[0]<0||x[1]<0||x[2]>width||x[3]>height)return{};dotty_manual::Rect scaled{long(std::floor(x[0]*pw/width)),long(std::floor(x[1]*ph/height)),long(std::ceil(x[2]*pw/width)),long(std::ceil(x[3]*ph/height))};if(scaled.right<=scaled.left||scaled.bottom<=scaled.top)return{};return scaled;};l.manualInputFocused=q.GetNamedBoolean(L"inputFocused");l.hitSettled=q.GetNamedBoolean(L"hitSettled");l.manualRect=actionRect(L"action");l.closeRect=actionRect(L"closeAction");unsigned openIndex=0;for(auto id:{L"openBody",L"openWrite"}){auto r=actionRect(id);if(r)l.openRects[openIndex]=dotty_preview::focus::Rect{int(r->left),int(r->top),int(r->right),int(r->bottom)};++openIndex;}
        auto seq=q.GetNamedNumber(L"appliedSequence",0),rev=q.GetNamedNumber(L"appliedRevision",0);
        if(!std::isfinite(seq)||!std::isfinite(rev)||seq<0||seq>4294967295.0||rev<0||rev>9007199254740991.0||std::floor(seq)!=seq||std::floor(rev)!=rev)throw 1;
        l.appliedSequence=uint32_t(seq);l.appliedRevision=uint64_t(rev);
        l.receiveIntents.sequence=l.appliedSequence;l.receiveIntents.revision=l.appliedRevision;l.receiveIntents.history=actionRect(L"historyIntent");
        auto choices=q.GetNamedArray(L"choices");if(choices.Size()<=8)for(auto item:choices){
         auto o=item.GetObject();if(o.Size()!=2){l.receiveIntents.choices.clear();break;}auto label=wstring(o.GetNamedString(L"label"));auto rect=o.GetNamedArray(L"rect");
         if(label.empty()||label.size()>160||rect.Size()!=4){l.receiveIntents.choices.clear();break;}
         double x[4];bool good=true;for(unsigned i=0;i<4;i++){x[i]=rect.GetNumberAt(i);if(!std::isfinite(x[i]))good=false;}
         if(!good||x[0]<0||x[1]<0||x[2]>width||x[3]>height){l.receiveIntents.choices.clear();break;}
         dotty_manual::Rect scaled{long(std::floor(x[0]*pw/width)),long(std::floor(x[1]*ph/height)),long(std::ceil(x[2]*pw/width)),long(std::ceil(x[3]*ph/height))};
         if(!dotty_receive_intent::valid_rect(scaled)){l.receiveIntents.choices.clear();break;}l.receiveIntents.choices.push_back({std::move(label),scaled});
        }
        auto f=q.GetNamedValue(L"fit");
        if(f.ValueType()==JsonValueType::Object){
         auto o=f.GetObject();auto v=o.GetNamedNumber(L"viewport"),c=o.GetNamedNumber(L"content");
         if(o.Size()==2&&std::isfinite(v)&&std::isfinite(c)&&v>=12&&v<=32768&&c>=0&&c<=1000000)l.fit=dotty_reply::FitMeasurement{v,c};
        }
        result=l;
       }
      }
     }
    }catch(...){}
   }
   done(result);return S_OK;
  });return SUCCEEDED(executeTracked(script,cb.Get()));
 }
// Add as private fixed local source methods (LocalPreviewPort). Host owns the
// exact pending layout/session/epoch visibility gate; never renderer IPC.
// Include hop-hold-gate.hpp for HoldProof. All source calls are fixed local
// operations with numeric host-proven arguments, no arbitrary JS or account.
enum class HopSourceOp{prepare,release,clear};
bool hopSource(HopSourceOp op,uint64_t epoch,double x,double y,std::function<void(bool)> done){
 if(!ready()||!composition_||!epoch||epoch>9007199254740991ull||local_read_source(web_.Get())!=LocalOrigin)return false;
 if(op==HopSourceOp::prepare&&(!std::isfinite(x)||!std::isfinite(y)||x>0||y>0||x<-8192||y<-8192||(x==0&&y==0)))return false;
 const wchar_t* name=op==HopSourceOp::prepare?L"prepare":op==HopSourceOp::release?L"release":L"clear";
 std::wstring script=L"window.__dottyLayoutHop?."+std::wstring(name)+L"("+std::to_wstring(epoch);
 if(op==HopSourceOp::prepare)script+=L","+std::to_wstring(x)+L","+std::to_wstring(y);script+=L")===true";
 auto weak=weak_from_this();auto generation=boundary_.generation();auto expected=bounds_;
 auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([weak,generation,expected,done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{
  auto self=weak.lock();done(self&&self->ready()&&self->boundary_.generation()==generation&&EqualRect(&expected,&self->bounds_)&&local_read_source(self->web_.Get())==LocalOrigin&&SUCCEEDED(hr)&&json&&std::wstring_view(json)==L"true");return S_OK;
 });return SUCCEEDED(executeTracked(script.c_str(),cb.Get()));
}
bool hopProof(uint64_t epoch,std::function<void(std::optional<dotty_preview::motion::HoldProof>)> done){
 if(!ready()||!composition_||!epoch||epoch>9007199254740991ull||local_read_source(web_.Get())!=LocalOrigin)return false;
 auto script=L"window.__dottyLayoutHop?.proof("+std::to_wstring(epoch)+L")??null";auto weak=weak_from_this();auto generation=boundary_.generation();auto expected=bounds_;
 auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([weak,generation,expected,done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{
  std::optional<dotty_preview::motion::HoldProof> result;auto self=weak.lock();
  try{if(self&&self->ready()&&self->boundary_.generation()==generation&&EqualRect(&expected,&self->bounds_)&&local_read_source(self->web_.Get())==LocalOrigin&&SUCCEEDED(hr)&&json&&std::wstring_view(json).size()<=512){auto q=JsonObject::Parse(hstring(json));auto e=q.GetNamedNumber(L"epoch"),p=q.GetNamedNumber(L"previous"),t=q.GetNamedNumber(L"time"),x=q.GetNamedNumber(L"x"),y=q.GetNamedNumber(L"y");if(q.Size()==7&&std::isfinite(e)&&std::isfinite(p)&&e>=1&&e<=9007199254740991.0&&p>=0&&p<e&&std::floor(e)==e&&std::floor(p)==p&&std::isfinite(t)&&std::isfinite(x)&&std::isfinite(y))result=dotty_preview::motion::HoldProof{uint64_t(e),uint64_t(p),t,x,y,q.GetNamedBoolean(L"paused"),q.GetNamedBoolean(L"identity")};}}catch(...){}done(result);return S_OK;
 });return SUCCEEDED(executeTracked(script.c_str(),cb.Get()));
}
 bool sourceMotion(std::function<void(std::optional<dotty_preview::motion::SourceProbe>)> done){
  if(!ready()||!composition_)return false;auto weak=weak_from_this();auto generation=boundary_.generation();auto expected=bounds_;
  auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([weak,generation,expected,done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{
   auto self=weak.lock();if(self&&SUCCEEDED(hr)&&json&&self->ready()&&self->boundary_.generation()==generation&&EqualRect(&expected,&self->bounds_))done(dotty_preview::motion::parseSourceProbe(json));else done({});return S_OK;});
  return SUCCEEDED(executeTracked(dotty_preview::motion::SourceProbeScript,cb.Get()));
 }
 // Fixed bounded card parser only. No generic ExecuteScript(string) API.
 bool cardFrame(dotty_owned_media::CardScript const& request,std::function<void(bool,std::wstring)> done){
  if(!ready()||hidden()||!done||!request.ticket||request.key.view.controller!=source().controller||request.key.view.local_generation!=boundary_.generation())return false;
  auto expected=dotty_owned_media::fixed_card_script(request.key);if(!expected||*expected!=request.script)return false;auto generation=boundary_.generation();auto weak=weak_from_this();
  auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([weak,generation,done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{
   auto self=weak.lock();if(!self||FAILED(hr)||!json||!self->ready()||self->hidden()||self->boundary_.generation()!=generation){done(false,L"");return S_OK;}
   auto n=wcsnlen_s(json,140001);if(!n||n>140000){done(false,L"");return S_OK;}done(true,std::wstring(json,n));return S_OK;});return SUCCEEDED(executeTracked(expected->c_str(),cb.Get()));
 }
 bool sendMouse(presentation::Mouse const& m){if(!ready()||!composition_||hidden())return false;
  // Only the owner popup supplies these typed events, never renderer messages.
  switch(m.kind){case COREWEBVIEW2_MOUSE_EVENT_KIND_MOVE:case COREWEBVIEW2_MOUSE_EVENT_KIND_LEAVE:case COREWEBVIEW2_MOUSE_EVENT_KIND_LEFT_BUTTON_DOWN:case COREWEBVIEW2_MOUSE_EVENT_KIND_LEFT_BUTTON_UP:case COREWEBVIEW2_MOUSE_EVENT_KIND_LEFT_BUTTON_DOUBLE_CLICK:case COREWEBVIEW2_MOUSE_EVENT_KIND_RIGHT_BUTTON_DOWN:case COREWEBVIEW2_MOUSE_EVENT_KIND_RIGHT_BUTTON_UP:case COREWEBVIEW2_MOUSE_EVENT_KIND_RIGHT_BUTTON_DOUBLE_CLICK:case COREWEBVIEW2_MOUSE_EVENT_KIND_MIDDLE_BUTTON_DOWN:case COREWEBVIEW2_MOUSE_EVENT_KIND_MIDDLE_BUTTON_UP:case COREWEBVIEW2_MOUSE_EVENT_KIND_WHEEL:case COREWEBVIEW2_MOUSE_EVENT_KIND_HORIZONTAL_WHEEL:break;default:return false;}
  return SUCCEEDED(composition_->SendMouseInput(m.kind,m.keys,m.data,m.point));
 }
 bool ready()const{return ready_&&!closed_&&web_&&boundary_.matches(source());}
 LocalSource source()const{auto u=local_read_source(web_.Get());return {2,u,u,true};}
// Add to LocalPreviewPort under DOTTY_PREVIEW_HOST_FIXTURE only. Source text
// is a fixed synthetic test marker, no real draft or local profile inspection.
// Host fixture verifies actual HWND hidden and no OS focus, even if DComp
// controller is internally prearmed visible for correct DOM layout.
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
bool fixtureClearSyntheticDraft(std::function<void(bool)> done){
 if(!ready()||!hwnd_||IsWindowVisible(hwnd_)||GetFocus()==hwnd_||GetForegroundWindow()==hwnd_)return false;
 auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{done(SUCCEEDED(hr)&&json&&std::wstring_view(json)==L"true");return S_OK;});
 return SUCCEEDED(executeTracked(LR"((()=>{const e=document.getElementById('chat-input');if(!e||e.value!=='fixture-retained-draft-only')return false;e.value='';e.dispatchEvent(new Event('input',{bubbles:true}));return !e.value;})())",cb.Get()));
}
struct FixtureWork{bool working=false,laptop=false,track=false,reduced=false,animations=false;};
bool fixtureWorkDom(std::function<void(std::optional<FixtureWork>)> done){
 if(!ready()||!hwnd_||IsWindowVisible(hwnd_)||GetFocus()==hwnd_||GetForegroundWindow()==hwnd_)return false;
 const wchar_t* code=LR"((()=>{const p=document.querySelector('.laptop-prop');return {working:document.body.dataset.activity==='working',laptop:!!p&&getComputedStyle(p).display!=='none',track:document.getAnimations().some(a=>['typingPaw','typingLine','typingCursor'].includes(a.animationName)),reduced:matchMedia('(prefers-reduced-motion: reduce)').matches,animations:document.body.dataset.animation==='on'};})())";
 auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{
  if(SUCCEEDED(hr)&&json){try{auto o=JsonObject::Parse(hstring(json));if(o.Size()==5){done(FixtureWork{o.GetNamedBoolean(L"working"),o.GetNamedBoolean(L"laptop"),o.GetNamedBoolean(L"track"),o.GetNamedBoolean(L"reduced"),o.GetNamedBoolean(L"animations")});return S_OK;}}catch(...){}}
  done(std::nullopt);return S_OK;});
 return SUCCEEDED(executeTracked(code,cb.Get()));
}
bool fixtureReplyDom(std::function<void(bool)> done){
 if(!ready()||!hwnd_||IsWindowVisible(hwnd_)||GetFocus()==hwnd_||GetForegroundWindow()==hwnd_)return false;
 auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{done(SUCCEEDED(hr)&&json&&std::wstring_view(json)==L"true");return S_OK;});
 return SUCCEEDED(executeTracked(LR"((()=>{const p=document.getElementById('peek-text'),b=document.getElementById('badge'),c=document.getElementById('peek-languages');return document.body.dataset.panel==='peek'&&p.textContent==='Requested synthetic reply'&&!b.hidden&&b.textContent==='1'&&!c.hidden&&[...c.querySelectorAll('button')].map(x=>x.textContent).join('|')==='Blue fixture|Red fixture';})())",cb.Get()));
}
bool fixtureHistoryDom(std::function<void(bool)> done){
 if(!ready()||!hwnd_||IsWindowVisible(hwnd_)||GetFocus()==hwnd_||GetForegroundWindow()==hwnd_)return false;
 auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{done(SUCCEEDED(hr)&&json&&std::wstring_view(json)==L"true");return S_OK;});
 return SUCCEEDED(executeTracked(LR"((()=>{const p=document.getElementById('history-messages');return document.body.dataset.panel==='history'&&p.textContent.includes('Synthetic history ask')&&p.textContent.includes('Synthetic history response');})())",cb.Get()));
}
bool fixtureChatDraft(bool write,std::function<void(bool)> done){
 if(!ready()||!hwnd_||IsWindowVisible(hwnd_)||GetFocus()==hwnd_||GetForegroundWindow()==hwnd_)return false;
 const wchar_t* code=write?
 LR"((()=>{const e=document.getElementById('chat-input');if(!e||document.body.dataset.panel!=='chat')return false;e.value='fixture-retained-draft-only';e.dispatchEvent(new Event('input',{bubbles:true}));return e.value==='fixture-retained-draft-only'})())":
 LR"((()=>{const e=document.getElementById('chat-input');return !!e&&document.body.dataset.panel==='chat'&&document.activeElement===e&&e.value==='fixture-retained-draft-only'})())";
 auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{
  done(SUCCEEDED(hr)&&json&&std::wstring_view(json)==L"true");return S_OK;
 });
 return SUCCEEDED(executeTracked(code,cb.Get()));
}
#endif
// Insert in LocalPreviewPort under DOTTY_PREVIEW_HOST_FIXTURE only.
// Actual hidden parent, no native focus/pointer/desktop observation.
// Fixed source-local selectors; no arbitrary script or user data.
// Insert in LocalPreviewPort under DOTTY_PREVIEW_HOST_FIXTURE only.
// Actual hidden parent, no native focus/pointer/desktop observation.
// Fixed source-local selectors; no arbitrary script or user data.
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
// Add only under DOTTY_PREVIEW_HOST_FIXTURE to LocalPreviewPort.
// Synthetic exact text is existing fixture draft; no actual user message.
// Actual closed original Settings form, synthetic hidden owner only.
#ifdef DOTTY_PREVIEW_TIMING_OWNER
 bool fixtureTimingForm(std::array<unsigned,4> values,bool enabled,std::function<void(bool)> done){
  if(!ready()||!hwnd_||IsWindowVisible(hwnd_)||GetFocus()==hwnd_||GetForegroundWindow()==hwnd_)return false;
  if(values[0]>180||values[1]>180||values[2]>180||values[3]<2||values[3]>5)return false;
  std::wstring script=L"(()=>{const f=document.getElementById('settings-form');const n=['timeout','peekTimeout','chatTimeout','pollSeconds'];const v=["+std::to_wstring(values[0])+L","+std::to_wstring(values[1])+L","+std::to_wstring(values[2])+L","+std::to_wstring(values[3])+L"];return document.body.dataset.panel==='settings'&&n.every((k,i)=>{const e=f?.elements?.[k];return e&&Number(e.value)===v[i]&&e.disabled==="+(enabled?std::wstring(L"false"):std::wstring(L"true"))+L";});})()";
  auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{done(SUCCEEDED(hr)&&json&&std::wstring_view(json)==L"true");return S_OK;});return SUCCEEDED(executeTracked(script.c_str(),cb.Get()));
 }
#endif
 struct FixtureSavePoint{POINT point{};unsigned size{};};
bool fixtureSavePoint(std::function<void(std::optional<FixtureSavePoint>)> done){
 if(!ready()||!hwnd_||IsWindowVisible(hwnd_)||GetFocus()==hwnd_||GetForegroundWindow()==hwnd_)return false;
 auto weak=weak_from_this();auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([weak,done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{
  std::optional<FixtureSavePoint> out;auto self=weak.lock();try{if(self&&self->ready()&&self->hwnd_&&!IsWindowVisible(self->hwnd_)&&SUCCEEDED(hr)&&json){auto v=JsonObject::Parse(hstring(json));auto x=v.GetNamedNumber(L"x"),y=v.GetNamedNumber(L"y"),size=v.GetNamedNumber(L"size");RECT r{};GetClientRect(self->hwnd_,&r);if(v.Size()==3&&std::isfinite(x)&&std::isfinite(y)&&std::floor(x)==x&&std::floor(y)==y&&x>=0&&y>=0&&x<r.right&&y<r.bottom&&(size==80||size==85))out=FixtureSavePoint{{LONG(x),LONG(y)},unsigned(size)};}}catch(...){}done(out);return S_OK;
 });return SUCCEEDED(executeTracked(LR"((()=>{const f=document.getElementById('settings-form'),i=f?.elements?.size,e=f?.querySelector('button[type="submit"][data-i18n="save"]');if(!i||!e||e.disabled||document.body.dataset.panel!=='settings')return null;const size=Number(i.value)===80?85:80;i.value=String(size);i.dispatchEvent(new Event('input',{bubbles:true}));i.dispatchEvent(new Event('change',{bubbles:true}));const r=e.getBoundingClientRect(),x=(r.left+r.right)/2,y=(r.top+r.bottom)/2,h=document.elementFromPoint(x,y);if(!h||!(h===e||e.contains(h)))return null;return {x:Math.round(x*devicePixelRatio),y:Math.round(y*devicePixelRatio),size};})())",cb.Get()));
}
bool fixtureSaveRetained(unsigned size,std::function<void(bool)> done){if(!ready()||!hwnd_||IsWindowVisible(hwnd_)||GetFocus()==hwnd_||GetForegroundWindow()==hwnd_||(size!=80&&size!=85))return false;
 auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{done(SUCCEEDED(hr)&&json&&std::wstring_view(json)==L"true");return S_OK;});auto script=std::wstring(L"(()=>{const form=document.getElementById('settings-form'),feedback=document.getElementById('settings-feedback');return document.body.dataset.panel==='settings'&&Number(form?.elements?.size?.value)===")+std::to_wstring(size)+L"&&!!feedback?.textContent?.trim();})()";return SUCCEEDED(executeTracked(script.c_str(),cb.Get()));
}
bool fixtureSendPoint(bool reply,std::function<void(std::optional<POINT>)> done){
 if(!ready()||!hwnd_||IsWindowVisible(hwnd_)||GetFocus()==hwnd_||GetForegroundWindow()==hwnd_)return false;
 const wchar_t* code=reply?LR"((()=>{const i=document.getElementById('reply-input'),e=document.getElementById('send-reply');if(!i||!e||document.body.dataset.panel!=='reply')return null;i.value='fixture-send-marker-only';i.dispatchEvent(new Event('input',{bubbles:true}));if(e.disabled||!e.getClientRects().length)return null;const r=e.getBoundingClientRect(),x=(r.left+r.right)/2,y=(r.top+r.bottom)/2,h=document.elementFromPoint(x,y);if(!h||!(h===e||e.contains(h)))return null;return {x:Math.round(x*devicePixelRatio),y:Math.round(y*devicePixelRatio)}})())":LR"((()=>{const i=document.getElementById('chat-input'),e=document.getElementById('send-chat');if(!i||!e||document.body.dataset.panel!=='chat')return null;i.value='fixture-send-marker-only';i.dispatchEvent(new Event('input',{bubbles:true}));if(e.disabled||!e.getClientRects().length)return null;const r=e.getBoundingClientRect(),x=(r.left+r.right)/2,y=(r.top+r.bottom)/2,h=document.elementFromPoint(x,y);if(!h||!(h===e||e.contains(h)))return null;return {x:Math.round(x*devicePixelRatio),y:Math.round(y*devicePixelRatio)}})())";
 auto weak=weak_from_this();auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([weak,done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{
  std::optional<POINT> out;auto self=weak.lock();try{if(self&&self->ready()&&self->hwnd_&&!IsWindowVisible(self->hwnd_)&&SUCCEEDED(hr)&&json){auto v=JsonObject::Parse(hstring(json));auto x=v.GetNamedNumber(L"x"),y=v.GetNamedNumber(L"y");RECT r{};GetClientRect(self->hwnd_,&r);if(v.Size()==2&&std::isfinite(x)&&std::isfinite(y)&&std::floor(x)==x&&std::floor(y)==y&&x>=0&&y>=0&&x<r.right&&y<r.bottom)out=POINT{LONG(x),LONG(y)};}}catch(...){}done(out);return S_OK;
 });return SUCCEEDED(executeTracked(code,cb.Get()));
}
bool fixtureClearSendMarker(std::function<void(bool)> done){if(!ready()||!hwnd_||IsWindowVisible(hwnd_)||GetFocus()==hwnd_||GetForegroundWindow()==hwnd_)return false;auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{done(SUCCEEDED(hr)&&json&&std::wstring_view(json)==L"true");return S_OK;});return SUCCEEDED(executeTracked(LR"((()=>{const i=document.getElementById('chat-input');if(!i||i.value!=='fixture-send-marker-only')return false;i.value='';i.dispatchEvent(new Event('input',{bubbles:true}));return !i.value;})())",cb.Get()));}
enum class FixtureControl{collapse,peekDismiss,mascot};
bool fixtureControlPoint(FixtureControl which,std::function<void(std::optional<POINT>)> done){
 if(!ready()||!hwnd_||IsWindowVisible(hwnd_)||GetFocus()==hwnd_||GetForegroundWindow()==hwnd_)return false;
 const wchar_t* code=which==FixtureControl::collapse?
 LR"((()=>{const e=document.getElementById('collapse');if(!e||!e.getClientRects().length)return null;const r=e.getBoundingClientRect(),x=(r.left+r.right)/2,y=(r.top+r.bottom)/2,h=document.elementFromPoint(x,y);if(!h||!(h===e||e.contains(h)))return null;return {x:Math.round(x*devicePixelRatio),y:Math.round(y*devicePixelRatio)}})())":
 which==FixtureControl::peekDismiss?
 LR"((()=>{const e=document.getElementById('peek-dismiss');if(!e||!e.getClientRects().length)return null;const r=e.getBoundingClientRect(),x=(r.left+r.right)/2,y=(r.top+r.bottom)/2,h=document.elementFromPoint(x,y);if(!h||!(h===e||e.contains(h)))return null;return {x:Math.round(x*devicePixelRatio),y:Math.round(y*devicePixelRatio)}})())":
 LR"((()=>{const e=document.getElementById('mascot');if(!e||!e.getClientRects().length)return null;const r=e.getBoundingClientRect(),x=(r.left+r.right)/2,y=(r.top+r.bottom)/2,h=document.elementFromPoint(x,y);if(!h||!(h===e||e.contains(h)))return null;return {x:Math.round(x*devicePixelRatio),y:Math.round(y*devicePixelRatio)}})())";
 auto weak=weak_from_this();auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([weak,done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{
  std::optional<POINT> out;auto self=weak.lock();
  try{if(self&&self->ready()&&self->hwnd_&&!IsWindowVisible(self->hwnd_)&&SUCCEEDED(hr)&&json){
   auto v=JsonObject::Parse(hstring(json));auto x=v.GetNamedNumber(L"x"),y=v.GetNamedNumber(L"y");RECT r{};GetClientRect(self->hwnd_,&r);
   if(v.Size()==2&&std::isfinite(x)&&std::isfinite(y)&&std::floor(x)==x&&std::floor(y)==y&&x>=0&&y>=0&&x<r.right&&y<r.bottom)out=POINT{LONG(x),LONG(y)};
  }}catch(...){}done(out);return S_OK;
 });return SUCCEEDED(executeTracked(code,cb.Get()));
}
struct FixtureHover{bool hovered{},reduced{};unsigned hearts{},clicks{};};
bool fixtureHoverSource(bool begin,std::function<void(std::optional<FixtureHover>)> done){
 if(!ready()||!hwnd_||IsWindowVisible(hwnd_)||GetFocus()==hwnd_||GetForegroundWindow()==hwnd_)return false;
 const wchar_t* code=begin?
 LR"((()=>{if(!window.__dottyFixtureHoverCount){window.__dottyFixtureHoverCount={clicks:0};document.addEventListener('click',()=>++window.__dottyFixtureHoverCount.clicks,true)}window.__dottyFixtureHoverCount.clicks=0;return {hovered:!!document.querySelector('.mascot-wrap:hover'),reduced:matchMedia('(prefers-reduced-motion: reduce)').matches,hearts:document.getAnimations().filter(a=>a.animationName==='petHeart'&&a.playState==='running').length,clicks:window.__dottyFixtureHoverCount.clicks}})())":
 LR"((()=>{if(!window.__dottyFixtureHoverCount)return null;return {hovered:!!document.querySelector('.mascot-wrap:hover'),reduced:matchMedia('(prefers-reduced-motion: reduce)').matches,hearts:document.getAnimations().filter(a=>a.animationName==='petHeart'&&a.playState==='running').length,clicks:window.__dottyFixtureHoverCount.clicks}})())";
 auto weak=weak_from_this();auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([weak,done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{
  std::optional<FixtureHover> out;auto self=weak.lock();
  try{if(self&&self->ready()&&self->hwnd_&&!IsWindowVisible(self->hwnd_)&&SUCCEEDED(hr)&&json){
   auto v=JsonObject::Parse(hstring(json));auto hearts=v.GetNamedNumber(L"hearts"),clicks=v.GetNamedNumber(L"clicks");
   if(v.Size()==4&&std::isfinite(hearts)&&std::isfinite(clicks)&&std::floor(hearts)==hearts&&std::floor(clicks)==clicks&&hearts>=0&&hearts<=3&&clicks>=0&&clicks<=1000)out=FixtureHover{v.GetNamedBoolean(L"hovered"),v.GetNamedBoolean(L"reduced"),unsigned(hearts),unsigned(clicks)};
  }}catch(...){}done(out);return S_OK;
 });return SUCCEEDED(executeTracked(code,cb.Get()));
}
#endif
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
 // Only the isolated hidden fixture observes this exact local WebView browser
 // lifetime. No PID is returned in production status; never terminate it.
 std::optional<DWORD> fixtureBrowserPid()const{UINT32 p=0;return ready()&&hwnd_&&!IsWindowVisible(hwnd_)&&web_&&SUCCEEDED(web_->get_BrowserProcessId(&p))&&p&&p!=GetCurrentProcessId()?std::optional<DWORD>{p}:std::nullopt;}
 bool fixtureClickClose(bool peek,std::function<void(bool)> done){if(!ready()||!hwnd_||IsWindowVisible(hwnd_)||GetFocus()==hwnd_||GetForegroundWindow()==hwnd_)return false;
 const wchar_t* code=peek?LR"((()=>{const e=document.getElementById('peek-dismiss');if(!e||document.body.dataset.panel!=='peek')return false;e.click();return true})())":LR"((()=>{const e=document.getElementById('collapse');if(!e||!['chat','reply','settings','brain','coding','history'].includes(document.body.dataset.panel))return false;e.click();return true})())";
 auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([done=std::move(done)](HRESULT hr,LPCWSTR json){done(SUCCEEDED(hr)&&json&&std::wstring_view(json)==L"true");return S_OK;});return SUCCEEDED(executeTracked(code,cb.Get()));}
#endif
 bool retirementQuiescent()const{return ready()&&!building_&&!deny_fault_&&!executing_&&boundary_.quietSequence().has_value()&&local_read_source(web_.Get())==LocalOrigin;}
 bool retirementProbe(std::function<void(std::optional<dotty_retirement::Source>)> done){
  if(!retirementQuiescent()||!done)return false;auto weak=weak_from_this();auto generation=boundary_.generation();auto expected=bounds_;auto request=boundary_.quietSequence();if(!request)return false;
  auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([weak,generation,expected,request,done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{
   std::optional<dotty_retirement::Source> result;auto self=weak.lock();try{if(self&&self->retirementQuiescent()&&self->boundary_.generation()==generation&&self->boundary_.quietSequence()==request&&EqualRect(&expected,&self->bounds_)&&SUCCEEDED(hr)&&json&&wcsnlen_s(json,513)<=512){auto q=JsonObject::Parse(hstring(json));auto r=q.GetNamedNumber(L"request"),s=q.GetNamedNumber(L"sequence"),v=q.GetNamedNumber(L"revision");if(q.Size()==4&&std::isfinite(r)&&std::isfinite(s)&&std::isfinite(v)&&r>=0&&r<=0xffffffff&&r==*request&&s>=0&&s<=0xffffffff&&v>=0&&v<9007199254740991.0&&std::floor(r)==r&&std::floor(s)==s&&std::floor(v)==v)result=dotty_retirement::Source{uint32_t(r),uint32_t(s),uint64_t(v),q.GetNamedBoolean(L"clean")};}}catch(...){}done(result);return S_OK;
  });return SUCCEEDED(executeTracked(L"window.__dottyLocalRetirement?.()??null",cb.Get()));
 }
 LocalBoundary& boundary(){return boundary_;}
 void setFocusChanged(std::function<void(bool)> cb){focus_changed_=std::move(cb);}
 void setManualEnter(std::function<void(bool)> cb){manual_enter_=std::move(cb);}
 std::optional<LocalRequest> pop(){if(!ready())return{};return boundary_.pop(source());}
 bool publish(JsonObject const& state){return ready()&&SUCCEEDED(web_->PostWebMessageAsJson(boundary_.state_message(state).c_str()));}
 bool respond(LocalRequest const& req,IJsonValue const& answer,uint32_t expected_generation){return ready()&&boundary_.generation()==expected_generation&&SUCCEEDED(web_->PostWebMessageAsJson(boundary_.response(req,answer).c_str()));}
 void bounds(RECT r){bounds_=r;if(ctl_){ctl_->put_Bounds(r);ctl_->NotifyParentWindowPositionChanged();}}
 void show(bool visible){if(!visible)observed_focus_=false;if(ctl_)ctl_->put_IsVisible(visible&&ready());}
 bool prearm(){return ready()&&ctl_&&SUCCEEDED(ctl_->put_IsVisible(TRUE))&&SUCCEEDED(ctl_->NotifyParentWindowPositionChanged());}
 void discard(){
  // A queued request discarded during an owner transition was never admitted.
  // Settle its renderer promise before clearing, otherwise repeated panels can
  // exhaust the facade's pending cap. Actual already-popped remote send stays
  // host-owned and is not cancelled by this local queue cleanup.
  if(ready()){auto gen=boundary_.generation();auto src=source();while(auto r=boundary_.pop(src))respond(*r,dotty_local::result(false,L"Local panel changed; request not performed."),gen);}
  boundary_.discard();
 }
 bool focusObserved()const{return ready()&&!hidden()&&observed_focus_&&GetForegroundWindow()==hwnd_;}
 bool focusIntent(){return ready()&&!hidden()&&(focusObserved()&&GetForegroundWindow()==hwnd_||SUCCEEDED(ctl_->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC)));}
 void poll(){if(closed_||!building_&&!deny_fault_)return;if(deny_fault_||(deny_deadline_&&GetTickCount64()>=deny_deadline_)){close();notify(false);return;}if(begin_nav_&&deny_events_&&deny_events_->ready_for_navigation()){begin_nav_=false;deny_deadline_=0;stage_=L"local navigation";if(FAILED(web_->Navigate(LocalOrigin))){close();notify(false);}}}
 void close(){if(closed_)return;closed_=true;observed_focus_=false;ready_=building_=false;boundary_.invalidate();if(web_){web_->remove_NavigationStarting(nav_);web_->remove_NavigationCompleted(done_);web_->remove_FrameNavigationStarting(frame_);web_->remove_WebMessageReceived(message_);web_->remove_WebResourceRequested(resource_);web_->remove_PermissionRequested(permission_);web_->remove_NewWindowRequested(popup_);web_->remove_ProcessFailed(failed_);if(web4_)web4_->remove_DownloadStarting(download_);}if(composition_)composition_->put_RootVisualTarget(nullptr);if(target_)target_->SetRoot(nullptr);if(dcomp_)dcomp_->Commit();if(ctl_){if(accelerator_bound_)ctl_->remove_AcceleratorKeyPressed(accelerator_);if(got_focus_bound_)ctl_->remove_GotFocus(got_focus_);if(lost_focus_bound_)ctl_->remove_LostFocus(lost_focus_);ctl_->Close();}got_focus_bound_=lost_focus_bound_=accelerator_bound_=false;manual_enter_={};focus_changed_={};composition_.Reset();root_visual_.Reset();target_.Reset();dcomp_.Reset();if(deny_events_){deny_events_->detach_after_controller_closed();deny_events_.reset();}web4_.Reset();web_.Reset();ctl_.Reset();env_.Reset();}
 bool open(HWND hwnd,std::filesystem::path assets,std::filesystem::path profile,std::wstring owner,std::function<void(bool)> cb){
  stage_=L"preflight";if(building_||ready_||closed_||!hwnd||!(GetWindowLongPtrW(hwnd,GWL_EXSTYLE)&WS_EX_NOREDIRECTIONBITMAP)||!local_assets_ok(assets)||!nonce_ok(owner))return false;
  hwnd_=hwnd;assets_=std::move(assets);profile_=std::move(profile);owner_=std::move(owner);callback_=std::move(cb);building_=true;stage_=L"environment";auto w=weak_from_this();
  auto ec=Microsoft::WRL::Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>([w](HRESULT hr,ICoreWebView2Environment* value)->HRESULT{if(auto s=w.lock()){if(s->closed_)return S_OK;if(FAILED(hr)||!value){s->close();s->notify(false);return S_OK;}s->env_=value;s->stage_=L"profile options";
   // Separate named local UI profile; InPrivate, not the official account profile.
   ComPtr<ICoreWebView2Environment10> e10;if(FAILED(s->env_.As(&e10))){s->close();s->notify(false);return S_OK;}
   ComPtr<ICoreWebView2ControllerOptions> opt;if(FAILED(dotty_official_permission::make_preview_profile_options(s->env_.Get(),dotty_official_permission::Role::local_private,opt.GetAddressOf()))){s->close();s->notify(false);return S_OK;}
   s->stage_=L"composition controller";auto cc=Microsoft::WRL::Callback<ICoreWebView2CreateCoreWebView2CompositionControllerCompletedHandler>([w](HRESULT h,ICoreWebView2CompositionController* comp)->HRESULT{if(auto x=w.lock()){
    ComPtr<ICoreWebView2Controller> ctl;
    if(comp)comp->QueryInterface(IID_PPV_ARGS(ctl.GetAddressOf()));
    if(x->closed_){if(ctl)ctl->Close();return S_OK;}
    if(FAILED(h)||!comp||!ctl){x->close();x->notify(false);return S_OK;}
    x->stage_=L"composition target";if(!x->installComposition(comp)){ctl->Close();x->close();x->notify(false);return S_OK;}
    x->install(ctl.Get());}return S_OK;});
   if(FAILED(e10->CreateCoreWebView2CompositionControllerWithOptions(s->hwnd_,opt.Get(),cc.Get()))){s->close();s->notify(false);}}
   return S_OK;});
  auto opts=Make<CoreWebView2EnvironmentOptions>();if(FAILED(CreateCoreWebView2EnvironmentWithOptions(nullptr,profile_.c_str(),opts.Get(),ec.Get()))){close();return false;}return true;
 }
 private:
 bool installComposition(ICoreWebView2CompositionController* comp){
  composition_=comp;
  // No redirected parent bitmap; only the browser's clipped visual tree is
  // attached to the top-level composition target. This never shows the HWND.
  return SUCCEEDED(DCompositionCreateDevice(nullptr,IID_PPV_ARGS(dcomp_.GetAddressOf())))&&
    SUCCEEDED(dcomp_->CreateTargetForHwnd(hwnd_,TRUE,target_.GetAddressOf()))&&
    SUCCEEDED(dcomp_->CreateVisual(root_visual_.GetAddressOf()))&&
    SUCCEEDED(target_->SetRoot(root_visual_.Get()))&&
    SUCCEEDED(composition_->put_RootVisualTarget(root_visual_.Get()))&&
    SUCCEEDED(dcomp_->Commit());
 }
 void install(ICoreWebView2Controller* value){stage_=L"local mapping";ctl_=value;ctl_->put_IsVisible(FALSE);auto fw=weak_from_this();
  auto got=Microsoft::WRL::Callback<ICoreWebView2FocusChangedEventHandler>([fw](ICoreWebView2Controller*,IUnknown*)->HRESULT{if(auto self=fw.lock();self&&self->ready()){self->observed_focus_=true;if(self->focus_changed_)self->focus_changed_(true);}return S_OK;});
  auto lost=Microsoft::WRL::Callback<ICoreWebView2FocusChangedEventHandler>([fw](ICoreWebView2Controller*,IUnknown*)->HRESULT{if(auto self=fw.lock();self&&self->ready()){self->observed_focus_=false;if(self->focus_changed_)self->focus_changed_(false);}return S_OK;});
  auto key=Microsoft::WRL::Callback<ICoreWebView2AcceleratorKeyPressedEventHandler>([fw](ICoreWebView2Controller*,ICoreWebView2AcceleratorKeyPressedEventArgs* e)->HRESULT{
   if(auto self=fw.lock();self&&self->ready()&&e&&self->manual_enter_){COREWEBVIEW2_KEY_EVENT_KIND kind{};UINT vk=0;COREWEBVIEW2_PHYSICAL_KEY_STATUS k{};INPUT_MESSAGE_SOURCE origin{};
    if(SUCCEEDED(e->get_KeyEventKind(&kind))&&kind==COREWEBVIEW2_KEY_EVENT_KIND_KEY_DOWN&&SUCCEEDED(e->get_VirtualKey(&vk))&&vk==VK_RETURN&&SUCCEEDED(e->get_PhysicalKeyStatus(&k))&&!k.WasKeyDown&&!k.IsKeyReleased&&!k.IsMenuKeyDown&&!(GetKeyState(VK_SHIFT)&0x8000)&&!(GetKeyState(VK_CONTROL)&0x8000)&&!(GetKeyState(VK_MENU)&0x8000))self->manual_enter_(GetCurrentInputMessageSource(&origin)&&origin.originId==IMO_HARDWARE);
   }return S_OK; // never intercept or synthesize input.
  });accelerator_bound_=SUCCEEDED(ctl_->add_AcceleratorKeyPressed(key.Get(),&accelerator_));
  got_focus_bound_=SUCCEEDED(ctl_->add_GotFocus(got.Get(),&got_focus_));lost_focus_bound_=SUCCEEDED(ctl_->add_LostFocus(lost.Get(),&lost_focus_));
  // HWND WM_KILLFOCUS also queues a conservative probe if focus event setup
  // is unavailable. Neither callback is ever permission to focus or close.
  ComPtr<ICoreWebView2Controller2> transparent;if(SUCCEEDED(ctl_.As(&transparent)))transparent->put_DefaultBackgroundColor({0,0,0,0});ctl_->put_Bounds(bounds_);if(FAILED(ctl_->get_CoreWebView2(web_.GetAddressOf()))){close();notify(false);return;}
  ComPtr<ICoreWebView2Settings> settings;ComPtr<ICoreWebView2_3> local3;ComPtr<ICoreWebView2_8> mute;
  if(FAILED(web_->get_Settings(settings.GetAddressOf()))||FAILED(settings->put_AreHostObjectsAllowed(FALSE))||FAILED(settings->put_IsWebMessageEnabled(TRUE))||FAILED(settings->put_AreDevToolsEnabled(FALSE))||FAILED(web_.As(&mute))||FAILED(mute->put_IsMuted(TRUE))||FAILED(web_.As(&local3))||FAILED(local3->SetVirtualHostNameToFolderMapping(L"dotty-ui.invalid",assets_.c_str(),COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_DENY_CORS))){close();notify(false);return;}
  dotty_official_permission::Hooks hooks;auto deny_weak=weak_from_this();hooks.queue_stop_or_close=[deny_weak](){if(auto self=deny_weak.lock())self->deny_fault_=true;};
  stage_=L"permission isolation";deny_events_=dotty_official_permission::attach_preview_default_deny(web_.Get(),dotty_official_permission::Role::local_private,profile_,std::move(hooks));
  if(!deny_events_){close();notify(false);return;}deny_deadline_=GetTickCount64()+15000;
  settings->put_AreDefaultContextMenusEnabled(FALSE);auto w=weak_from_this();
  auto nav=Microsoft::WRL::Callback<ICoreWebView2NavigationStartingEventHandler>([w](ICoreWebView2*,ICoreWebView2NavigationStartingEventArgs* e)->HRESULT{if(auto s=w.lock()){LPWSTR p=nullptr;if(FAILED(e->get_Uri(&p))||!p)return e->put_Cancel(TRUE);std::wstring url(p);CoTaskMemFree(p);if(!s->first_navigation_||url!=LocalOrigin)return e->put_Cancel(TRUE);s->first_navigation_=false;}return S_OK;});
  auto done=Microsoft::WRL::Callback<ICoreWebView2NavigationCompletedEventHandler>([w](ICoreWebView2*,ICoreWebView2NavigationCompletedEventArgs* e)->HRESULT{if(auto s=w.lock()){BOOL ok=FALSE;e->get_IsSuccess(&ok);s->building_=false;s->ready_=ok&&s->boundary_.matches(s->source());if(s->ready_)s->stage_=L"ready";if(!s->ready_)s->close();s->notify(s->ready_);}return S_OK;});
  auto frame=Microsoft::WRL::Callback<ICoreWebView2NavigationStartingEventHandler>([](ICoreWebView2*,ICoreWebView2NavigationStartingEventArgs* e)->HRESULT{return e->put_Cancel(TRUE);});
  auto msg=Microsoft::WRL::Callback<ICoreWebView2WebMessageReceivedEventHandler>([w](ICoreWebView2*,ICoreWebView2WebMessageReceivedEventArgs* e)->HRESULT{if(auto s=w.lock()){LPWSTR a=nullptr,b=nullptr;if(SUCCEEDED(e->get_Source(&a))&&a&&SUCCEEDED(e->TryGetWebMessageAsString(&b))&&b){auto src=s->source();src.event_url=a;size_t len=wcsnlen_s(b,32769);if(len<=32768&&s->boundary_.receive(src,std::wstring_view(b,len)))PostMessageW(s->hwnd_,LocalRequestWake,0,0);}if(a)CoTaskMemFree(a);if(b)CoTaskMemFree(b);}return S_OK;});
  auto resource=Microsoft::WRL::Callback<ICoreWebView2WebResourceRequestedEventHandler>([w](ICoreWebView2*,ICoreWebView2WebResourceRequestedEventArgs* e)->HRESULT{if(auto s=w.lock()){ComPtr<ICoreWebView2WebResourceRequest> req;LPWSTR p=nullptr;bool allow=false;if(SUCCEEDED(e->get_Request(req.GetAddressOf()))&&req&&SUCCEEDED(req->get_Uri(&p))&&p){allow=local_resource(p);CoTaskMemFree(p);}if(!allow){ComPtr<ICoreWebView2WebResourceResponse> response;if(SUCCEEDED(s->env_->CreateWebResourceResponse(nullptr,403,L"Local preview only",L"Content-Type: text/plain",response.GetAddressOf())))e->put_Response(response.Get());}}return S_OK;});
  auto perm=Microsoft::WRL::Callback<ICoreWebView2PermissionRequestedEventHandler>([](ICoreWebView2*,ICoreWebView2PermissionRequestedEventArgs* e)->HRESULT{return e->put_State(COREWEBVIEW2_PERMISSION_STATE_DENY);});
  auto pop=Microsoft::WRL::Callback<ICoreWebView2NewWindowRequestedEventHandler>([](ICoreWebView2*,ICoreWebView2NewWindowRequestedEventArgs* e)->HRESULT{return e->put_Handled(TRUE);});
  auto dl=Microsoft::WRL::Callback<ICoreWebView2DownloadStartingEventHandler>([](ICoreWebView2*,ICoreWebView2DownloadStartingEventArgs* e)->HRESULT{e->put_Handled(TRUE);return e->put_Cancel(TRUE);});
  auto failed=Microsoft::WRL::Callback<ICoreWebView2ProcessFailedEventHandler>([w](ICoreWebView2*,ICoreWebView2ProcessFailedEventArgs*)->HRESULT{if(auto s=w.lock()){s->close();s->notify(false);}return S_OK;});
  if(FAILED(web_->add_NavigationStarting(nav.Get(),&nav_))||FAILED(web_->add_NavigationCompleted(done.Get(),&done_))||FAILED(web_->add_FrameNavigationStarting(frame.Get(),&frame_))||FAILED(web_->add_WebMessageReceived(msg.Get(),&message_))||FAILED(web_->AddWebResourceRequestedFilter(L"*",COREWEBVIEW2_WEB_RESOURCE_CONTEXT_ALL))||FAILED(web_->add_WebResourceRequested(resource.Get(),&resource_))||FAILED(web_->add_PermissionRequested(perm.Get(),&permission_))||FAILED(web_->add_NewWindowRequested(pop.Get(),&popup_))||FAILED(web_->add_ProcessFailed(failed.Get(),&failed_))||FAILED(web_.As(&web4_))||FAILED(web4_->add_DownloadStarting(dl.Get(),&download_))||!boundary_.bind(2,owner_,++generation_)){close();notify(false);return;}
  stage_=L"local bootstrap";auto script=bootstrap(owner_,generation_);if(!script){close();notify(false);return;}auto injected=Microsoft::WRL::Callback<ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler>([w](HRESULT hr,LPCWSTR)->HRESULT{if(auto s=w.lock()){if(FAILED(hr)){s->close();s->notify(false);}else s->begin_nav_=true;}return S_OK;});
  if(FAILED(web_->AddScriptToExecuteOnDocumentCreated(script->c_str(),injected.Get()))){close();notify(false);}
 }
};
}
