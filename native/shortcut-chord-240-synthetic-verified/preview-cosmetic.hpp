#pragma once
#include "native-settings.hpp"
#include "settings-reviewed-scalar.hpp"
#include <array>
namespace dotty_preview {
namespace ds=dotty_settings;using winrt::hstring;using winrt::Windows::Data::Json::JsonObject;using winrt::Windows::Data::Json::JsonValueType;
inline constexpr std::array<std::wstring_view,24> cosmetic_fields={L"theme",L"language",L"uiStyle",L"avatarStyle",L"size",L"chatSize",L"bubbleTone",L"animations",L"hideToolsOnIdle",L"greeting",L"avatarTop",L"chatTop",L"replyBubbles",L"adaptiveBubbles",L"autoPopup",L"showWhileOpen",L"showText",L"badge",L"showVoice",L"showWrite",L"showBrain",L"showCoding",L"name",L"shortcutChat"};
inline bool is_cosmetic(std::wstring_view k){return std::find(cosmetic_fields.begin(),cosmetic_fields.end(),k)!=cosmetic_fields.end();}
inline bool preview_chat_shortcut(ds::IJsonValue const& v){
 auto raw=ds::as_text(v);if(!raw||raw->size()>40)return false;
 auto normalized=ds::shortcut(*raw,true);return normalized&&(normalized->empty()||*normalized==L"Control+Alt+Shift");
}
inline ds::Snapshot safe_preview_snapshot(ds::Snapshot s){
 // Disk, local form, and settings enum values never grant devices, output root,
 // physical sound, remote route authority or persisted Brain/system instructions.
 s=ds::preview_safe(std::move(s),ds::DOT_HOME,L"");s.boolean[11]=s.boolean[12]=s.boolean[18]=s.boolean[21]=s.boolean[22]=s.boolean[23]=false;s.text[4].clear();s.text[5].clear();
 // Previous native preview never exposed or registered this field; D was
 // a built-in unsupported default, not an accepted native preference.
 // User explicitly chose the one-hand chord. Blank remains an explicit
 // disable; do not activate any other persisted/legacy standard shortcut.
 if(s.text[0]==L"Control+Alt+Shift+D")s.text[0]=L"Control+Alt+Shift";
 else if(s.text[0]!=L"Control+Alt+Shift")s.text[0].clear();
 return s;
}
inline JsonObject preview_cosmetics(ds::Snapshot const& s){auto raw=JsonObject::Parse(ds::utf8_strict(ds::json_bytes(s)));JsonObject out;for(auto k:cosmetic_fields)out.Insert(hstring(k),raw.GetNamedValue(hstring(k)));return out;}
class CosmeticSettings {
 ds::Snapshot current_{};
 public:
 explicit CosmeticSettings(JsonObject const& seed):current_(safe_preview_snapshot(ds::normalize(std::wstring(seed.Stringify()),false,ds::DOT_HOME))) {ds::frame(current_);}
 ds::Snapshot const& snapshot()const{return current_;}
 JsonObject exposed()const{return preview_cosmetics(current_);}
 // Only persisted cosmetics, not route, auth, local files or permissions.
 bool restore(ds::Snapshot const& disk){try{auto cosmetics=preview_cosmetics(safe_preview_snapshot(disk));auto trial=safe_preview_snapshot(ds::form_update(current_,std::wstring(cosmetics.Stringify())));ds::frame(trial);current_=std::move(trial);return true;}catch(...){return false;}}
 bool apply(JsonObject const& request,JsonObject const& displayed){
  try{auto exact=exposed();JsonObject filtered;
   // Validate RAW reviewed local input before normalization. Service receives
   // canonical values, so it cannot detect invalid raw input normalized upstream.
   for(auto kv:exact)if(!displayed.HasKey(kv.Key())||displayed.GetNamedValue(kv.Key()).Stringify()!=kv.Value().Stringify())return false;
   for(auto kv:request){auto key=std::wstring(kv.Key());if(is_cosmetic(key)){
    if(key==L"shortcutChat"&&!preview_chat_shortcut(kv.Value()))return false;
    if(kv.Value().Stringify()!=exact.GetNamedValue(kv.Key()).Stringify()&&!dotty_reviewed_settings::reviewable_scalar(key,kv.Value(),false))return false;
    filtered.Insert(kv.Key(),kv.Value());}
   else if(key==L"startup"){if(kv.Value().ValueType()!=JsonValueType::Boolean||kv.Value().GetBoolean())return false;}
   else if(!displayed.HasKey(kv.Key())||displayed.GetNamedValue(kv.Key()).Stringify()!=kv.Value().Stringify())return false;}
   auto trial=safe_preview_snapshot(ds::form_update(current_,std::wstring(filtered.Stringify())));ds::frame(trial);current_=std::move(trial);return true;
  }catch(...){return false;}
 }
};
// Native strip approval receives only exact host-owned WM_COMMAND from the
// expected native button, never renderer input or same-origin message alone.
struct ApprovalContext{uint32_t local_generation;uint32_t remote_generation;uint32_t request_id;uint64_t settings_revision;bool exact,visible;std::wstring panel;bool operator==(ApprovalContext const&)const=default;};
class ApprovalStripGate{
 std::optional<ApprovalContext> context_;HWND button_{};uint64_t deadline_{};
 public:
 bool begin(ApprovalContext c,HWND owned_button,uint64_t now){if(context_||!c.exact||!c.visible||!c.local_generation||!c.request_id||!owned_button||!IsWindow(owned_button)||now>UINT64_MAX-15000)return false;context_=std::move(c);button_=owned_button;deadline_=now+15000;return true;}
 bool pending()const{return bool(context_);}
 bool expired(uint64_t now)const{return context_&&now>=deadline_;}
 void cancel(){context_.reset();button_=nullptr;deadline_=0;}
 bool accept(ApprovalContext const& current,HWND source,int notification,uint64_t now){if(!context_||source!=button_||notification!=BN_CLICKED||!IsWindow(source)||current!=*context_||now>=deadline_)return false;cancel();return true;}
};
}