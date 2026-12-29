#define _WIN32_WINNT 0x0A00
#include "local-panel.cpp"
#include "preview-cosmetic.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
using dotty_local::PanelState;using dotty_preview::CosmeticSettings;using dotty_preview::is_cosmetic;using winrt::Windows::Data::Json::JsonObject;using winrt::Windows::Data::Json::JsonValue;using winrt::Windows::Data::Json::JsonValueType;
int main(){winrt::init_apartment(winrt::apartment_type::single_threaded);assert(blood_thread_enter()==0);{
 wchar_t b[32768]{};auto n=GetModuleFileNameW(nullptr,b,32768);assert(n&&n<32768);auto root=std::filesystem::path(std::wstring(b,n)).parent_path();
 std::ifstream in(root/L"preview-state.json",std::ios::binary);assert(in);std::string bytes((std::istreambuf_iterator<char>(in)),{});auto initial=JsonObject::Parse(winrt::to_hstring(bytes));
 auto prefs=initial.GetNamedObject(L"preferences");prefs.Insert(L"localVoice",JsonValue::CreateStringValue(L"Synthetic saved voice"));initial.Insert(L"preferences",prefs);
 PanelState panel(std::wstring(initial.Stringify()));CosmeticSettings c(prefs);panel.set_preview_cosmetics(c.exposed());
 auto state=panel.snapshot();auto cap=state.GetNamedObject(L"nativeSettingsCapabilities");auto displayed=state.GetNamedObject(L"preferences");
 int checks=0;auto v=[&](bool ok){assert(ok);++checks;};v(cap.GetNamedNumber(L"version")==1&&cap.GetNamedArray(L"writable").Size()==23&&cap.GetNamedArray(L"partial").Size()==4);
 for(auto flag:cap.GetNamedObject(L"audio"))v(flag.Value().ValueType()==JsonValueType::Boolean&&!flag.Value().GetBoolean());
 auto voice=displayed.GetNamedString(L"localVoice"),engine=displayed.GetNamedString(L"speechEngine"),chatSize=displayed.GetNamedString(L"chatSize");
 JsonObject req;for(auto k:cap.GetNamedArray(L"writable")){auto name=k.GetString();v(is_cosmetic(std::wstring(name))&&displayed.HasKey(name));req.Insert(name,displayed.GetNamedValue(name));}
 v(req.Size()==23&&!req.HasKey(L"speechEngine")&&!req.HasKey(L"rememberMic")&&!req.HasKey(L"chatSize"));
 req.Insert(L"size",JsonValue::CreateNumberValue(140));req.Insert(L"theme",JsonValue::CreateStringValue(L"mint"));req.Insert(L"bubbleTone",JsonValue::CreateStringValue(L"dark"));
 v(c.apply(req,displayed));panel.set_preview_cosmetics(c.exposed());state=panel.snapshot();displayed=state.GetNamedObject(L"preferences");
 v(displayed.GetNamedNumber(L"size")==140&&displayed.GetNamedString(L"theme")==L"mint"&&displayed.GetNamedString(L"bubbleTone")==L"dark");
 v(displayed.GetNamedString(L"localVoice")==voice&&displayed.GetNamedString(L"speechEngine")==engine&&displayed.GetNamedString(L"chatSize")==chatSize);
 v(!displayed.GetNamedBoolean(L"micApproved")&&!displayed.GetNamedBoolean(L"rememberMic"));
 v(displayed.GetNamedString(L"shortcutChat")==L"Control+Alt+Shift");
 auto noChord=JsonObject::Parse(L"{\"shortcutChat\":\"\"}");
 v(c.apply(noChord,displayed)&&c.exposed().GetNamedString(L"shortcutChat").empty());
 panel.set_preview_cosmetics(c.exposed());displayed=panel.snapshot().GetNamedObject(L"preferences");
 auto chord=JsonObject::Parse(L"{\"shortcutChat\":\"Strg+Alt+Umschalt\"}");
 v(c.apply(chord,displayed)&&c.exposed().GetNamedString(L"shortcutChat")==L"Control+Alt+Shift");
 panel.set_preview_cosmetics(c.exposed());displayed=panel.snapshot().GetNamedObject(L"preferences");
 auto stable=c.exposed().Stringify();
 v(!c.apply(JsonObject::Parse(L"{\"shortcutChat\":\"Control+Alt+Shift+D\"}"),displayed)&&c.exposed().Stringify()==stable);
 v(!c.apply(JsonObject::Parse(L"{\"shortcutChat\":\"Control+Shift+X\"}"),displayed)&&c.exposed().Stringify()==stable);
 for(auto raw:{L"{\"speechEngine\":\"nano\"}",L"{\"rememberMic\":true}",L"{\"startup\":true}",L"{\"localVoice\":\"Forged voice\"}",L"{\"nativeSettingsCapabilities\":{}}",L"{\"size\":140.5}",L"{\"bubbleTone\":\"white\"}"}){
  auto bad=JsonObject::Parse(raw);v(!c.apply(bad,displayed)&&c.exposed().Stringify()==stable);}
 auto stale=JsonObject::Parse(displayed.Stringify());stale.Insert(L"theme",JsonValue::CreateStringValue(L"rose"));v(!c.apply(req,stale)&&c.exposed().Stringify()==stable);
 // This actual native projection and validation fixture intentionally never
 // invokes a controller, WebView, user message, device, file picker or durable
 // app store. Actual physical gesture proof remains independent.
 std::cout<<"PASS 235 native settings capability/form validation "<<checks<<" synthetic checks\n";
 }blood_thread_leave();winrt::uninit_apartment();}
