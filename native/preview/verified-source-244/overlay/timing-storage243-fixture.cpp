#define _WIN32_WINNT 0x0A00
#include "adapter.cpp"
#include "preview-policy.hpp"
#include "preview-settings-binding.hpp"
#include "native-timing-store.hpp"
#include <cassert>
#include <filesystem>
#include <iostream>
using namespace dotty_preview;
using namespace dotty_timing_pointer;
int wmain(int argc,wchar_t**argv){
 if(argc!=2)return 2;winrt::init_apartment(winrt::apartment_type::single_threaded);assert(blood_thread_enter()==0);
 {
  std::filesystem::path anchor(argv[1]);assert(!std::filesystem::exists(anchor));assert(std::filesystem::create_directory(anchor));
  auto seed=JsonObject::Parse(L"{\"name\":\"Synthetic timing\",\"size\":135,\"theme\":\"lilac\",\"language\":\"de\"}");
  uint64_t now=100;SettingsBinding b;auto init=b.initialize(anchor.wstring(),77,now++,seed);assert(init&&b.ready()&&!b.chat_shortcut_cached());unsigned tests=0;
  // Existing rolling retention opt-in, three records retained.
  for(auto theme:{L"mint",L"rose",L"lilac"}){init->Insert(L"theme",JsonValue::CreateStringValue(theme));assert(b.save(*init,now++,true));}
  assert(b.appearance_capacity().count==3&&b.appearance_capacity().retention_active);++tests;
  auto initial=b.freeze_appearance();assert(initial&&initial->cosmetics.Size()==24);auto next=JsonObject::Parse(initial->cosmetics.Stringify());next.Insert(L"shortcutChat",JsonValue::CreateStringValue(L"Control+Alt+Shift"));
  auto before=b.appearance_digest(initial->cosmetics),after=b.appearance_digest(next);AppearancePlan plan{before,after,4,false};
  assert(b.preflight_storage_only(*initial,plan));assert(!b.commit_storage_only(*initial,plan,next,now++,false).first.exact);++tests;
  dotty_timing::NativeTimingStore timing(anchor.wstring(),true);auto old=timing.load_verified();assert(old.verified&&old.state==dotty_timing::State::empty);++tests;
  Scope scope{1,2,0,4,5,0,6,true};SettingsBinding::StorageReceipt saved;unsigned pubs=0;
  AppearanceStorage port{[&](auto const& p){return b.preflight_storage_only(*initial,p);},[&](auto const& p){auto pair=b.commit_storage_only(*initial,p,next,now++,true);saved=std::move(pair.second);assert(!b.chat_shortcut_cached());assert(b.appearance_capacity().count==4&&b.appearance_capacity().retention_active);return pair.first;}};
  Transaction tx(timing,port);Values v{3,4,5,2};auto o=tx.save(scope,[&](auto const& x){return x==scope;},plan,old.snapshot,v,true,[&](auto const& x,Publication const& p){++pubs;assert(x==scope&&p.appearance==after&&p.timing&&p.timing->values==v&&p.clearResize);assert(!b.chat_shortcut_cached());return b.publish_storage_only_cache(saved);});
  assert(o.status==dotty_timing_pointer::Status::saved&&o.published&&pubs==1&&b.chat_shortcut_cached()&&b.appearance_capacity().count==4);++tests;
  assert(!b.preflight_storage_only(*initial,plan));assert(timing.load_verified().snapshot.values==v);++tests;
  b.close(now++);
  // Known persisted values survive separately; no new timing write.
  SettingsBinding reopened;auto state=reopened.initialize(anchor.wstring(),88,now++,seed);assert(state&&state->GetNamedString(L"shortcutChat")==L"Control+Alt+Shift"&&reopened.chat_shortcut_cached());assert(reopened.appearance_capacity().count==4);++tests;
  reopened.close(now++);
  std::cout<<"PASS 243 storage-only + DTM1 exact synthetic owner "<<tests<<"\n";
 }
 blood_thread_leave();winrt::uninit_apartment();
}
