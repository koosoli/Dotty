#pragma once
#include "native-settings.hpp"
namespace dotty_reviewed_settings {
namespace ds=dotty_settings;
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
}
