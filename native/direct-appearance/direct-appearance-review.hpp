#pragma once
#include "preview-cosmetic.hpp" // defines NOMINMAX before Windows.h
#include "manual-gesture.hpp"
#include <array>
namespace dotty_direct_appearance {
using dotty_preview::CosmeticSettings;using dotty_preview::JsonObject;using dotty_preview::hstring;
enum class Mode{durable,session_explicit,blocked};
// Trusted host snapshot captured with the successful native Save down/up.
// This is not renderer metadata or a second gesture issuer. Session mode only
// if the exact owned Save control clearly stated no persistent change.
struct Intent{dotty_manual::Scope scope;Mode mode=Mode::blocked;bool retention_disclosed=false;};
struct Plan{JsonObject exact_request;JsonObject candidate;Mode mode;bool retain_latest_three;bool changed;};
inline bool known_old_field(std::wstring_view k){
 namespace ds=dotty_settings;
 return std::find(ds::bool_keys.begin(),ds::bool_keys.end(),k)!=ds::bool_keys.end()||std::find(ds::number_keys.begin(),ds::number_keys.end(),k)!=ds::number_keys.end()||std::find(ds::enum_keys.begin(),ds::enum_keys.end(),k)!=ds::enum_keys.end()||std::find(ds::text_keys.begin(),ds::text_keys.end(),k)!=ds::text_keys.end()||k==L"panelSizes"||k==L"x"||k==L"y"||k==L"startup";
}
inline bool private_raw_field(std::wstring_view k){return k==L"url"||k==L"brainText"||k==L"outputRoot";}
// All direct authority from one-use physical bridge gate. Consume before raw
// validation (bad/stale data cannot replay the gesture). Exact current form
// values must agree with privileged owner snapshot; never normalize invalid
// raw fields into an approved default. Existing strict CosmeticSettings only.
inline std::optional<Plan> review(dotty_manual::Gate& gate,Intent intent,dotty_manual::Scope current_scope,dotty_manual::Admission admission,
                                 dotty_manual::Gesture gesture,std::optional<POINT> point,uint64_t now,Mode current_mode,
                                 JsonObject const& raw,JsonObject const& displayed,CosmeticSettings const& current){
 if(!gate.take(current_scope,admission,gesture,point,now))return {};
 if(!current_scope.settings||current_scope.kind!=dotty_manual::Kind::save||gesture!=dotty_manual::Gesture::click||intent.scope!=current_scope||intent.mode==Mode::blocked||current_mode!=intent.mode)return {};
 try{
  if(raw.Size()>64||!raw.Size()||raw.Stringify().size()>16384||displayed.Size()>64||displayed.Stringify().size()>32768)return {};
  auto exact=current.exposed();JsonObject only_cosmetic;
  for(auto item:raw){auto k=std::wstring(item.Key());if(private_raw_field(k)||!known_old_field(k))return {};
   if(dotty_preview::is_cosmetic(k)){only_cosmetic.Insert(item.Key(),item.Value());continue;}
   // Old full form may include unchanged disabled controls. Ignore them
   // entirely, but never let changed authority, startup, shortcut, geometry or
   // device/voice fields travel to the direct appearance mutation.
   if(k==L"startup"){if(item.Value().ValueType()!=winrt::Windows::Data::Json::JsonValueType::Boolean||item.Value().GetBoolean()||!displayed.HasKey(item.Key())||displayed.GetNamedValue(item.Key()).Stringify()!=item.Value().Stringify())return {};}
   else if(!displayed.HasKey(item.Key())||displayed.GetNamedValue(item.Key()).Stringify()!=item.Value().Stringify())return {};
  }
  if(!only_cosmetic.Size())return {};
  CosmeticSettings trial(exact);if(!trial.apply(only_cosmetic,displayed))return {};
  auto candidate=trial.exposed();bool changed=candidate.Stringify()!=exact.Stringify();
  return Plan{std::move(only_cosmetic),std::move(candidate),intent.mode,intent.mode==Mode::durable&&intent.retention_disclosed,changed};
 }catch(...){return {};}
}
}
