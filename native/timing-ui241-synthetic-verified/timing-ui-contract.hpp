#pragma once
#include "timing-record.hpp"
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Data.Json.h>
#include <cmath>
#include <string_view>
namespace dotty_timing_ui {
using namespace dotty_timing;using winrt::hstring;using winrt::Windows::Data::Json::JsonObject;using winrt::Windows::Data::Json::JsonArray;using winrt::Windows::Data::Json::JsonValue;using winrt::Windows::Data::Json::IJsonValue;using winrt::Windows::Data::Json::JsonValueType;
inline constexpr std::array<std::wstring_view,4> names={L"timeout",L"peekTimeout",L"chatTimeout",L"pollSeconds"};
// All flags are trusted actual host facts, never derived from raw renderer
// request. State alone or a verified synthetic disk test isn't effect proof.
struct Gate{State store=State::unavailable;bool verifiedReadback=false,effectBound=false,transactionBound=false,ownerReady=false,uncertain=false;
 bool readable()const{return verifiedReadback&&effectBound&&(store==State::empty||store==State::ready||store==State::full);}
 bool writable()const{return readable()&&transactionBound&&ownerReady&&!uncertain&&(store==State::empty||store==State::ready);}
};
inline bool timing_name(std::wstring_view key){return std::find(names.begin(),names.end(),key)!=names.end();}
inline std::array<uint16_t,4> fields(Values v){return {v.reply,v.peek,v.chat,v.poll};}
inline std::optional<uint16_t> exact_number(IJsonValue const& v,size_t index){try{if(index>=4||v.ValueType()!=JsonValueType::Number)return {};auto n=v.GetNumber();if(!std::isfinite(n)||std::floor(n)!=n||n<0||n>180||(index==3&&(n<2||n>5)))return {};return uint16_t(n);}catch(...){return {};}}
// Compose into actual host-generated presentation; never replace audio or
// other capability fields. Default gate doesn't enable timing at all.
inline JsonObject project(JsonObject const& current_capabilities,Gate const& gate){auto caps=JsonObject::Parse(current_capabilities.Stringify());JsonArray writable;for(auto item:caps.GetNamedArray(L"writable")){auto key=item.GetString();if(!timing_name(std::wstring_view(key)))writable.Append(item);}if(gate.writable())for(auto key:names)writable.Append(JsonValue::CreateStringValue(hstring(key)));caps.Insert(L"writable",writable);JsonObject meta;meta.Insert(L"available",JsonValue::CreateBooleanValue(gate.readable()));meta.Insert(L"writable",JsonValue::CreateBooleanValue(gate.writable()));meta.Insert(L"full",JsonValue::CreateBooleanValue(gate.store==State::full));meta.Insert(L"uncertain",JsonValue::CreateBooleanValue(gate.uncertain||gate.store==State::uncertain));caps.Insert(L"timing",meta);return caps;}
struct Split{JsonObject appearance;Values timing{};bool changed=false;};
// Split reviewed raw normal Save into two domains. Caller uses the existing
// exact native manual-gesture gate first; this function grants no mutation.
// A missing timing field set is appearance-only. If supplied, all four must
// be present, exact numeric type/range, displayed snapshot equals actual.
inline std::optional<Split> split(JsonObject const& raw,JsonObject const& displayed,Values actual,Gate const& gate){try{if(!actual.valid())return{};Split out;out.timing=actual;auto old=fields(actual),next=old;size_t supplied=0;std::array<bool,4> seen{};
 for(auto kv:raw){auto key=kv.Key();auto k=std::wstring_view(key);auto it=std::find(names.begin(),names.end(),k);if(it==names.end()){out.appearance.Insert(kv.Key(),kv.Value());continue;}auto i=size_t(it-names.begin());if(seen[i])return {};seen[i]=true;++supplied;auto value=exact_number(kv.Value(),i);if(!value||!displayed.HasKey(kv.Key())||exact_number(displayed.GetNamedValue(kv.Key()),i)!=std::optional<uint16_t>(old[i]))return{};next[i]=*value;}
 if(supplied==0)return out;if(supplied!=names.size())return{};out.timing=Values{next[0],next[1],next[2],next[3]};out.changed=out.timing!=actual;if(out.changed&&!gate.writable())return{};return out;
 }catch(...){return{};}}
// Only host may call after exact verified persisted receipt and actual effect
// admission. This preserves current actual safe values when a backend isn't
// ready, rather than silently loading the inactive v2 appearance defaults.
inline bool apply_verified_values(JsonObject& preferences,Values v,bool exact_actual_effect){if(!v.valid()||!exact_actual_effect)return false;try{auto next=JsonObject::Parse(preferences.Stringify());auto values=fields(v);for(size_t i=0;i<names.size();++i)next.Insert(hstring(names[i]),JsonValue::CreateNumberValue(values[i]));preferences=next;return true;}catch(...){return false;}}
}
