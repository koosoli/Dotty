#include "settings-store.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace dotty_settings;
namespace fs=std::filesystem;
template<class F> F symbol(HMODULE m,char const* name){auto p=GetProcAddress(m,name);assert(p);return reinterpret_cast<F>(p);}
std::wstring exe_dir(){wchar_t b[32768]{};auto n=GetModuleFileNameW(nullptr,b,32768);assert(n&&n<32768);std::wstring s(b,n);s.resize(s.find_last_of(L"\\/"));return s;}
void write_fixture(fs::path const& p,std::string const& s){std::ofstream f(p,std::ios::binary);assert(f);f.write(s.data(),std::streamsize(s.size()));assert(f.good());}
std::string read_fixture(fs::path const& p){std::ifstream f(p,std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),{}};}
template<class F>bool refuses(F f){try{f();return false;}catch(...){return true;}}
int main(){
 winrt::init_apartment(winrt::apartment_type::multi_threaded);assert(blood_thread_enter()==0);
 auto edir=exe_dir();auto root=fs::path(edir)/L"fixtures";assert(fs::create_directory(root));
 auto module=LoadLibraryExW((edir+L"\\adapter.dll").c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);assert(module);
 AtomicApi api{symbol<decltype(AtomicApi::open)>(module,"dotty_os_open_base"),symbol<decltype(AtomicApi::close)>(module,"dotty_os_close_base"),symbol<decltype(AtomicApi::identity)>(module,"dotty_os_base_identity"),
 symbol<decltype(AtomicApi::default_probe)>(module,"dotty_os_default_probe"),symbol<decltype(AtomicApi::default_create)>(module,"dotty_os_default_create"),symbol<decltype(AtomicApi::output_probe)>(module,"dotty_os_output_probe"),symbol<decltype(AtomicApi::output_create)>(module,"dotty_os_output_create"),symbol<decltype(AtomicApi::publish)>(module,"dotty_os_publish_bound")};
 auto read=symbol<ReadLeaf>(module,"dotty_os_read_leaf");
 auto safe=preview_safe(normalize(L"{\"name\":\"Synthetic 🐱\",\"rememberMic\":true,\"micApproved\":true,\"outputRoot\":\"fake\",\"url\":\"https://evil.invalid\"}",true));
 auto altered=form_update(safe,L"{\"name\":\"Changed\",\"size\":99.5,\"rememberMic\":true,\"micApproved\":true,\"outputRoot\":\"inject\",\"url\":\"https://evil.invalid\",\"brainText\":\"inject\",\"x\":88,\"panelSizes\":{\"chat\":[500,500]}}");
 assert(altered.text[3]==L"Changed"&&altered.number[0]==100&&!altered.boolean[21]&&altered.boolean[22]&&altered.text[2]==DOT_HOME&&altered.text[6].empty()&&altered.text[4].empty()&&!altered.coordinates[0]&&!altered.panels[0]);
 assert(refuses([&]{form_update(safe,L"{\"shortcutChat\":\"A\"}");}));
 assert(refuses([&]{form_update(safe,L"{\"shortcutChat\":\"Control+Alt+Shift+V\"}");}));
 assert(refuses([&]{form_update(safe,L"{\"shortcutChat\":null}");}));
 auto rootid=Id{};uint64_t owner=77,now=100;auto thread=GetCurrentThreadId();serviceprobe_ServiceState state{};
 {
  SyntheticStore store(api,read,root.wstring(),owner);
  rootid=store.root_id();assert(dotty_service_init(&state,owner,thread,now++,0,&rootid)==1);
  serviceprobe_Binding b{rootid,1,rootid,0,{},0,10,{1,2,3,4},{5,6,7,8}};
  assert(dotty_service_prepare(&state,owner,thread,now++,123,456,&b)==1&&state.output.serial);
  auto token=state.output;
  assert(!store.save(state,owner+1,now++,1,safe).published&&!fs::exists(root/L"workflows")&&state.output.serial);
  auto injected=safe;injected.boolean[21]=true;
  assert(!store.save(state,owner,now++,1,injected).published&&!fs::exists(root/L"workflows")&&state.output.serial);
  auto first=store.save(state,owner,now++,1,safe);
  assert(first.gate==1&&first.published&&!first.uncertain&&!state.output.serial&&state.generation==2);
  assert(dotty_service_approve(&state,owner,thread,now++,&token,1,&b)==2);
  assert(store.read_exact(owner,1)==json_bytes(safe));
  auto second=store.save(state,owner,now++,2,altered);
  assert(second.gate==1&&second.published&&state.generation==3);
  assert(store.read_exact(owner,2)==json_bytes(altered)&&store.read_exact(owner,1)==json_bytes(safe));
  auto reopened=store.read_preview(owner,2);assert(reopened.text[3]==L"Changed"&&!reopened.boolean[21]&&reopened.text[2]==DOT_HOME);
  assert(!store.save(state,owner,now++,2,safe).published&&store.read_exact(owner,2)==json_bytes(altered));
  auto existing=root/L"workflows"/generation_name(3);write_fixture(existing,"external sentinel");
  auto collision=store.save(state,owner,now++,3,safe);
  assert(collision.gate==1&&!collision.published&&collision.native_status==7&&read_fixture(existing)=="external sentinel");
  assert(!store.save(state,owner,now++,3,safe).published);
  auto latest=root/L"workflows"/generation_name(2);auto corrupt=read_fixture(latest);auto at=corrupt.find("\"sha256\":\"");assert(at!=std::string::npos);auto index=at+10;corrupt[index]=corrupt[index]=='0'?'1':'0';write_fixture(latest,corrupt);
  assert(refuses([&]{store.read_exact(owner,2);})&&store.read_exact(owner,1)==json_bytes(safe));
  assert(refuses([&]{store.read_preview(owner,2);}));
  // Valid checksum but malformed snapshot is not trusted settings.
  auto invalid=root/L"workflows"/generation_name(4);write_fixture(invalid,envelope(4,"{\"not-settings\":1}"));
  assert(refuses([&]{store.read_preview(owner,4);}));
  assert(dotty_service_close(&state,owner,thread,now++)==1);
 }
 // Re-open store read-only, no automatic fallback or permission restoration.
 {
  SyntheticStore store(api,read,root.wstring(),owner);
  assert(store.read_exact(owner,1)==json_bytes(safe)&&refuses([&]{store.read_exact(owner,2);}));
 }
 assert(blood_last_trap_code()==0);blood_thread_leave();winrt::uninit_apartment();
 std::cout<<"PASS: native form merge, direct Blood revision revokes pending export, actual bound immutable settings generations, no overwrite, corruption/schema refusal, explicit read and reopen\n";
}
