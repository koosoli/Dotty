#include "settings-lifecycle.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
using namespace dotty_preview_lifecycle;
namespace fs=std::filesystem;
template<class F> F symbol(HMODULE m,char const* name){auto p=GetProcAddress(m,name);assert(p);return reinterpret_cast<F>(p);}
std::wstring exe_dir(){wchar_t b[32768]{};auto n=GetModuleFileNameW(nullptr,b,32768);assert(n&&n<32768);std::wstring s(b,n);s.resize(s.find_last_of(L"\\/"));return s;}
void write_fixture(fs::path const& p,std::string const& s){std::ofstream f(p,std::ios::binary);assert(f);f.write(s.data(),std::streamsize(s.size()));assert(f.good());}
std::string read_fixture(fs::path const& p){std::ifstream f(p,std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),{}};}
int main(){
 winrt::init_apartment(winrt::apartment_type::multi_threaded);assert(blood_thread_enter()==0);
 auto edir=exe_dir();auto fixture=fs::path(edir)/L"fixtures";assert(fs::create_directory(fixture));
 auto module=LoadLibraryExW((edir+L"\\private-settings.dll").c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);assert(module);
 PrivateApi a{symbol<decltype(PrivateApi::open)>(module,"dotty_os_open_base"),symbol<decltype(PrivateApi::close)>(module,"dotty_os_close_base"),symbol<decltype(PrivateApi::identity)>(module,"dotty_os_base_identity"),
 symbol<decltype(PrivateApi::probe)>(module,"dotty_preview_settings_probe"),symbol<decltype(PrivateApi::lock)>(module,"dotty_preview_settings_lock"),
 symbol<decltype(PrivateApi::list)>(module,"dotty_preview_settings_list"),symbol<decltype(PrivateApi::read)>(module,"dotty_preview_settings_read_bound"),
 symbol<decltype(PrivateApi::publish)>(module,"dotty_preview_settings_publish"),symbol<decltype(PrivateApi::prune)>(module,"dotty_preview_settings_prune_oldest")};
 LegacyReadApi l{symbol<decltype(LegacyReadApi::open)>(module,"dotty_os_project_open"),symbol<decltype(LegacyReadApi::close)>(module,"dotty_os_close_base"),symbol<decltype(LegacyReadApi::identity)>(module,"dotty_os_base_identity"),symbol<decltype(LegacyReadApi::read)>(module,"dotty_os_project_read")};
 uint64_t owner=77,now=100;auto thread=GetCurrentThreadId();int tests=0;
 auto verify=[&](bool ok){assert(ok);tests++;};
 std::wstring route=L"https://chatgpt.com/dots/synthetic?id=sample";
 RouteValidator validator=[&](std::wstring_view value){return value==route;}; // test stand-in trusted selected_route
 auto root=fixture/L"app-root";auto legacy=fixture/L"allowlisted-legacy";auto outside=fixture/L"not-allowlisted";
 assert(fs::create_directory(root));assert(fs::create_directory(legacy));assert(fs::create_directory(outside));
 auto source=legacy/L"dotty-settings.json";
 std::string original="{\"name\":\"Legacy Cosmetic\",\"size\":100,\"theme\":\"mint\",\"url\":\"https://evil.invalid\",\"brainText\":\"do not import\",\"localVoice\":\"machine-id\",\"outputRoot\":\"fake\",\"micApproved\":true,\"rememberMic\":true,\"autoReadAloud\":true,\"enableVision\":false,\"shortcutChat\":\"Control+Shift+X\",\"x\":-3000,\"panelSizes\":{\"chat\":[900,900]}}";
 write_fixture(source,original);write_fixture(legacy/L"other.json",original);write_fixture(outside/L"dotty-settings.json",original);
 Id rootid{};
 {
  auto store=std::make_unique<PreviewSettingsStore>(a,root.wstring(),owner,true,validator);rootid=store->parent_id();
  Lifecycle s(owner,now++,0,rootid,validator,l,{legacy.wstring()},std::move(store));
  verify(!s.connected_route(owner)&&!s.route_hint(owner)&&s.snapshot(owner).text[2]==DOT_HOME&&s.generation()==1);
  verify(!s.record_explicit_connection(owner,now++,route,false,true).changed);
  verify(!s.record_explicit_connection(owner,now++,L"https://evil.invalid",true,true).changed);
  verify(!s.remember_route(owner,now++,true,true).changed);
  auto connected=s.record_explicit_connection(owner,now++,route,true,true);
  verify(connected.changed&&connected.persisted&&s.connected_route(owner)==route&&s.route_hint(owner)==route&&s.snapshot(owner).text[2]==route&&s.generation()==2);
  auto form=s.form(owner,now++,L"{\"name\":\"Current\",\"size\":95,\"enableVision\":true,\"rememberMic\":false,\"url\":\"https://evil.invalid\",\"micApproved\":true,\"outputRoot\":\"fake\",\"brainText\":\"inject\",\"shortcutChat\":\"Control+Alt+Shift+D\"}");
  verify(form.changed&&form.persisted&&s.generation()==3&&s.snapshot(owner).text[3]==L"Current"&&s.snapshot(owner).text[2]==route&&!s.snapshot(owner).boolean[21]&&s.snapshot(owner).text[4].empty());
  auto gen=s.generation();
  verify(!s.prepare_migration(owner,now++,source.wstring(),false,{1,2})&&s.generation()==gen);
  verify(!s.prepare_migration(owner,now++,(outside/L"dotty-settings.json").wstring(),true,{1,2}));
  verify(!s.prepare_migration(owner,now++,(legacy/L"other.json").wstring(),true,{1,2}));
  verify(!s.prepare_migration(owner+1,now++,source.wstring(),true,{1,2}));
  bool wrong_thread=false;std::thread other([&]{wrong_thread=!s.prepare_migration(owner,now,source.wstring(),true,{1,2});});other.join();verify(wrong_thread);
  auto review=s.prepare_migration(owner,now++,source.wstring(),true,{1,2});verify(bool(review)&&s.migration_pending());
  verify(review->proposed.text[3]==L"Legacy Cosmetic"&&review->proposed.number[0]==75&&review->proposed.enums[3]==2);
  verify(review->proposed.text[2]==route&&review->proposed.text[4].empty()&&review->proposed.text[5].empty()&&review->proposed.text[6].empty()&&!review->proposed.boolean[21]&&!review->proposed.boolean[22]&&!review->proposed.boolean[23]&&review->proposed.boolean[17]&&review->proposed.text[0]==L"Control+Alt+Shift+D"&&!review->proposed.coordinates[0]&&!review->proposed.panels[0]);
  auto forged=review->token;forged.a++;
  verify(!s.approve_migration(owner,now++,forged,true).changed&&s.migration_pending());
  verify(!s.approve_migration(owner,now++,review->token,false).changed&&!s.migration_pending()&&s.snapshot(owner).text[3]==L"Current");
  review=s.prepare_migration(owner,now++,source.wstring(),true,{1,2});verify(bool(review));write_fixture(source,original+" ");
  verify(!s.approve_migration(owner,now++,review->token,true).changed&&s.snapshot(owner).text[3]==L"Current");
  write_fixture(source,original);
  review=s.prepare_migration(owner,now++,source.wstring(),true,{1,2});verify(bool(review));
  auto replacement=legacy/L"same-bytes.tmp";write_fixture(replacement,original);
  assert(DeleteFileW(source.c_str()));assert(MoveFileW(replacement.c_str(),source.c_str()));
  verify(!s.approve_migration(owner,now++,review->token,true).changed&&s.snapshot(owner).text[3]==L"Current");
  review=s.prepare_migration(owner,now++,source.wstring(),true,{1,2});verify(bool(review));now+=120001;
  verify(!s.approve_migration(owner,now++,review->token,true).changed&&!s.migration_pending());
  review=s.prepare_migration(owner,now++,source.wstring(),true,{1,2});verify(bool(review));
  verify(s.context_changed(owner,now++).changed&&!s.migration_pending());verify(!s.approve_migration(owner,now++,review->token,true).changed);
  review=s.prepare_migration(owner,now++,source.wstring(),true,{1,2});verify(bool(review));
  auto applied=s.approve_migration(owner,now++,review->token,true);
  verify(applied.changed&&applied.persisted&&!s.migration_pending()&&s.snapshot(owner).text[3]==L"Legacy Cosmetic"&&s.snapshot(owner).text[2]==route&&s.route_hint(owner)==route&&read_fixture(source)==original);
  verify(!s.approve_migration(owner,now++,review->token,true).changed);
  write_fixture(source,"{\"url\":\"https://evil.invalid\",\"micApproved\":true}");
  verify(!s.prepare_migration(owner,now++,source.wstring(),true,{1,2}));
  write_fixture(source,"not json");verify(!s.prepare_migration(owner,now++,source.wstring(),true,{1,2}));
  write_fixture(source,original);
  s.close(owner,now++);
 }
 {
  // Native new launch recovers cosmetic values + hint metadata, never a
  // connected route or authorization. Explicit Connect still required.
  auto store=std::make_unique<PreviewSettingsStore>(a,root.wstring(),owner,true,validator);
  Lifecycle s(owner,now++,0,rootid,validator,l,{legacy.wstring()},std::move(store));
  verify(s.recovery_status(owner)==RecoveryStatus::latest_ok&&s.snapshot(owner).text[3]==L"Legacy Cosmetic"&&s.snapshot(owner).text[2]==DOT_HOME&&s.route_hint(owner)==route&&!s.connected_route(owner)&&!s.snapshot(owner).boolean[21]);
  verify(!s.remember_route(owner,now++,true,true).changed);
  auto cleared=s.remember_route(owner,now++,false,true);verify(cleared.changed&&cleared.persisted&&!s.route_hint(owner)&&!s.connected_route(owner));
  s.close(owner,now++);
 }
 {
  // Volatile preview can still operate without any store or profile.
  Lifecycle s(owner,now++,0,rootid,validator,l,{legacy.wstring()});
  auto form=s.form(owner,now++,L"{\"name\":\"Volatile\",\"size\":110}");
  verify(form.changed&&!form.persisted&&s.snapshot(owner).text[3]==L"Volatile");
  auto con=s.record_explicit_connection(owner,now++,route,true,true);
  verify(con.changed&&!con.persisted&&s.connected_route(owner)==route&&s.route_hint(owner)==route);
  auto dis=s.record_disconnect(owner,now++);verify(dis.changed&&!s.connected_route(owner)&&s.snapshot(owner).text[2]==DOT_HOME&&s.route_hint(owner)==route);
  auto ws=s.workspace(owner,now++,L"C:\\synthetic-selected",0,rootid);verify(ws.changed&&s.snapshot(owner).text[6]==L"C:\\synthetic-selected");
  s.close(owner,now++);
 }
 {
  // Corrupt latest generation: no automatic recovery or cosmetic state
  // mutation. Actual explicit Connect still synchronizes live scope/revokes,
  // old route hint is not trusted or restored. User may choose older repair.
  auto p=fixture/L"failure-root";assert(fs::create_directory(p));
  auto store=std::make_unique<PreviewSettingsStore>(a,p.wstring(),owner,true,validator);
  auto id=store->parent_id();Lifecycle s(owner,now++,0,id,validator,l,{},std::move(store));
  verify(s.form(owner,now++,L"{\"name\":\"First\"}").persisted);
  verify(s.form(owner,now++,L"{\"name\":\"Second\"}").persisted);
  auto corrupt=p/L"DottyPreviewSettings"/L"PreviewSettings-0000000000000002.json";
  auto bad=read_fixture(corrupt);bad[0]='!';write_fixture(corrupt,bad);
  auto failed=s.form(owner,now++,L"{\"name\":\"Not Saved\"}");
  verify(!failed.changed&&!failed.persisted&&failed.persistence_failed&&s.snapshot(owner).text[3]==L"Second"&&s.recovery_status(owner)==RecoveryStatus::latest_corrupt);
  auto gen=s.generation();auto connected=s.record_explicit_connection(owner,now++,route,true,true);
  verify(connected.changed&&!connected.persisted&&connected.persistence_failed&&s.generation()==gen+1&&s.connected_route(owner)==route&&!s.route_hint(owner));
  verify(!s.repair_older(owner,now++,1,false).changed);
  auto repaired=s.repair_older(owner,now++,1,true);
  verify(repaired.changed&&repaired.persisted&&s.snapshot(owner).text[3]==L"First"&&s.snapshot(owner).text[2]==route&&s.connected_route(owner)==route&&!s.route_hint(owner)&&read_fixture(corrupt)==bad);
  verify(s.form(owner,now++,L"{\"name\":\"Third\"}").persisted);
  auto generations=s.generations(owner);verify(generations&&generations->generations==std::vector<uint64_t>({1,2,3,4}));
  verify(!s.prune_oldest(owner,now++,1,false));verify(s.prune_oldest(owner,now++,1,true)&&s.generations(owner)->generations==std::vector<uint64_t>({2,3,4}));
  s.close(owner,now++);
 }
 assert(blood_last_trap_code()==0);blood_thread_leave();winrt::uninit_apartment();
 std::cout<<"PASS: "<<tests<<" typed owner-thread settings lifecycle, allowlisted explicit cosmetic migration, immutable route hint/no auto Connect and stale source refusal\n";
}
