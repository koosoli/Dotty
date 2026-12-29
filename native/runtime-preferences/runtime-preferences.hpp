#pragma once
#include "settings-lifecycle.hpp"
#include "preview-placement.hpp"
#include <bitset>
#include <climits>
#include <functional>
namespace dotty_runtime_prefs {
using dotty_settings::Snapshot;
using dotty_settings::Text;
using dotty_settings::JsonObject;
using dotty_settings::hstring;
using dotty_preview_lifecycle::Lifecycle;
using dotty_preview_lifecycle::Transition;
namespace ds=dotty_settings;
namespace geom=dotty_preview::launch;
// 51 stored fields (25 bool + 7 numeric + 9 enum + 7 text + panelSizes,x,y).
// startup is separate OS setting, not a stored preference. This matrix is
// capability metadata, not permission; no renderer/model can set these bits.
inline constexpr size_t FieldCount=51;
inline std::array<std::wstring_view,FieldCount> fields(){
 std::array<std::wstring_view,FieldCount> f{};size_t i=0;
 for(auto k:ds::bool_keys)f[i++]=k;for(auto k:ds::number_keys)f[i++]=k;
 for(auto k:ds::enum_keys)f[i++]=k;for(auto k:ds::text_keys)f[i++]=k;
 f[i++]=L"panelSizes";f[i++]=L"x";f[i++]=L"y";return f;
}
inline size_t index(std::wstring_view key){auto f=fields();auto it=std::find(f.begin(),f.end(),key);return size_t(it-f.begin());}
inline bool protected_field(std::wstring_view k){
 return k==L"url"||k==L"brainText"||k==L"outputRoot"||k==L"localVoice"||k==L"micApproved"||k==L"rememberMic";
}
inline bool geometry_field(std::wstring_view k){return k==L"x"||k==L"y"||k==L"panelSizes";}
enum class Capability{unavailable,session_only,durable,geometry_owned,separate_authority};
class Capabilities{
 std::bitset<FieldCount> effect_,durable_;
 bool geometry_=false;
 public:
 // Only privileged host explicitly records verified actual effect support.
 // No automatically enabling all 51 from schema or fixture tests.
 bool set(std::wstring_view key,bool actual_effect,bool persistable){
  auto i=index(key);if(i==FieldCount||protected_field(key)||geometry_field(key)||(!actual_effect&&persistable))return false;
  effect_.set(i,actual_effect);durable_.set(i,persistable);return true;
 }
 void set_geometry(bool verified_actual_geometry){geometry_=verified_actual_geometry;}
 bool geometry()const{return geometry_;}
 Capability get(std::wstring_view key)const{
  if(protected_field(key))return Capability::separate_authority;
  if(geometry_field(key))return geometry_?Capability::geometry_owned:Capability::unavailable;
  auto i=index(key);if(i==FieldCount||!effect_[i])return Capability::unavailable;
  return durable_[i]?Capability::durable:Capability::session_only;
 }
 JsonObject describe()const{
  JsonObject o;for(auto k:fields()){
   auto v=get(k);auto value=v==Capability::durable?L"durable":v==Capability::session_only?L"session-only":v==Capability::geometry_owned?L"geometry-owned":v==Capability::separate_authority?L"separate-authority":L"unavailable";
   o.Insert(hstring(k),winrt::Windows::Data::Json::JsonValue::CreateStringValue(value));
  }
  o.Insert(L"startup",winrt::Windows::Data::Json::JsonValue::CreateStringValue(L"unavailable"));
  return o;
 }
};
// No duplicate settings data model. Build exact native view only from safe
// stored state; protected fields stay absent or explicit false/empty in
// legacy form shim (never expose actual route/root/Brain/private identifiers).
inline JsonObject exposed(Snapshot s){
 s=ds::preview_safe(std::move(s),ds::DOT_HOME,L"");s.text[4].clear();s.text[5].clear();s.boolean[21]=false;s.boolean[22]=false;
 auto raw=JsonObject::Parse(ds::utf8_strict(ds::json_bytes(s)));
 for(auto key:{L"url",L"brainText",L"outputRoot",L"localVoice"})raw.Remove(key);return raw;
}
// New native review is stricter than legacy disk normalization: malformed
// values are not silently replaced by defaults after an exact native approval.
// Legacy valid scalar values still use the original clamp/round/trim rules.
inline bool reviewable_scalar(std::wstring_view key,ds::IJsonValue const& value,bool legacy){
 if(auto it=std::find(ds::bool_keys.begin(),ds::bool_keys.end(),key);it!=ds::bool_keys.end())
  return ds::is(value,ds::JsonValueType::Boolean);
 if(auto it=std::find(ds::number_keys.begin(),ds::number_keys.end(),key);it!=ds::number_keys.end()){
  auto n=ds::as_number(value);if(!n)return false;auto i=size_t(it-ds::number_keys.begin());
  if(i==6)return *n==720||*n==1080||*n==1440||*n==2160;
  if(legacy)return true;
  double lo=i==0?50:i==5?2:0,hi=i==0?150:i==1?100:i==5?5:180;
  return *n>=lo&&*n<=hi&&std::trunc(*n)==*n;
 }
 if(auto it=std::find(ds::enum_keys.begin(),ds::enum_keys.end(),key);it!=ds::enum_keys.end())
  return bool(ds::choose(value,size_t(it-ds::enum_keys.begin())));
 if(key==L"name"){
  auto t=ds::as_text(value);if(!t||ds::trim(*t).empty())return false;
  return legacy||ds::trim(*t).size()<=20;
 }
 if(key==L"shortcutChat"||key==L"shortcutVoice"){
  auto t=ds::as_text(value);return t&&t->size()<=40&&bool(ds::shortcut(*t,key==L"shortcutChat"));
 }
 return false;
}
inline std::optional<Snapshot> plan_form(Snapshot const& current,Capabilities const& caps,JsonObject const& request,JsonObject const& displayed){
 try{
  if(request.Size()>64)return {};auto old=exposed(current);JsonObject filtered;
  for(auto item:request){
   auto key=std::wstring(item.Key());auto value=item.Value();
   if(key==L"startup"){if(value.ValueType()!=winrt::Windows::Data::Json::JsonValueType::Boolean||value.GetBoolean())return {};continue;}
   if(index(key)==FieldCount||!old.HasKey(item.Key())||!displayed.HasKey(item.Key())||displayed.GetNamedValue(item.Key()).Stringify()!=old.GetNamedValue(item.Key()).Stringify())return {};
   if(value.Stringify()==old.GetNamedValue(item.Key()).Stringify())continue;
   if(caps.get(key)!=Capability::durable||!reviewable_scalar(key,value,false))return {};
   filtered.Insert(item.Key(),value);
  }
  return ds::form_update(current,Text(filtered.Stringify()));
 }catch(...){return {};}
}
// Explicit legacy migration candidate only (caller already obtained exact
// bounded local read approval and must freeze/recheck source identity/bytes).
// Preserve current values for absent legacy keys. No geometry (DIP mismatch),
// shortcuts, profile/route, Brain text, workspace, mic or device authority.
inline bool legacy_cosmetic_allow(std::wstring_view k){
 return k==L"name"||k==L"language"||k==L"uiStyle"||k==L"avatarStyle"||k==L"theme"||k==L"size"||k==L"animations"||
 k==L"hideToolsOnIdle"||k==L"greeting"||k==L"avatarTop"||k==L"chatTop"||k==L"chatSize"||k==L"replyBubbles"||
 k==L"adaptiveBubbles"||k==L"bubbleTone"||k==L"autoPopup"||k==L"showWhileOpen"||k==L"showText"||k==L"badge"||
 k==L"sound"||k==L"clippySound"||k==L"soundStyle"||k==L"replyVolume"||k==L"timeout"||k==L"peekTimeout"||
 k==L"chatTimeout"||k==L"pollSeconds"||k==L"showVoice"||k==L"showWrite"||k==L"showBrain"||k==L"readAloudButton"||k==L"showCoding";
}
struct LegacyPlan{Snapshot candidate;std::vector<Text> fields;};
inline std::optional<LegacyPlan> plan_legacy(Snapshot const& current,Capabilities const& caps,Text raw){
 if(raw.size()>262144)return {};
 try{
  if(!raw.empty()&&raw.front()==0xfeff)raw.erase(raw.begin());
  auto o=JsonObject::Parse(ds::preparse(raw));auto normalized=ds::normalized(o,true,ds::DOT_HOME);
  auto canonical=JsonObject::Parse(ds::utf8_strict(ds::json_bytes(normalized)));JsonObject filtered;std::vector<Text> imported;
  for(auto k:fields()){
   if(!legacy_cosmetic_allow(k)||caps.get(k)!=Capability::durable)continue;
   bool present=o.HasKey(hstring(k))||(k==L"chatTop"&&o.HasKey(L"top"));
   if(!present)continue;
   auto supplied=ds::field(o,k);
   if(k==L"chatTop"&&ds::nullish(supplied))supplied=ds::field(o,L"top");
   if(!reviewable_scalar(k,supplied,true))return {};
   filtered.Insert(hstring(k),canonical.GetNamedValue(hstring(k)));imported.emplace_back(k);
  }
  if(imported.empty())return {};
  return LegacyPlan{ds::form_update(current,Text(filtered.Stringify())),std::move(imported)};
 }catch(...){return {};}
}
struct FormOutcome{Transition storage;bool effects_applied=false,rolled_back=false,effect_diverged=false;};
using Effect=std::function<bool(Snapshot const& from,Snapshot const& to)>;
// Callback is trusted actual host effect transaction; must either apply and
// verify all changed effects, or report failure. On error call rollback with
// reversed state; no raw IPC callback. Device/route/Brain/root protected.
inline FormOutcome apply_form(Lifecycle& life,uint64_t owner,uint64_t now,Capabilities const& caps,JsonObject const& request,JsonObject const& shown,
                              bool exact_native_approval,Effect const& apply,Effect const& rollback){
 FormOutcome r;r.storage.generation=life.generation();
 if(!exact_native_approval||!apply||!rollback||!life.runtime_preflight(owner,now))return r;
 try{
  auto old=life.snapshot(owner);auto candidate=plan_form(old,caps,request,shown);if(!candidate)return r;
  if(ds::frame(old)==ds::frame(*candidate)){r.storage.changed=false;return r;}
  try{r.effects_applied=apply(old,*candidate);}catch(...){r.effects_applied=false;}
  if(!r.effects_applied){
   try{r.rolled_back=rollback(*candidate,old);}catch(...){}
   r.effect_diverged=!r.rolled_back;return r;
  }
  r.storage=life.runtime_update(owner,now,*candidate,true,false);
  if(!r.storage.persisted){
   try{r.rolled_back=rollback(*candidate,old);}catch(...){}
   r.effect_diverged=!r.rolled_back||r.storage.uncertain;
  }
  return r;
 }catch(...){return r;}
}
// Persist only exact observed actual native geometry after owner gesture and
// debounce, never renderer-supplied absolute paths or unbounded coordinates.
// Physical desktop anchor in native DPI-aware host; legacy coordinates are
// NOT automatically migrated because old Electron logical monitor units may
// differ. Panel sizes use old logical DIP minima and max1100.
struct Geometry{std::optional<geom::Point> anchor;std::array<std::optional<geom::Size>,7> panels{};};
inline std::optional<Geometry> geometry_from(Snapshot const& s,Capabilities const& caps){
 if(!caps.geometry())return {};
 Geometry g;
 if(s.coordinates[0]&&s.coordinates[1]){
  auto x=*s.coordinates[0],y=*s.coordinates[1];if(std::isfinite(x)&&std::isfinite(y)&&x>=INT_MIN&&x<=INT_MAX&&y>=INT_MIN&&y<=INT_MAX)g.anchor=geom::Point{int(x),int(y)};
 }
 for(size_t i=0;i<7;i++)if(auto p=s.panels[i])g.panels[i]=geom::Size{p->first,p->second};return g;
}
inline geom::Point restored_anchor(Geometry const& g,geom::Rect work,unsigned size,unsigned dpi){
 auto a=geom::base(size,dpi);return g.anchor?geom::clampAnchor(*g.anchor,a,work):geom::dock(work,a,dpi);
}
inline Transition persist_geometry(Lifecycle& life,uint64_t owner,uint64_t now,Capabilities const& caps,Geometry const& observed,
                                  bool exact_native_gesture,bool actual_effect_verified){
 Transition r;r.generation=life.generation();if(!caps.geometry()||!exact_native_gesture||!actual_effect_verified)return r;
 try{
  auto candidate=life.snapshot(owner);
  if(observed.anchor){candidate.coordinates[0]=double(observed.anchor->x);candidate.coordinates[1]=double(observed.anchor->y);}
  for(size_t i=0;i<7;i++)if(auto p=observed.panels[i]){
   auto [w,h]=ds::panel_min[i];if(p->w<w||p->h<h||p->w>1100||p->h>1100)return r;
   candidate.panels[i]=std::pair{uint16_t(p->w),uint16_t(p->h)};
  }
  if(ds::frame(candidate)==ds::frame(life.snapshot(owner)))return r;
  return life.runtime_update(owner,now,std::move(candidate),true,true);
 }catch(...){return r;}
}
// Exact old schedulePoll/checkReplies/ecoMode guards. This is a pure policy
// helper until the actual host scheduler invokes it and verifies effects.
// It never stops a controller, opens WebView or grants permission.
struct PollFacts{bool alive=false,sleeping=false,quitting=false,latest_pending=false,official_visible=false,busy=false,requested_reply=false,calling=false,auto_read_pending=false;};
inline std::optional<uint32_t> next_poll(Snapshot const& s,PollFacts f,std::optional<uint32_t> explicit_delay={}){
 if(!f.alive||f.sleeping||f.quitting)return {};
 if(explicit_delay)return explicit_delay;
 if(f.latest_pending&&!f.official_visible)return 750;
 if(f.busy||f.requested_reply||f.calling||f.auto_read_pending)return 1000;
 return std::clamp(uint32_t(s.number[5])*1000,2000u,5000u);
}
inline uint32_t minimum_poll_interval(Snapshot const& s,PollFacts f){return f.busy||f.requested_reply||f.calling?1000:std::clamp(uint32_t(s.number[5])*1000,2000u,5000u);}
struct EcoFacts{uint64_t now=0,last_activity=0;bool collapsed=false,official_visible=false,connected=false,exact_route=false,ready=false,busy=false,sending=false,requested_reply=false,calling=false,coding=false,draft=false,attachments=false,review=false,auto_read_pending=false,read_in_flight=false,modal=false,official_idle_verified=false;};
inline bool eco_sleep(Snapshot const& s,EcoFacts f){
 return s.boolean[13]&&f.now>=f.last_activity&&f.now-f.last_activity>8*60*1000&&f.collapsed&&!f.official_visible&&f.connected&&f.exact_route&&f.ready&&f.official_idle_verified&&!f.busy&&!f.sending&&!f.requested_reply&&!f.calling&&!f.coding&&!f.draft&&!f.attachments&&!f.review&&!f.auto_read_pending&&!f.read_in_flight&&!f.modal;
}
// Reuse direct current unified Blood timeout helpers; no alternate policy.
inline uint32_t panel_tag(std::wstring_view p){return p==L"chat"?1:p==L"peek"?2:p==L"reply"?3:0;}
inline uint32_t seconds(Snapshot const& s,std::wstring_view panel){auto n=dotty_panel_seconds(panel_tag(panel),s.number[4],s.number[3],s.number[2]);return blood_last_trap_code()==0&&n>=0?uint32_t(n):0;}
struct FadeFacts{bool editing=false,hovered=false,attachments=false,sending=false,dictating=false,focused=false,dialog=false,calling=false,review=false;};
inline uint32_t fade_bits(FadeFacts f){return uint32_t(f.editing)|(uint32_t(f.hovered)<<1)|(uint32_t(f.attachments)<<2)|(uint32_t(f.sending)<<3)|(uint32_t(f.dictating)<<4)|(uint32_t(f.focused)<<5)|(uint32_t(f.dialog)<<6)|(uint32_t(f.calling)<<7)|(uint32_t(f.review)<<8);}
inline bool can_fade(FadeFacts f){return dotty_panel_can_fade(fade_bits(f)&31)==1&&blood_last_trap_code()==0;}
inline bool can_dismiss(std::wstring_view panel,bool explicit_reply,FadeFacts f){return dotty_panel_can_dismiss(panel_tag(panel),explicit_reply?1:0,fade_bits(f))==1&&blood_last_trap_code()==0;}
}
