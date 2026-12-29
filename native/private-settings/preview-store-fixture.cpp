#include "preview-settings-store.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace dotty_preview_settings;
namespace fs=std::filesystem;
template<class F> F symbol(HMODULE m,char const* name){auto p=GetProcAddress(m,name);assert(p);return reinterpret_cast<F>(p);}
std::wstring exe_dir(){wchar_t b[32768]{};auto n=GetModuleFileNameW(nullptr,b,32768);assert(n&&n<32768);std::wstring s(b,n);s.resize(s.find_last_of(L"\\/"));return s;}
void write_fixture(fs::path const& p,std::string const& s){std::ofstream f(p,std::ios::binary);assert(f);f.write(s.data(),std::streamsize(s.size()));assert(f.good());}
std::string read_fixture(fs::path const& p){std::ifstream f(p,std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),{}};}
template<class F>bool refuses(F f){try{f();return false;}catch(...){return true;}}
int main(){
 winrt::init_apartment(winrt::apartment_type::multi_threaded);assert(blood_thread_enter()==0);
 auto base=exe_dir();auto fixture=fs::path(base)/L"fixtures";assert(fs::create_directory(fixture));
 auto module=LoadLibraryExW((base+L"\\private-settings.dll").c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);assert(module);
 PrivateApi a{symbol<decltype(PrivateApi::open)>(module,"dotty_os_open_base"),symbol<decltype(PrivateApi::close)>(module,"dotty_os_close_base"),symbol<decltype(PrivateApi::identity)>(module,"dotty_os_base_identity"),
 symbol<decltype(PrivateApi::probe)>(module,"dotty_preview_settings_probe"),symbol<decltype(PrivateApi::lock)>(module,"dotty_preview_settings_lock"),
 symbol<decltype(PrivateApi::list)>(module,"dotty_preview_settings_list"),symbol<decltype(PrivateApi::read)>(module,"dotty_preview_settings_read_bound"),
 symbol<decltype(PrivateApi::publish)>(module,"dotty_preview_settings_publish"),symbol<decltype(PrivateApi::prune)>(module,"dotty_preview_settings_prune_oldest")};
 uint64_t owner=77,now=100;auto thread=GetCurrentThreadId();int tests=0;
 auto verify=[&](bool ok){assert(ok);tests++;};
 std::wstring hint=L"https://chatgpt.com/dots/synthetic?id=sample";
 RouteValidator validator=[&](std::wstring_view route){return route==hint;}; // test-only stand-in for actual preview selected_route
 auto root=fixture/L"app-root1";assert(fs::create_directory(root));
 verify(refuses([&]{PreviewSettingsStore denied(a,root.wstring(),owner,false,validator);})&&!fs::exists(root/L"DottyPreviewSettings"));
 auto legacy=migrate_non_sensitive(L"{\"name\":\"Synthetic 🐱\",\"size\":100,\"rememberMic\":true,\"micApproved\":true,\"outputRoot\":\"fake\",\"brainText\":\"private synthetic instructions\",\"localVoice\":\"machine-specific\",\"url\":\"https://chatgpt.com/dots/legacy\",\"theme\":\"mint\"}");
 verify(legacy.text[3]==L"Synthetic 🐱"&&legacy.number[0]==75&&legacy.enums[0]==1&&legacy.enums[3]==2&&legacy.boolean[22]&&!legacy.boolean[21]);
 verify(legacy.text[2]==DOT_HOME&&legacy.text[4].empty()&&legacy.text[5].empty()&&legacy.text[6].empty());
 auto dir=root/L"DottyPreviewSettings";
 {
  PreviewSettingsStore store(a,root.wstring(),owner,true,validator);
  verify(store.recover_latest(owner).status==RecoveryStatus::empty);
  verify(refuses([&]{PreviewSettingsStore another(a,root.wstring(),owner,true,validator);}));
  serviceprobe_ServiceState s{};auto id=store.parent_id();assert(dotty_service_init(&s,owner,thread,now++,0,&id)==1);
  serviceprobe_Binding b{id,1,id,0,{},0,10,{1,2,3,4},{5,6,7,8}};
  assert(dotty_service_prepare(&s,owner,thread,now++,123,456,&b)==1);auto token=s.output;
  verify(!store.save(s,owner+1,now++,legacy,hint,true).published&&s.output.serial);
  verify(!store.save(s,owner,now++,legacy,hint,false).published&&s.output.serial);
  verify(!store.save(s,owner,now++,legacy,Text(L"https://evil.invalid"),true).published&&s.output.serial);
  auto r=store.save(s,owner,now++,legacy,hint,true);
  verify(r.gate==1&&r.published&&r.sequence==1&&!s.output.serial&&s.generation==2);
  verify(dotty_service_approve(&s,owner,thread,now++,&token,1,&b)==2);
  auto loaded=store.recover_latest(owner);
  verify(loaded.status==RecoveryStatus::latest_ok&&loaded.sequence==1&&loaded.record&&loaded.record->route_hint==hint&&loaded.record->prefs.text[2]==DOT_HOME&&!loaded.record->prefs.boolean[21]);
  auto changed=legacy;changed.text[3]=L"New";changed.boolean[21]=true;changed.text[2]=L"https://evil.invalid";changed.text[4]=L"do not save";changed.text[5]=L"machine";changed.text[6]=L"fake";
  auto second=store.save(s,owner,now++,changed,std::nullopt,false);
  verify(second.published&&second.sequence==2&&store.list(owner).generations==std::vector<uint64_t>({1,2}));
  auto latest=store.recover_latest(owner);
  verify(latest.record&&!latest.record->route_hint&&latest.record->prefs.text[3]==L"New"&&!latest.record->prefs.boolean[21]&&latest.record->prefs.text[2]==DOT_HOME&&latest.record->prefs.text[4].empty()&&latest.record->prefs.text[5].empty()&&latest.record->prefs.text[6].empty());
  auto file=dir/L"PreviewSettings-0000000000000002.json";auto corrupt=read_fixture(file);corrupt[0]='!';write_fixture(file,corrupt);
  verify(store.recover_latest(owner).status==RecoveryStatus::latest_corrupt);
  verify(!store.save(s,owner,now++,legacy,std::nullopt,false).published);
  verify(refuses([&]{store.recover_older(owner,1,false);}));
  auto older=store.recover_older(owner,1,true);
  verify(!older.route_hint&&older.prefs.text[3]==L"Synthetic 🐱"&&!older.prefs.boolean[21]);
  auto repaired=store.repair_from_older(s,owner,now++,1,true);
  verify(repaired.published&&repaired.sequence==3&&read_fixture(file)==corrupt);
  auto fixed=store.recover_latest(owner);
  verify(fixed.status==RecoveryStatus::latest_ok&&fixed.record&&!fixed.record->route_hint&&fixed.record->prefs.text[3]==L"Synthetic 🐱");
  verify(!store.prune_oldest(owner,1,true)); // preserve last three
  verify(store.save(s,owner,now++,legacy,hint,true).published);
  verify(!store.prune_oldest(owner,1,false));
  verify(store.prune_oldest(owner,1,true)&&store.list(owner).generations==std::vector<uint64_t>({2,3,4})&&!fs::exists(dir/L"PreviewSettings-0000000000000001.json"));
  verify(dotty_service_close(&s,owner,thread,now++)==1);
 }
 {
  // Reopen with independently validated canonical route no longer accepted.
  PreviewSettingsStore store(a,root.wstring(),owner,true,[](std::wstring_view){return false;});
  auto loaded=store.recover_latest(owner);
  verify(loaded.status==RecoveryStatus::latest_ok&&loaded.record&&loaded.record->route_hint_invalid&&!loaded.record->route_hint&&loaded.record->prefs.text[2]==DOT_HOME);
 }
 assert(blood_last_trap_code()==0);blood_thread_leave();winrt::uninit_apartment();
 std::cout<<"PASS: "<<tests<<" dedicated native preview store tests, safe prefs/migration, separate route hint, revision, explicit recovery/retention, actual private generation files only\n";
}
