#pragma once
#include "preview-cosmetic.hpp"
#include "settings-reviewed-scalar.hpp"
#include <array>
#include <cstdint>
namespace dotty_appearance {
using dotty_preview::JsonObject;using dotty_preview::hstring;using dotty_settings::Text;
using dotty_settings::IJsonValue;
// One local owner-thread evidence record, not another settings model/store.
// A trusted host reads immutable prefs and reports actual observations; a DOM
// response/state echo alone is never effect evidence. No route/mic/Brain/root.
enum class EffectKind{native_visual,native_topmost,local_render,local_toolbar,local_panel_bounds,local_panel_topmost,actual_motion,actual_greeting,exact_reply,actual_reply_geometry,exact_reply_redaction,actual_unread};
enum class State{not_loaded,pending,verified,failed};
struct Field{std::wstring_view key;EffectKind kind;bool exact_route_required;};
inline constexpr std::array<Field,23> Fields={{{L"theme",EffectKind::native_visual,false},{L"language",EffectKind::local_render,false},
 {L"uiStyle",EffectKind::local_render,false},{L"avatarStyle",EffectKind::native_visual,false},{L"size",EffectKind::native_visual,false},
 {L"chatSize",EffectKind::local_panel_bounds,false},{L"bubbleTone",EffectKind::local_render,false},{L"animations",EffectKind::actual_motion,false},
 {L"hideToolsOnIdle",EffectKind::local_toolbar,false},{L"greeting",EffectKind::actual_greeting,false},{L"avatarTop",EffectKind::native_topmost,false},
 {L"chatTop",EffectKind::local_panel_topmost,false},{L"replyBubbles",EffectKind::exact_reply,true},{L"adaptiveBubbles",EffectKind::actual_reply_geometry,true},
 {L"autoPopup",EffectKind::exact_reply,true},{L"showWhileOpen",EffectKind::exact_reply,true},{L"showText",EffectKind::exact_reply_redaction,true},
 {L"badge",EffectKind::actual_unread,true},{L"showVoice",EffectKind::local_toolbar,false},{L"showWrite",EffectKind::local_toolbar,false},
 {L"showBrain",EffectKind::local_toolbar,false},{L"showCoding",EffectKind::local_toolbar,false},{L"name",EffectKind::local_render,false}}};
inline size_t field_index(std::wstring_view key){auto it=std::find_if(Fields.begin(),Fields.end(),[&](Field f){return f.key==key;});return size_t(it-Fields.begin());}
struct Scope{uint64_t owner=0,local_generation=0,revision=0,route_generation=0;bool operator==(Scope const&)const=default;};
struct Observation{Scope scope;std::wstring key;EffectKind kind;IJsonValue value{nullptr};bool actual_owner_effect=false,exact_visible_surface=false,exact_verified_route=false;};
class Hydration {
 uint64_t owner_;DWORD thread_;Scope scope_{},last_{};JsonObject expected_{nullptr};std::array<State,Fields.size()> state_{};bool persisted_=false;
 bool local(uint64_t owner)const{return owner==owner_&&thread_==GetCurrentThreadId();}
 void reset(){expected_=nullptr;scope_={};state_.fill(State::not_loaded);persisted_=false;}
public:
 explicit Hydration(uint64_t owner):owner_(owner),thread_(GetCurrentThreadId()){if(!owner_)throw std::runtime_error("appearance owner");state_.fill(State::not_loaded);}
 // Only the static private settings binding may pass a verified readback.
 // Exact 23 safe keys, bounded strict native values. Never imports account,
 // profile, route or bearer metadata. No file write or remote operation here.
 bool begin(Scope scope,JsonObject const& readback,bool verified_private_readback){
  if(!local(scope.owner)||!scope.local_generation||!scope.revision||!verified_private_readback||readback.Size()!=Fields.size()||scope.local_generation<last_.local_generation||scope.revision<last_.revision||scope.route_generation<last_.route_generation)return false;
  try{JsonObject exact;for(auto f:Fields){if(!readback.HasKey(hstring(f.key)))return false;auto v=readback.GetNamedValue(hstring(f.key));if(!dotty_reviewed_settings::reviewable_scalar(f.key,v,false))return false;exact.Insert(hstring(f.key),v);}
   expected_=std::move(exact);scope_=last_=scope;state_.fill(State::pending);persisted_=true;return true;
  }catch(...){return false;}
 }
 // Local owner generation/revision change invalidates all applied evidence.
 // Route change alone invalidates response evidence only; local cosmetics
 // are not account grants and do not become automatically re-approved.
 bool change_scope(Scope next){
  if(!local(next.owner)||!persisted_||!next.local_generation||!next.revision||next.local_generation<scope_.local_generation||next.revision<scope_.revision||next.route_generation<scope_.route_generation)return false;
  if(next.local_generation!=scope_.local_generation||next.revision!=scope_.revision){last_=next;reset();return false;}
  if(next.route_generation!=scope_.route_generation)for(size_t i=0;i<Fields.size();i++)if(Fields[i].exact_route_required)state_[i]=State::pending;
  scope_=last_=next;return true;
 }
 bool observe(Observation const& o){
  if(!local(o.scope.owner)||!persisted_||o.scope!=scope_||!o.actual_owner_effect||!o.exact_visible_surface||!o.value)return false;
  auto i=field_index(o.key);if(i==Fields.size()||o.kind!=Fields[i].kind||(Fields[i].exact_route_required&&(!scope_.route_generation||!o.exact_verified_route)))return false;
  try{if(!dotty_reviewed_settings::reviewable_scalar(o.key,o.value,false)){state_[i]=State::failed;return false;}
   bool same=o.value.Stringify()==expected_.GetNamedValue(hstring(o.key)).Stringify();state_[i]=same?State::verified:State::failed;return same;
  }catch(...){state_[i]=State::failed;return false;}
 }
 State status(uint64_t owner,std::wstring_view key)const{auto i=field_index(key);return local(owner)&&i<Fields.size()?state_[i]:State::not_loaded;}
 bool loaded(uint64_t owner)const{return local(owner)&&persisted_;}
 size_t verified_count(uint64_t owner)const{return local(owner)?size_t(std::count(state_.begin(),state_.end(),State::verified)):0;}
 void invalidate(uint64_t owner){if(local(owner))reset();}
};
}
