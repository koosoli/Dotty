#include "brain-legacy-migration.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
namespace fs=std::filesystem;
using namespace dotty_brain;
std::wstring exe_dir(){wchar_t b[32768]{};auto n=GetModuleFileNameW(nullptr,b,32768);assert(n&&n<32768);std::wstring s(b,n);s.resize(s.find_last_of(L"\\/"));return s;}
std::string read_fixture(fs::path const& p){std::ifstream f(p,std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),{}};}
void write_fixture(fs::path const& p,std::string const& s){std::ofstream f(p,std::ios::binary);assert(f);f.write(s.data(),s.size());assert(f.good());}
int main(){
 winrt::init_apartment(winrt::apartment_type::multi_threaded);assert(blood_thread_enter()==0);
 {
 auto fixture=fs::path(exe_dir())/"legacy-fixtures";assert(fs::create_directory(fixture));
 auto fresh=fixture/"new-brain",legacy=fixture/"allowlisted-legacy",other=fixture/"other";for(auto p:{fresh,legacy,other})assert(fs::create_directory(p));
 auto old=legacy/"dotty-settings.json";
 std::string source="{\"brainText\":\"  My own draft \",\"url\":\"https://evil.invalid\",\"micApproved\":true,\"outputRoot\":\"fake\",\"localVoice\":\"private-machine\"}";
 write_fixture(old,source);write_fixture(other/"dotty-settings.json",source);write_fixture(legacy/"another.json",source);
 uint64_t owner=77,generation=1,now=100;int tests=0;auto verify=[&](bool ok){assert(ok);++tests;};
 Store store(fresh.wstring(),owner,true);assert(store.state()==State::empty);
 LegacyMigration m(store,dotty_static_settings::legacy_api(),owner,{legacy.wstring()});
 verify(!m.prepare(owner,generation,now++,old.wstring(),true,false,1,2));
 verify(!m.prepare(owner,generation,now++,old.wstring(),false,true,1,2));
 verify(!m.prepare(owner+1,generation,now++,old.wstring(),true,true,1,2));
 verify(!m.prepare(owner,generation,now++,(other/"dotty-settings.json").wstring(),true,true,1,2));
 verify(!m.prepare(owner,generation,now++,(legacy/"another.json").wstring(),true,true,1,2));
 for(auto invalid:{"{}","null","[]","{\"brainText\":null}","{\"brainText\":true}","{\"brainText\":42}","{\"brainText\":{}}","{\"brainText\":[]}","{\"brainText\":\"   \"}","{\"brainText\":\"bad"}){
  write_fixture(old,invalid);verify(!m.prepare(owner,generation,now++,old.wstring(),true,true,1,2));
 }
 write_fixture(old,source);
 auto p=m.prepare(owner,generation,now++,old.wstring(),true,true,1,2);verify(p&&p->draft==L"My own draft"&&p->source_length==source.size()&&m.busy());
 verify(!m.approve(owner,generation,now++,p->token,true,false).saved&&!m.busy()&&store.read(owner,true).sequence==0);
 verify(!m.approve(owner,generation,now++,p->token,true,true).saved);
 p=m.prepare(owner,generation,now++,old.wstring(),true,true,1,2);verify(bool(p));write_fixture(old,source+" ");
 verify(!m.approve(owner,generation,now++,p->token,true,true).saved);write_fixture(old,source);
 p=m.prepare(owner,generation,now++,old.wstring(),true,true,1,2);verify(bool(p));auto replacement=legacy/"replace.tmp";write_fixture(replacement,source);assert(DeleteFileW(old.c_str()));assert(MoveFileW(replacement.c_str(),old.c_str()));
 verify(!m.approve(owner,generation,now++,p->token,true,true).saved);
 p=m.prepare(owner,generation,now++,old.wstring(),true,true,1,2);verify(bool(p));generation++;verify(!m.approve(owner,generation,now++,p->token,true,true).saved);
 p=m.prepare(owner,generation,now++,old.wstring(),true,true,1,2);verify(bool(p));now+=120001;verify(!m.approve(owner,generation,now++,p->token,true,true).saved);
 p=m.prepare(owner,generation,now++,old.wstring(),true,true,1,2);verify(bool(p));auto forged=p->token;forged.a++;verify(!m.approve(owner,generation,now++,forged,true,true).saved&&m.busy());
 auto saved=m.approve(owner,generation,now++,p->token,true,true);verify(saved.saved&&saved.sequence==1&&store.read(owner,true).text==L"My own draft"&&read_fixture(old)==source);
 verify(!m.prepare(owner,generation,now++,old.wstring(),true,true,1,2));
 std::cout<<"Verified "<<tests<<" exact consent, migration and malformed-source assertions\n";
 store.close(owner);
 }
 blood_thread_leave();winrt::uninit_apartment();
 std::cout<<"PASS: explicit legacy own Brain migration fixture\n";
}
