#include "runtime-geometry-shortcuts.hpp"
#include "private-settings-static.hpp"
#include <cassert>
#include <filesystem>
#include <iostream>
#include <map>
namespace fs=std::filesystem;
using namespace dotty_runtime_prefs;
using dotty_preview_settings::PreviewSettingsStore;
using dotty_preview_settings::PrivateApi;
using dotty_preview_settings::RouteValidator;
std::wstring exe_dir(){wchar_t b[32768]{};auto n=GetModuleFileNameW(nullptr,b,32768);assert(n&&n<32768);std::wstring s(b,n);s.resize(s.find_last_of(L"\\/"));return s;}
decltype(PrivateApi::publish) actual_publish=nullptr;bool fail_write=false,uncertain_write=false;
uint32_t inject_publish(uint64_t a,const uint16_t*b,size_t c,const uint8_t*d,size_t e,uint64_t f,const uint8_t*g,size_t h,uint64_t i,uint64_t j,const uint8_t*k,size_t l,uint32_t m){if(fail_write)return 4;auto result=actual_publish(a,b,c,d,e,f,g,h,i,j,k,l,m);return uncertain_write&&result==0?9:result;}
int main(){
 winrt::init_apartment(winrt::apartment_type::multi_threaded);assert(blood_thread_enter()==0);
 {
 auto fixture=fs::path(exe_dir())/"fixtures";assert(fs::create_directory(fixture));auto root=fixture/"trusted-root";assert(fs::create_directory(root));
 uint64_t owner=77,now=100;int tests=0;auto verify=[&](bool ok){assert(ok);++tests;};
 Capabilities caps;auto map=caps.describe();verify(map.Size()==52&&map.GetNamedString(L"size")==L"unavailable"&&map.GetNamedString(L"rememberMic")==L"separate-authority"&&map.GetNamedString(L"x")==L"unavailable");
 verify(!caps.set(L"micApproved",true,true)&&!caps.set(L"rememberMic",true,true)&&!caps.set(L"brainText",true,true)&&!caps.set(L"outputRoot",true,true)&&!caps.set(L"x",true,true)&&!caps.set(L"unknown",true,true));
 verify(!caps.set(L"pollSeconds",false,true));
 for(auto k:{L"timeout",L"peekTimeout",L"chatTimeout",L"pollSeconds",L"ecoMode",L"shortcutChat",L"shortcutVoice"})verify(caps.set(k,true,true));
 verify(caps.set(L"size",true,false)&&caps.get(L"size")==Capability::session_only);
 verify(caps.get(L"alwaysExternal")==Capability::unavailable&&caps.get(L"pollSeconds")==Capability::durable);
 auto api=dotty_static_settings::private_api();actual_publish=api.publish;api.publish=&inject_publish;RouteValidator validator=[](std::wstring_view){return false;};
 dotty_export::Id id{};
 {
  auto store=std::make_unique<PreviewSettingsStore>(api,root.wstring(),owner,true,validator);id=store->parent_id();
  Lifecycle l(owner,now++,0,id,validator,dotty_static_settings::legacy_api(),{},std::move(store));
  auto current=l.snapshot(owner);auto shown=exposed(current);auto legacy=plan_legacy(current,caps,L"{\"timeout\":87,\"url\":\"https://evil.invalid\",\"brainText\":\"do not import\",\"micApproved\":true,\"rememberMic\":true,\"shortcutChat\":\"Control+Shift+X\",\"x\":99}");
  verify(legacy&&legacy->fields==std::vector<Text>{L"timeout"}&&legacy->candidate.number[2]==87&&legacy->candidate.number[5]==current.number[5]&&legacy->candidate.text[0]==current.text[0]&&legacy->candidate.text[2]==current.text[2]&&legacy->candidate.text[4].empty()&&!legacy->candidate.boolean[21]&&!legacy->candidate.coordinates[0]);
  verify(!plan_legacy(current,caps,L"{\"url\":\"https://evil.invalid\",\"name\":\"unsupported\"}"));
verify(!shown.HasKey(L"url")&&!shown.HasKey(L"brainText")&&!shown.HasKey(L"outputRoot")&&!shown.HasKey(L"localVoice"));
  auto req=JsonObject::Parse(L"{\"timeout\":91,\"peekTimeout\":7,\"chatTimeout\":12,\"pollSeconds\":2,\"ecoMode\":true,\"shortcutChat\":\"Control+Alt+Shift\"}");
  verify(bool(plan_form(current,caps,req,shown)));
  verify(!plan_form(current,caps,JsonObject::Parse(L"{\"alwaysExternal\":true}"),shown));
  verify(!plan_form(current,caps,JsonObject::Parse(L"{\"rememberMic\":true}"),shown));
  verify(!plan_form(current,caps,JsonObject::Parse(L"{\"size\":100}"),shown));
  verify(!plan_form(current,caps,JsonObject::Parse(L"{\"x\":12}"),shown));
  verify(!plan_form(current,caps,JsonObject::Parse(L"{\"startup\":true}"),shown));
  verify(!plan_form(current,caps,JsonObject::Parse(L"{\"unknown\":true}"),shown));
  // Every changed native scalar must have the exact expected shape/value.
  for(auto invalid:{L"{\"timeout\":\"91\"}",L"{\"timeout\":null}",L"{\"timeout\":181}",L"{\"timeout\":0.5}",L"{\"pollSeconds\":1}",L"{\"pollSeconds\":{}}",L"{\"ecoMode\":1}",L"{\"ecoMode\":[]}",L"{\"shortcutChat\":\"Win+D\"}",L"{\"shortcutChat\":null}"})
   verify(!plan_form(current,caps,JsonObject::Parse(invalid),shown));
  for(auto invalid:{L"{\"timeout\":null}",L"{\"timeout\":\"91\"}",L"{\"pollSeconds\":{},\"timeout\":12}",L"{\"timeout\":1e9999}",L"[]",L"null"})verify(!plan_legacy(current,caps,invalid));
  auto old_clamp=plan_legacy(current,caps,L"{\"pollSeconds\":8,\"timeout\":1.5}");verify(old_clamp&&old_clamp->candidate.number[5]==5&&old_clamp->candidate.number[2]==2);
  auto stale=JsonObject::Parse(shown.Stringify());stale.Insert(L"timeout",winrt::Windows::Data::Json::JsonValue::CreateNumberValue(99));verify(!plan_form(current,caps,req,stale));
  auto fake=current;Effect effect=[&](Snapshot const& from,Snapshot const& to){if(ds::frame(from)!=ds::frame(fake))return false;fake=to;return true;};
  Effect rollback=[&](Snapshot const&,Snapshot const& to){fake=to;return true;};
  verify(!apply_form(l,owner,now++,caps,req,shown,false,effect,rollback).storage.persisted);
  auto r=apply_form(l,owner,now++,caps,req,shown,true,effect,rollback);verify(r.effects_applied&&r.storage.persisted&&r.storage.changed&&!r.effect_diverged);
  auto stored=l.snapshot(owner);verify(stored.number[2]==91&&stored.number[3]==7&&stored.number[4]==12&&stored.number[5]==2&&stored.boolean[13]&&stored.text[0]==L"Control+Alt+Shift");
  auto gen=l.generation();auto next=JsonObject::Parse(L"{\"pollSeconds\":4}");shown=exposed(stored);
  Effect fail=[](auto const&,auto const&){return false;};
  auto denied=apply_form(l,owner,now++,caps,next,shown,true,fail,rollback);verify(!denied.storage.persisted&&denied.rolled_back&&!denied.effect_diverged&&l.generation()==gen);
  fail_write=true;auto failed=apply_form(l,owner,now++,caps,next,shown,true,effect,rollback);fail_write=false;
  verify(failed.effects_applied&&!failed.storage.persisted&&failed.rolled_back&&!failed.effect_diverged&&l.snapshot(owner).number[5]==2&&fake.number[5]==2);
  auto unauthorized=stored;unauthorized.text[2]=L"https://evil.invalid";verify(!l.runtime_update(owner,now++,unauthorized,true,false).changed);
  unauthorized=stored;unauthorized.boolean[21]=true;verify(!l.runtime_update(owner,now++,unauthorized,true,false).changed);
  unauthorized=stored;unauthorized.number[5]=3;verify(!l.runtime_update(owner,now++,unauthorized,true,true).changed);
  Geometry geometry;geometry.anchor=geom::Point{-2200,400};geometry.panels[0]=geom::Size{550,700};geometry.panels[6]=geom::Size{510,625};
  verify(!persist_geometry(l,owner,now++,caps,geometry,true,true).persisted);
  caps.set_geometry(true);verify(caps.get(L"x")==Capability::geometry_owned);
  verify(!persist_geometry(l,owner,now++,caps,geometry,false,true).persisted);
  verify(!persist_geometry(l,owner,now++,caps,geometry,true,false).persisted);
  auto bad=geometry;bad.panels[0]=geom::Size{500,1200};verify(!persist_geometry(l,owner,now++,caps,bad,true,true).persisted);
  verify(persist_geometry(l,owner,now++,caps,geometry,true,true).persisted);
  auto restored=geometry_from(l.snapshot(owner),caps);verify(restored&&restored->anchor->x==-2200&&restored->panels[0]->h==700);
  auto point=restored_anchor(*restored,{-1920,0,0,1080},75,120);verify(point.x==-1920&&point.y==400);
  l.close(owner,now++);
 }
 {
  auto store=std::make_unique<PreviewSettingsStore>(api,root.wstring(),owner,true,validator);
  Lifecycle l(owner,now++,0,id,validator,dotty_static_settings::legacy_api(),{},std::move(store));
  auto s=l.snapshot(owner);verify(s.number[2]==91&&s.number[5]==2&&s.coordinates[0]==-2200&&s.panels[0]&&s.panels[0]->second==700);
  // Actual write succeeds but native receipt is uncertain: do not claim
  // persisted or aligned; suspend subsequent runtime mutations until reopen.
  auto shown=exposed(s);auto request=JsonObject::Parse(L"{\"pollSeconds\":3}");
  int effect_calls=0;Effect effect=[&](auto const&,auto const&){++effect_calls;return true;};
  uncertain_write=true;auto outcome=apply_form(l,owner,now++,caps,request,shown,true,effect,effect);uncertain_write=false;
  verify(!outcome.storage.persisted&&outcome.storage.uncertain&&outcome.effect_diverged&&outcome.rolled_back&&effect_calls==2);
  verify(!apply_form(l,owner,now++,caps,request,shown,true,effect,effect).storage.persisted&&effect_calls==2);
  l.close(owner,now++);
 }
 // all old timer masks and exact timeout mapping; direct existing Blood ABI.
 Snapshot s;for(int n=0;n<=180;n++){s.number[2]=n/2;s.number[3]=180-n;s.number[4]=n;
  verify(seconds(s,L"chat")==unsigned(n)&&seconds(s,L"peek")==unsigned(180-n)&&seconds(s,L"reply")==unsigned(n/2)&&seconds(s,L"brain")==0);
 }
 for(unsigned m=0;m<512;m++){
  FadeFacts f{bool(m&1),bool(m&2),bool(m&4),bool(m&8),bool(m&16),bool(m&32),bool(m&64),bool(m&128),bool(m&256)};
  verify(can_fade(f)==!(m&31));verify(can_dismiss(L"reply",true,f)==(m==0));verify(!can_dismiss(L"chat",true,f));
 }
 PollFacts p;p.alive=true;s.number[5]=4;verify(next_poll(s,p)==4000);p.latest_pending=true;p.official_visible=false;verify(next_poll(s,p)==750);p.official_visible=true;p.busy=true;verify(next_poll(s,p)==1000);p.sleeping=true;verify(!next_poll(s,p));
 EcoFacts eco;eco.now=480000;eco.collapsed=true;eco.connected=true;eco.exact_route=true;eco.ready=true;eco.official_idle_verified=true;s.boolean[13]=true;
 verify(!eco_sleep(s,eco));eco.now++;verify(eco_sleep(s,eco));eco.attachments=true;verify(!eco_sleep(s,eco));eco.attachments=false;eco.official_idle_verified=false;verify(!eco_sleep(s,eco));
 GeometryDebounce debounce;Geometry g;g.anchor=geom::Point{1,2};verify(debounce.stage(g,1,100,true)&&!debounce.take(1,449));verify(bool(debounce.take(1,450)));
 verify(debounce.stage(g,1,500,true)&&!debounce.take(2,901)&&!debounce.take(1,901));
 auto panel=resize_override(L"chat",{},-100,-100,75,96,{0,0,1920,1080});verify(panel&&panel->w==485&&panel->h==450);verify(!resize_override(L"none",{},0,0,75,96,{0,0,1920,1080}));
 panel=resize_override(L"chat",{1100,1100},-100,-100,75,96,{0,0,1920,1080});verify(panel&&panel->w<=1100&&panel->h<=1100);
 // Fake exact OS registration callbacks only, no global hooks or hotkeys.
 verify(!shortcut_pair(L"Win+D",L"")&&!shortcut_pair(L"Control+Alt+Shift",L"Control+Alt+Shift"));
 auto normal=shortcut_pair(L"Strg+Alt+D",L"Control+Alt+V");verify(normal&&(*normal)[0].canonical==L"Control+Alt+D"&&(*normal)[0].key=='D');
 auto chord=shortcut_pair(L"Control+Alt+Shift",L"Control+Shift+F12");verify(chord&&(*chord)[0].kind==ShortcutKind::chord&&(*chord)[1].key==VK_F12);
 std::map<uint32_t,std::pair<UINT,UINT>> registered;bool chord_active=false;bool conflict=false;
 ShortcutApi fake_api{[&](uint32_t i,UINT m,UINT k){if(conflict&&k==VK_F12)return false;return registered.emplace(i,std::pair{m,k}).second;},[&](uint32_t i){return registered.erase(i)==1;},[&](bool enable){chord_active=enable;return true;}};
 ShortcutRegistry registry(fake_api);verify(!registry.apply(*normal,false).applied&&registered.empty());
 verify(registry.apply(*normal,true).applied&&registered.size()==2&&!chord_active);
 conflict=true;auto cr=registry.apply(*chord,true);verify(!cr.applied&&cr.restored&&!cr.diverged&&registered.size()==2&&!chord_active&&registry.current()==*normal);
 conflict=false;verify(registry.apply(*chord,true).applied&&registered.size()==1&&chord_active);
 verify(registry.close(true).applied&&registered.empty()&&!chord_active);
 auto invalid_owner=win32_shortcut_api(nullptr,[](bool){return true;});verify(!invalid_owner.add(0x4440,MOD_CONTROL|MOD_ALT,L'D')&&!invalid_owner.remove(0x4440)&&!invalid_owner.chord(true));
 std::cout<<"PASS: "<<tests<<" typed runtime preference/capability, durable geometry, effect rollback, timers/poll/eco and fake shortcut plan checks\n";
 }
 blood_thread_leave();winrt::uninit_apartment();
}
