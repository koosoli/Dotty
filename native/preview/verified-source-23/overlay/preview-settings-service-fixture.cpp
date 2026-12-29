#include "preview-settings-service.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
#include <aclapi.h>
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
 std::cout<<"PASS: "<<tests<<" app-owned ACL, static store and cosmetic preview service checks\n";
 }
 blood_thread_leave();winrt::uninit_apartment();
}
