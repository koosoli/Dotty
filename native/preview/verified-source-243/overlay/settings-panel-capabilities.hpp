#pragma once
#include <array>
#include <string_view>
#include <winrt/Windows.Data.Json.h>
namespace dotty_settings_capability {
using winrt::Windows::Data::Json::JsonObject;using winrt::Windows::Data::Json::JsonArray;using winrt::Windows::Data::Json::JsonValue;
// Actual 233 UI effects only, not the native validator's wider 51 fields.
// chatSize is safely stored but has no native full-window size effect yet.
inline constexpr std::array<std::wstring_view,23> writable={L"theme",L"language",L"uiStyle",L"avatarStyle",L"size",L"bubbleTone",L"animations",L"hideToolsOnIdle",L"greeting",L"avatarTop",L"chatTop",L"replyBubbles",L"adaptiveBubbles",L"autoPopup",L"showWhileOpen",L"showText",L"badge",L"showVoice",L"showWrite",L"showBrain",L"showCoding",L"name",L"shortcutChat"};
inline constexpr std::array<std::wstring_view,4> partial={L"chatTop",L"showVoice",L"showCoding",L"shortcutChat"};
inline constexpr std::array<std::wstring_view,3> unavailable_actions={L"speech-test",L"change-voice",L"sleep-now"};
struct AudioFlags {
 bool ttsLocalAvailable=false,ttsNanoAvailable=false,ttsOfficialAvailable=false;
 bool ttsVoiceCatalogAvailable=false,ttsSampleAvailable=false,ttsReadAvailable=false,ttsAutoAvailable=false,ttsSoundAvailable=false;
 bool ttsPreferencesWritable=false,micDictationAvailable=false,micCallAvailable=false,micRememberAvailable=false;
};
// Read-only capability status, not a settings value or permission. Future
// host sets these from actual integrated owner-scoped providers and receipts.
inline JsonObject audio_status(AudioFlags const& a){JsonObject o;
 auto put=[&](std::wstring_view k,bool v){o.Insert(winrt::hstring(k),JsonValue::CreateBooleanValue(v));};
 put(L"ttsLocalAvailable",a.ttsLocalAvailable);put(L"ttsNanoAvailable",a.ttsNanoAvailable);put(L"ttsOfficialAvailable",a.ttsOfficialAvailable);
 put(L"ttsVoiceCatalogAvailable",a.ttsVoiceCatalogAvailable);put(L"ttsSampleAvailable",a.ttsSampleAvailable);put(L"ttsReadAvailable",a.ttsReadAvailable);put(L"ttsAutoAvailable",a.ttsAutoAvailable);put(L"ttsSoundAvailable",a.ttsSoundAvailable);
 put(L"ttsPreferencesWritable",a.ttsPreferencesWritable);put(L"micDictationAvailable",a.micDictationAvailable);put(L"micCallAvailable",a.micCallAvailable);put(L"micRememberAvailable",a.micRememberAvailable);return o;}
inline JsonObject state(){JsonObject caps;caps.Insert(L"version",JsonValue::CreateNumberValue(1));caps.Insert(L"audio",audio_status({}));
 auto list=[](auto const& values){JsonArray a;for(auto k:values)a.Append(JsonValue::CreateStringValue(winrt::hstring(k)));return a;};
 caps.Insert(L"writable",list(writable));caps.Insert(L"partial",list(partial));caps.Insert(L"unavailableActions",list(unavailable_actions));return caps;}
}
