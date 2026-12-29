#include "durable-consent.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
#include <aclapi.h>
namespace fs=std::filesystem;
using namespace dotty_mic_storage;
using dotty_mic_host::Consent;
using dotty_mic_host::ConsentKey;
std::wstring exe_dir(){wchar_t b[32768]{};auto n=GetModuleFileNameW(nullptr,b,32768);assert(n&&n<32768);std::wstring s(b,n);s.resize(s.find_last_of(L"\\/"));return s;}
std::string read_fixture(fs::path const& p){std::ifstream f(p,std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),{}};}
void write_fixture(fs::path const& p,std::string const& s){std::ofstream f(p,std::ios::binary);assert(f);f.write(s.data(),s.size());assert(f.good());}
template<class F>bool refuses(F f){try{f();return false;}catch(...){return true;}}
ConsentKey call{1,L"synthetic-principal",L"official-profile",L"synthetic-dot-123"};
ConsentKey dict{2,L"synthetic-principal",L"local-profile",L"synthetic-dot-123"};
decltype(PrivateApi::publish) actual_publish=nullptr;bool fail_write=false;
uint32_t inject_publish(uint64_t a,const uint16_t*b,size_t c,const uint8_t*d,size_t e,uint64_t f,const uint8_t*g,size_t h,uint64_t i,uint64_t j,const uint8_t*k,size_t l,uint32_t m){
 if(fail_write)return 4;return actual_publish(a,b,c,d,e,f,g,h,i,j,k,l,m);
}
fs::path latest_file(fs::path const& anchor){
 auto dir=anchor/"DottyNativePreviewConsent"/"DottyPreviewSettings";fs::path latest;
 for(auto const& e:fs::directory_iterator(dir)){auto n=e.path().filename().wstring();if(n.starts_with(L"PreviewSettings-")&&n.ends_with(L".json")&&(latest.empty()||n>latest.filename().wstring()))latest=e.path();}
 assert(!latest.empty());return latest;
}
int wmain(int argc,wchar_t**argv){
 auto base=fs::path(exe_dir());
 if(argc==2){
  auto root=base/"crash-fixture";
  if(!wcscmp(argv[1],L"--prepare-crash")){assert(fs::create_directory(root));DurableStore s(root.wstring(),true);assert(s.health()==Health::active&&s.save({1,call,true})&&s.close_clean(true));return 0;}
  if(!wcscmp(argv[1],L"--crash")){DurableStore s(root.wstring(),true);assert(s.health()==Health::active&&s.load(call).value);ExitProcess(0);}
  if(!wcscmp(argv[1],L"--recover-crash")){DurableStore s(root.wstring(),true);assert(s.health()==Health::active&&s.crash_recovered()&&s.load(call).ok&&!s.load(call).value&&s.close_clean(true));std::cout<<"PASS: actual process-exit dirty epoch prevents remembered consent resurrection\n";return 0;}
  return 98;
 }
 assert(argc==1);auto fixture=base/"fixtures";assert(fs::create_directory(fixture));
 auto root=fixture/"trusted-anchor",weak=fixture/"weak-anchor",tamper=fixture/"tamper-anchor",failure=fixture/"failure-anchor",aclroot=fixture/"acl-anchor",limitroot=fixture/"limit-anchor";
 for(auto p:{root,weak,tamper,failure,aclroot,limitroot})assert(fs::create_directory(p));
 int tests=0;auto verify=[&](bool ok){assert(ok);++tests;};
 {
  DurableStore inactive(root.wstring(),false);verify(inactive.health()==Health::inactive&&!inactive.load(call).ok&&!inactive.save({1,call,true})&&!fs::exists(root/"DottyNativePreviewConsent"));
  assert(fs::create_directory(weak/"DottyNativePreviewConsent"));DurableStore blocked(weak.wstring(),true);verify(blocked.health()==Health::blocked&&!blocked.load(call).ok);
 }
 {
  DurableStore s(root.wstring(),true);verify(s.health()==Health::active&&!s.crash_recovered()&&s.load(call).ok&&!s.load(call).value);
  DurableStore second(root.wstring(),true);verify(second.health()==Health::blocked&&!second.load(call).ok);
  verify(!s.save({0,call,true})&&!s.save({1,call,false}));
  auto invalid=call;invalid.selected_id=L"overview";verify(!s.save({1,invalid,true})&&!s.load(invalid).ok);
  verify(s.save({1,call,true})&&s.load(call).value&&s.load(call).value->key==call);
  verify(s.load(dict).ok&&!s.load(dict).value);
  auto other=call;other.principal=L"other-principal";verify(s.load(other).ok&&!s.load(other).value);
  other=call;other.profile=L"other-profile";verify(s.load(other).ok&&!s.load(other).value);
  other=call;other.selected_id=L"synthetic-dot-456";verify(s.load(other).ok&&!s.load(other).value);
  other=call;other.purpose=2;verify(s.load(other).ok&&!s.load(other).value);
  verify(s.save({1,dict,true})&&s.load(dict).value);
  bool wrong_thread=false;std::thread t([&]{wrong_thread=!s.load(call).ok&&!s.erase(call);});t.join();verify(wrong_thread&&s.load(call).value);
  verify(!s.close_clean(false)&&s.health()==Health::active);
  verify(s.close_clean(true)&&s.health()==Health::closed&&!s.load(call).ok);
 }
 {
  DurableStore s(root.wstring(),true);verify(s.health()==Health::active&&!s.crash_recovered()&&s.load(call).value&&s.load(dict).value);
  verify(s.erase(call)&&s.load(call).ok&&!s.load(call).value&&s.load(dict).value);
  verify(s.erase(call));verify(s.close_clean(true));
 }
 {
  DurableStore s(root.wstring(),true);verify(s.health()==Health::active&&!s.load(call).value&&s.load(dict).value);
  verify(s.save({1,call,true})); // no clean close -> simulated abrupt shutdown
 }
 {
  DurableStore s(root.wstring(),true);verify(s.health()==Health::active&&s.crash_recovered()&&!s.load(call).value&&!s.load(dict).value);
  for(int n=0;n<12;n++){verify(s.save({1,call,true}));verify(s.erase(call));}
  verify(s.close_clean(true));
 }
 // Authenticated DPAPI format exact sequence and root identity binding.
 {
  Id id{11,22,33};auto first=seal({7,true,{call,dict}},id),second=seal({7,true,{call,dict}},id);verify(first!=second);
  auto r=unseal(first,7,id);verify(r.clean&&r.keys==std::vector<ConsentKey>({call,dict}));
  verify(refuses([&]{unseal(first,8,id);}));
  verify(refuses([&]{unseal(first,7,Id{11,22,34});}));
  first.back()^=1;verify(refuses([&]{unseal(first,7,id);}));
  verify(refuses([&]{seal({7,true,{call,call}},id);}));
  auto valid=serial({7,true,{call}});valid.push_back(0);verify(refuses([&]{parse(valid,7);}));
  auto malformed=serial({7,true,{call}});malformed[12]=2;verify(refuses([&]{parse(malformed,7);}));
  verify(refuses([&]{parse({},7);}));
 }
 {
  DurableStore s(tamper.wstring(),true);verify(s.health()==Health::active&&s.save({1,call,true})&&s.close_clean(true));
 }
 auto latest=latest_file(tamper);auto ciphertext=read_fixture(latest);verify(ciphertext.starts_with("DMCP1")&&ciphertext.find("synthetic-principal")==std::string::npos);
 // Substitute old boolean legacy document in actual synthetic generation.
 write_fixture(latest,"{\"micApproved\":true,\"rememberMic\":true}");
 {
  DurableStore denied(tamper.wstring(),true);verify(denied.health()==Health::blocked&&!denied.load(call).ok&&!denied.save({1,call,true}));
 }
 verify(read_fixture(latest)=="{\"micApproved\":true,\"rememberMic\":true}");
 // Dirty startup guarantees failed revoke cannot restore prior clean grant
 // on next launch, even if erase cannot write anything.
 {
  DurableStore s(failure.wstring(),true);verify(s.health()==Health::active&&s.save({1,call,true})&&s.close_clean(true));
 }
 {
  auto api=dotty_static_settings::private_api();actual_publish=api.publish;api.publish=&inject_publish;
  DurableStore s(failure.wstring(),true,api);verify(s.health()==Health::active&&s.load(call).value);
  fail_write=true;verify(!s.erase(call)&&s.health()==Health::fault&&!s.load(call).ok&&!s.close_clean(true));fail_write=false;
 }
 {
  DurableStore s(failure.wstring(),true);verify(s.health()==Health::active&&s.crash_recovered()&&s.load(call).ok&&!s.load(call).value);
  verify(s.close_clean(true));
 }
 // If startup fails before dirty append, expose no stored grant in that
 // failed session; no promise of writing a tombstone on unavailable storage.
 {
  auto api=dotty_static_settings::private_api();actual_publish=api.publish;api.publish=&inject_publish;
  fail_write=true;DurableStore unavailable(failure.wstring(),true,api);verify(unavailable.health()==Health::fault&&!unavailable.load(call).ok&&!unavailable.close_clean(true));fail_write=false;
 }
 // Live ACL downgrade faults exact active store and prevents any clean seal.
 {
  DurableStore s(aclroot.wstring(),true);verify(s.health()==Health::active&&s.save({1,call,true}));
  auto path=aclroot/"DottyNativePreviewConsent";PACL acl=nullptr;PSECURITY_DESCRIPTOR sd=nullptr;
  assert(GetNamedSecurityInfoW(const_cast<wchar_t*>(path.c_str()),SE_FILE_OBJECT,DACL_SECURITY_INFORMATION,nullptr,nullptr,&acl,nullptr,&sd)==ERROR_SUCCESS);
  auto code=SetNamedSecurityInfoW(const_cast<wchar_t*>(path.c_str()),SE_FILE_OBJECT,DACL_SECURITY_INFORMATION|UNPROTECTED_DACL_SECURITY_INFORMATION,nullptr,nullptr,acl,nullptr);LocalFree(sd);
  verify(code==ERROR_SUCCESS&&!s.healthy()&&s.health()==Health::fault&&!s.load(call).ok&&!s.close_clean(true));
 }
 {
  DurableStore s(aclroot.wstring(),true);verify(s.health()==Health::blocked&&!s.load(call).ok);
 }
 // Bounded key count; overflow faults rather than dropping existing scope
 // silently and reintroducing a grant on restart.
 {
  DurableStore s(limitroot.wstring(),true);verify(s.health()==Health::active);
  for(unsigned i=0;i<MaxKeys;++i){auto k=call;k.profile=L"synthetic-"+std::to_wstring(i);verify(s.save({1,k,true}));}
  verify(!s.save({1,call,true})&&s.health()==Health::fault&&!s.close_clean(true));
 }
 {
  DurableStore s(limitroot.wstring(),true);verify(s.health()==Health::active&&s.crash_recovered()&&!s.load(call).value&&s.close_clean(true));
 }
 std::cout<<"PASS: "<<tests<<" exact scoped consent, DPAPI, dirty crash epoch and injected revoke failure\n";
}
