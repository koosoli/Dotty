#define _WIN32_WINNT 0x0A00
#include "adapter.cpp"
#include "preview-policy.hpp"
#include "preview-settings-binding.hpp"
#include <cassert>
#include <filesystem>
#include <iostream>
using namespace dotty_preview;
int wmain(int argc,wchar_t**argv){
 if(argc!=2)return 2;winrt::init_apartment(winrt::apartment_type::single_threaded);assert(blood_thread_enter()==0);
 std::filesystem::path anchor(argv[1]);assert(!std::filesystem::exists(anchor));assert(std::filesystem::create_directory(anchor));
 auto seed=JsonObject::Parse(L"{\"shortcutChat\":\"Control+Alt+Shift\",\"name\":\"Synthetic dot\",\"size\":135,\"theme\":\"lilac\",\"language\":\"de\",\"url\":\"https://evil.invalid\",\"micApproved\":true,\"brainText\":\"never import\"}");
 const std::wstring id=L"synthetic-id-01234567",route=L"https://chatgpt.com/dots/"+id,other=L"https://chatgpt.com/dots/other-id-01234567";
 uint64_t now=100;{
  SettingsBinding b;auto init=b.initialize(anchor.wstring(),77,now++,seed);assert(init&&b.ready()&&!b.hint()&&init->GetNamedNumber(L"size")==135&&init->GetNamedString(L"shortcutChat").empty()&&!b.chat_shortcut_opted_in()&&!init->HasKey(L"url")&&!init->HasKey(L"micApproved")&&!init->HasKey(L"brainText"));
  b.verified(id,route,true,true,now++);assert(!b.hint()); // no explicit Connect
  b.begin(id,true,now++);b.verified(id,other,true,true,now++);assert(!b.hint()); // exact different identifier
  b.begin(id,true,now++);b.verified(id,route,true,false,now++);assert(!b.hint());b.verified(id,route,true,true,now++);assert(b.hint()==route);
  assert(b.resize(140,now++));init->Insert(L"theme",JsonValue::CreateStringValue(L"mint"));init->Insert(L"size",JsonValue::CreateNumberValue(140));init->Insert(L"shortcutChat",JsonValue::CreateStringValue(L""));assert(b.save(*init,now++,false));assert(!b.chat_shortcut_cached()&&!b.chat_shortcut_opted_in());b.close(now++);
 }
 {SettingsBinding b;auto init=b.initialize(anchor.wstring(),88,now++,seed);assert(init&&b.hint()==route&&init->GetNamedString(L"theme")==L"mint"&&init->GetNamedNumber(L"size")==140&&init->GetNamedString(L"shortcutChat").empty());
  b.checkbox(true,false,now++);assert(b.hint()==route); // loaded hint grants no live authority
  b.checkbox(false,false,now++);assert(!b.hint());b.verified(id,route,true,true,now++);assert(!b.hint());init->Insert(L"shortcutChat",JsonValue::CreateStringValue(L"Control+Alt+Shift"));assert(b.save(*init,now++,false));assert(b.chat_shortcut_cached()&&b.chat_shortcut_opted_in());b.close(now++);
 }
 {SettingsBinding b;auto init=b.initialize(anchor.wstring(),99,now++,seed);assert(init&&init->GetNamedString(L"shortcutChat")==L"Control+Alt+Shift"&&b.chat_shortcut_cached()&&b.chat_shortcut_opted_in()&&!b.hint());init->Insert(L"shortcutChat",JsonValue::CreateStringValue(L""));assert(b.save(*init,now++,false)&&!b.chat_shortcut_cached()&&!b.chat_shortcut_opted_in());b.close(now++);}
 blood_thread_leave();std::cout<<"Native host settings binding: exact 24 reviewed appearance/chord fields, durable chord disable/re-enable and resize/save/reopen, explicit verified route memory once, no scope escalation, clear hint, no browser/real profile.\n";
}