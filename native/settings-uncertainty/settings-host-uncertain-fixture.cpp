#include "preview-settings-service.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
#include <aclapi.h>
// Runner injects only this function into the isolated service-header copy.
// Production patched header still uses static private_api, with no test hook.
namespace dotty_preview_storage {
decltype(PrivateApi::publish) actual_publish=nullptr;
bool receipt_unknown=false;std::wstring downgrade_after_commit;
bool weaken_test_acl(std::wstring const& app){
 PACL acl=nullptr;PSECURITY_DESCRIPTOR sd=nullptr;
 if(GetNamedSecurityInfoW(const_cast<wchar_t*>(app.c_str()),SE_FILE_OBJECT,DACL_SECURITY_INFORMATION,nullptr,nullptr,&acl,nullptr,&sd)!=ERROR_SUCCESS)return false;
 auto status=SetNamedSecurityInfoW(const_cast<wchar_t*>(app.c_str()),SE_FILE_OBJECT,DACL_SECURITY_INFORMATION|UNPROTECTED_DACL_SECURITY_INFORMATION,nullptr,nullptr,acl,nullptr);LocalFree(sd);return status==ERROR_SUCCESS;
}
uint32_t inject_publish(uint64_t a,const uint16_t*b,size_t c,const uint8_t*d,size_t e,uint64_t f,const uint8_t*g,size_t h,uint64_t i,uint64_t j,const uint8_t*k,size_t l,uint32_t m){
 auto result=actual_publish(a,b,c,d,e,f,g,h,i,j,k,l,m);if(result)return result;
 if(!downgrade_after_commit.empty())assert(weaken_test_acl(downgrade_after_commit));
 return receipt_unknown?9:0;
}
PrivateApi fixture_private_api(){auto api=dotty_static_settings::private_api();actual_publish=api.publish;api.publish=&inject_publish;return api;}
}
namespace fs=std::filesystem;
using namespace dotty_preview_storage;
std::wstring exe_dir(){wchar_t b[32768]{};auto n=GetModuleFileNameW(nullptr,b,32768);assert(n&&n<32768);std::wstring s(b,n);s.resize(s.find_last_of(L"\\/"));return s;}
std::string read_fixture(fs::path const& p){std::ifstream f(p,std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),{}};}
void write_fixture(fs::path const& p,std::string const& s){std::ofstream f(p,std::ios::binary);assert(f);f.write(s.data(),s.size());assert(f.good());}
template<class F>bool refuses(F f){try{f();return false;}catch(...){return true;}}
int main(){
 winrt::init_apartment(winrt::apartment_type::multi_threaded);assert(blood_thread_enter()==0);
 {
 auto fixture=fs::path(exe_dir())/"fixtures";assert(fs::create_directory(fixture));
 auto parent=fixture/"trusted-anchor";auto weak=fixture/"weak-anchor";auto absent=fixture/"absent-anchor";
 assert(fs::create_directory(parent));assert(fs::create_directory(weak));assert(fs::create_directory(absent));
 auto app=parent/"DottyNativePreviewPreferences";auto settings=app/"DottyPreviewSettings";
 uint64_t owner=77,now=100;int tests=0;auto verify=[&](bool ok){assert(ok);++tests;};
 auto route=std::wstring(L"https://chatgpt.com/dots/synthetic?id=sample");RouteValidator validator=[&](std::wstring_view r){return r==route;};
 auto seed=JsonObject::Parse(L"{\"name\":\"Native Seed\",\"theme\":\"mint\",\"size\":100,\"url\":\"https://evil.invalid\",\"brainText\":\"do not import\",\"micApproved\":true,\"rememberMic\":true,\"outputRoot\":\"fake\",\"localVoice\":\"machine\",\"shortcutChat\":\"Control+Shift+X\"}");
 verify(refuses([&]{PreviewSettingsService denied(absent.wstring(),owner,now++,validator,seed,false);})&&!fs::exists(absent/"DottyNativePreviewPreferences"));
 // Existing weak inherited directory is not silently repaired or reused.
 assert(fs::create_directory(weak/"DottyNativePreviewPreferences"));
 verify(refuses([&]{PreviewSettingsService unsafe(weak.wstring(),owner,now++,validator,seed,true);}));
 verify(!fs::exists(weak/"DottyNativePreviewPreferences"/"DottyPreviewSettings"));
 auto a=dotty_static_settings::private_api();
 {
 Owned h(a,a.open(units(absent.wstring()),absent.wstring().size()));auto id=h.identity();uint64_t child=0;
 verify(dotty_preview_app_root_probe(h.get(),units(absent.wstring()),absent.wstring().size(),idbytes(id),sizeof id,&child,0,0)==1&&!child);
 verify(dotty_preview_app_root_probe(h.get(),units(absent.wstring()),absent.wstring().size(),idbytes(id),sizeof id,&child,1,0)==2&&!child);
 auto wrong=id;wrong.a++;verify(dotty_preview_app_root_probe(h.get(),units(absent.wstring()),absent.wstring().size(),idbytes(wrong),sizeof wrong,&child,0,0)==3&&!child);
 }
 {
 PreviewSettingsService s(parent.wstring(),owner,now++,validator,seed,true,false);
 verify(s.storage_state()==StoreState::ready&&fs::is_directory(settings)&&!s.route_hint(owner)&&!s.connected_route(owner));
 auto exposed=s.cosmetics(owner);verify(exposed.GetNamedString(L"name")==L"Native Seed"&&exposed.GetNamedString(L"theme")==L"mint"&&exposed.GetNamedNumber(L"size")==100);
 verify(!exposed.HasKey(L"url")&&!exposed.HasKey(L"micApproved")&&!exposed.HasKey(L"brainText"));
 verify(s.generations(owner)->generations==std::vector<uint64_t>{1});
 auto saved=read_fixture(settings/"PreviewSettings-0000000000000001.json");
 auto decoded=dotty_preview_settings::decode_record(1,saved,validator,true);
  verify(decoded.prefs.text[2]==ds::DOT_HOME&&decoded.prefs.text[4].empty()&&decoded.prefs.text[5].empty()&&decoded.prefs.text[6].empty()&&!decoded.prefs.boolean[21]&&!decoded.prefs.boolean[22]&&decoded.prefs.text[0]!=L"Control+Shift+X"&&!decoded.route_hint);
 verify(refuses([&]{PreviewSettingsService concurrent(parent.wstring(),owner,now++,validator,seed,true);}));
 verify(!MoveFileW(app.c_str(),(parent/"moved").c_str()));
 verify(refuses([&]{s.cosmetics(owner+1);}));
 bool wrong_thread=false;std::thread other([&]{wrong_thread=refuses([&]{s.cosmetics(owner);});});other.join();verify(wrong_thread);
 auto form=JsonObject::Parse(L"{\"name\":\"Current\",\"theme\":\"lilac\"}");
 auto gen=s.generation();verify(!s.apply_cosmetics(owner,now++,form,exposed,false).transition.changed&&s.generation()==gen);
 auto bad=JsonObject::Parse(L"{\"name\":\"Current\",\"micApproved\":true}");verify(!s.apply_cosmetics(owner,now++,bad,exposed,true).transition.changed);
 auto stale=JsonObject::Parse(exposed.Stringify());stale.Insert(L"name",winrt::Windows::Data::Json::JsonValue::CreateStringValue(L"Old"));
 verify(!s.apply_cosmetics(owner,now++,form,stale,true).transition.changed);
 auto result=s.apply_cosmetics(owner,now++,form,exposed,true);
 verify(result.transition.changed&&result.transition.persisted&&s.generation()==gen+1&&s.cosmetics(owner).GetNamedString(L"name")==L"Current");
 verify(!s.record_connection(owner,now++,route,false,true).transition.changed&&!s.route_hint(owner));
 verify(!s.record_connection(owner,now++,L"https://evil.invalid",true,true).transition.changed&&!s.route_hint(owner));
 verify(!s.remember(owner,now++,true,true).transition.changed);
 auto connected=s.record_connection(owner,now++,route,true,true);
 verify(connected.transition.changed&&connected.transition.persisted&&s.route_hint(owner)==route&&s.connected_route(owner)==route);
 verify(!s.remember(owner,now++,false,false).transition.changed&&s.route_hint(owner)==route);
  verify(!s.rolling_retention(owner)&&!s.set_rolling_retention(owner,true,false)&&!s.set_rolling_retention(owner+1,true,true));
  verify(s.set_rolling_retention(owner,true,true)&&s.rolling_retention(owner));
 for(int i=0;i<10;i++){
  auto e=s.cosmetics(owner);auto next=JsonObject::Parse(L"{\"animations\":false}");auto r=s.apply_cosmetics(owner,now++,next,e,true);
  verify(r.transition.persisted&&s.generations(owner)->generations.size()==3);
 }
 verify(s.disconnect(owner,now++).transition.changed&&!s.connected_route(owner)&&s.route_hint(owner)==route);
 s.close(owner,now++);
 }
 // Reopen persists exact safe display prefs + route hint only; no auto Connect.
 {
 auto different=JsonObject::Parse(L"{\"name\":\"Should not overwrite\"}");
 PreviewSettingsService s(parent.wstring(),owner,now++,validator,different,true,true);
 verify(s.storage_state()==StoreState::ready&&s.cosmetics(owner).GetNamedString(L"name")==L"Current"&&!s.connected_route(owner)&&s.route_hint(owner)==route);
 verify(s.remember(owner,now++,false,true).transition.persisted&&!s.route_hint(owner));
 auto gen=s.generation();verify(s.context_changed(owner,now++).transition.changed&&s.generation()==gen+1);
 // Tamper only synthetic app-root ACL, not user's profile. Downgrade
 // protected DACL to inherited; all further store operations refuse.
 PACL acl=nullptr;PSECURITY_DESCRIPTOR sd=nullptr;assert(GetNamedSecurityInfoW(const_cast<wchar_t*>(app.c_str()),SE_FILE_OBJECT,DACL_SECURITY_INFORMATION,nullptr,nullptr,&acl,nullptr,&sd)==ERROR_SUCCESS);
  auto status=SetNamedSecurityInfoW(const_cast<wchar_t*>(app.c_str()),SE_FILE_OBJECT,DACL_SECURITY_INFORMATION|UNPROTECTED_DACL_SECURITY_INFORMATION,nullptr,nullptr,acl,nullptr);LocalFree(sd);
 verify(status==ERROR_SUCCESS);
 auto p=s.apply_cosmetics(owner,now++,JsonObject::Parse(L"{\"name\":\"Must refuse\"}"),s.cosmetics(owner),true);
 verify(!p.transition.persisted&&!p.transition.changed&&!s.route_hint(owner));
  auto live=s.record_connection(owner,now++,route,true,true);
  verify(live.transition.changed&&!live.transition.persisted&&live.transition.persistence_failed&&s.connected_route(owner)==route&&!s.route_hint(owner));
  verify(!s.remember(owner,now++,true,true).transition.changed);
  verify(s.disconnect(owner,now++).transition.changed&&!s.connected_route(owner));
 s.close(owner,now++);
 verify(refuses([&]{PreviewSettingsService denied(parent.wstring(),owner,now++,validator,seed,true);}));
 }
 // Combined actual Preview23 service: one store, strict form, runtime
 // capability and geometry seam, uncertainty across every persistence route.
 auto combined=fixture/"combined-anchor";assert(fs::create_directory(combined));
 auto combined_app=combined/"DottyNativePreviewPreferences";
 using namespace dotty_runtime_prefs;
 Capabilities caps;verify(caps.set(L"pollSeconds",true,true));verify(caps.set(L"name",true,true));caps.set_geometry(true);
 {
 PreviewSettingsService s(combined.wstring(),owner,now++,validator,seed,true,true);
 verify(s.storage_state()==StoreState::ready&&!s.write_uncertain(owner));auto shown=s.cosmetics(owner);
 for(auto invalid:{L"{\"size\":99.5}",L"{\"size\":1499}",L"{\"name\":null}",L"{\"name\":\"                         \"}",L"{\"theme\":\"blue\"}",L"{\"animations\":1}",L"{\"language\":[]}"})
  verify(!s.apply_cosmetics(owner,now++,JsonObject::Parse(invalid),shown,true).transition.persisted);
 CosmeticSettings raw(shown);
 for(auto invalid:{L"{\"size\":99.5}",L"{\"name\":null}",L"{\"theme\":\"blue\"}",L"{\"animations\":1}",L"{\"language\":[]}"})verify(!raw.apply(JsonObject::Parse(invalid),shown)&&raw.exposed().Stringify()==shown.Stringify());
 auto stale_raw=JsonObject::Parse(shown.Stringify());stale_raw.Insert(L"name",winrt::Windows::Data::Json::JsonValue::CreateStringValue(L"Stale"));
 verify(!raw.apply(JsonObject::Parse(L"{\"size\":99}"),stale_raw));
 verify(raw.apply(JsonObject::Parse(L"{\"size\":99}"),shown)&&raw.exposed().GetNamedNumber(L"size")==99);
 auto view=s.runtime_view(owner,caps);auto displayed=view.GetNamedObject(L"preferences");verify(view.GetNamedObject(L"capabilities").Size()==52&&!displayed.HasKey(L"brainText")&&!displayed.HasKey(L"url"));
 int apply_calls=0,rollback_calls=0;Effect effect=[&](auto const&,auto const&){++apply_calls;return true;};Effect rollback=[&](auto const&,auto const&){++rollback_calls;return true;};
 auto request=JsonObject::Parse(L"{\"pollSeconds\":3}");
 verify(!s.apply_runtime_form(owner,now++,caps,request,displayed,false,effect,rollback).durable.transition.persisted&&apply_calls==0);
 auto committed=s.apply_runtime_form(owner,now++,caps,request,displayed,true,effect,rollback);verify(committed.durable.transition.persisted&&apply_calls==1&&rollback_calls==0);
 Geometry g;g.anchor=geom::Point{-300,420};g.panels[0]=geom::Size{500,600};
 verify(s.save_geometry(owner,now++,caps,g,true,true).transition.persisted&&s.restore_geometry(owner,caps)->anchor->x==-300);
 auto latest=s.generations(owner)->generations.back();auto current=s.runtime_view(owner,caps).GetNamedObject(L"preferences");
 auto request2=JsonObject::Parse(L"{\"pollSeconds\":4}");receipt_unknown=true;
 auto uncertain=s.apply_runtime_form(owner,now++,caps,request2,current,true,effect,rollback);receipt_unknown=false;
 verify(uncertain.effects.effect_diverged&&uncertain.effects.rolled_back&&rollback_calls==1&&uncertain.durable.transition.uncertain&&!uncertain.durable.transition.persisted&&uncertain.durable.storage==StoreState::blocked&&s.write_uncertain(owner));
 auto after=s.generations(owner)->generations;verify(after.back()==latest+1); // real write, no automatic prune
 // No other old mutation path may clear the latch or create an extra record.
 verify(!s.apply_cosmetics(owner,now++,JsonObject::Parse(L"{\"name\":\"Refused\"}"),s.cosmetics(owner),true).transition.persisted);
 verify(!s.apply_runtime_form(owner,now++,caps,request2,current,true,effect,rollback).durable.transition.persisted&&apply_calls==2);
 verify(!s.save_geometry(owner,now++,caps,g,true,true).transition.persisted);
 verify(!s.remember(owner,now++,false,true).transition.persisted&&!s.repair_older(owner,now++,after.front(),true).transition.persisted);
 verify(!s.set_rolling_retention(owner,true,true));
 verify(s.context_changed(owner,now++).transition.changed&&s.storage_state()==StoreState::blocked);
 auto live=s.record_connection(owner,now++,route,true,true);verify(live.transition.changed&&!live.transition.persisted&&live.transition.persistence_failed&&s.connected_route(owner)==route&&s.storage_state()==StoreState::blocked);
 verify(s.disconnect(owner,now++).transition.changed&&!s.connected_route(owner)&&s.storage_state()==StoreState::blocked);
 verify(s.generations(owner)->generations==after);
 s.close(owner,now++);
 }
 // Explicit new test-owned service only; authoritative immutable latest readback.
 {
 PreviewSettingsService s(combined.wstring(),owner,now++,validator,seed,true,false);
 verify(s.storage_state()==StoreState::ready&&!s.write_uncertain(owner)&&s.runtime_view(owner,caps).GetNamedObject(L"preferences").GetNamedNumber(L"pollSeconds")==4);
 verify(s.restore_geometry(owner,caps)->anchor->x==-300&&!s.connected_route(owner));
 s.close(owner,now++);
 }
 auto seed_unknown=fixture/"seed-unknown";assert(fs::create_directory(seed_unknown));receipt_unknown=true;
 {
 PreviewSettingsService s(seed_unknown.wstring(),owner,now++,validator,seed,true,false);receipt_unknown=false;
 verify(s.storage_state()==StoreState::blocked&&s.write_uncertain(owner));
 verify(s.context_changed(owner,now++).transition.changed&&s.storage_state()==StoreState::blocked);
 s.close(owner,now++);
 }
 auto health=fixture/"postcommit-health";assert(fs::create_directory(health));
 {
 PreviewSettingsService s(health.wstring(),owner,now++,validator,seed,true,false);
 downgrade_after_commit=(health/"DottyNativePreviewPreferences").wstring();
 int calls=0;Effect effect=[&](auto const&,auto const&){++calls;return true;};
 auto view=s.runtime_view(owner,caps).GetNamedObject(L"preferences");
 auto outcome=s.apply_runtime_form(owner,now++,caps,JsonObject::Parse(L"{\"pollSeconds\":2}"),view,true,effect,effect);downgrade_after_commit.clear();
 verify(outcome.effects.effect_diverged&&outcome.durable.transition.uncertain&&!outcome.durable.transition.persisted&&outcome.durable.storage==StoreState::blocked&&s.write_uncertain(owner)&&calls==1);
 verify(!s.apply_cosmetics(owner,now++,JsonObject::Parse(L"{\"size\":50}"),s.cosmetics(owner),true).transition.persisted);
 s.close(owner,now++);
 }
 std::cout<<"PASS: "<<tests<<" combined actual Preview23 private settings service + strict forms, runtime geometry and all-route uncertainty latch checks\n";
 }
 blood_thread_leave();winrt::uninit_apartment();
}
