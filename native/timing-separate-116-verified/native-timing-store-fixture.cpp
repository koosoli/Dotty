#include "native-timing-store.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace dotty_timing;namespace fs=std::filesystem;
namespace {
decltype(PrivateApi::publish) real_publish=nullptr;enum class Fault{none,before,after};Fault fault=Fault::none;
uint32_t inject_publish(uint64_t a,const uint16_t*b,size_t c,const uint8_t*d,size_t e,uint64_t f,const uint8_t*g,size_t h,uint64_t i,uint64_t seq,const uint8_t*k,size_t l,uint32_t m){if(fault==Fault::before)return 4;auto code=real_publish(a,b,c,d,e,f,g,h,i,seq,k,l,m);return !code&&fault==Fault::after?9:code;}
PrivateApi injected(){auto a=dotty_static_settings::private_api();real_publish=a.publish;a.publish=&inject_publish;return a;}
std::wstring exe_dir(){wchar_t b[32768]{};auto n=GetModuleFileNameW(nullptr,b,32768);assert(n&&n<32768);std::wstring s(b,n);s.resize(s.find_last_of(L"\\/"));return s;}
}
int main(){winrt::init_apartment(winrt::apartment_type::single_threaded);assert(blood_thread_enter()==0);{
 auto root=fs::path(exe_dir())/"timing-fixtures";assert(fs::create_directory(root));auto a=root/"full",b=root/"fail",c=root/"uncertain",d=root/"corrupt";for(auto p:{a,b,c,d})assert(fs::create_directory(p));
 int checks=0;auto v=[&](bool ok){assert(ok);++checks;};Values def{},choice{12,8,5,2};
  // Direct synthetic digest-domain proof independent of copied file ACL failure.
 Id first{1,2,3},other{1,2,4};auto body=encode({1,choice},first);v(decode(body,1,first)==Snapshot({1,choice}));bool rejected=false;try{(void)decode(body,1,other);}catch(...){rejected=true;}v(rejected);rejected=false;body[12]^=1;try{(void)decode(body,1,first);}catch(...){rejected=true;}v(rejected);
 auto folder=[](fs::path p){return p/"DottyNativePreviewTiming"/"DottyPreviewSettings";};
 auto count=[&](fs::path p){size_t n=0;for(auto const& e:fs::directory_iterator(folder(p)))if(e.path().filename().wstring().starts_with(L"PreviewSettings-")&&e.path().extension()==L".json")++n;return n;};
 {NativeTimingStore s(a.wstring(),true);auto r=s.load_verified();v(r.verified&&r.state==State::empty&&r.snapshot==Snapshot{}&&count(a)==0);
  auto noop=s.commit_exact(r.snapshot,def);v(noop.result==Write::unchanged&&noop.exact&&count(a)==0);
  auto bad=s.commit_exact(r.snapshot,Values{181,0,0,5});v(bad.result==Write::refused&&count(a)==0);
  auto saved=s.commit_exact(r.snapshot,choice);v(saved.result==Write::committed&&saved.exact&&saved.snapshot==Snapshot{1,choice}&&count(a)==1);
  v(s.commit_exact(r.snapshot,def).result==Write::refused&&count(a)==1);
  for(int i=1;i<=7;++i){auto cur=s.load_verified();auto x=choice;x.reply=uint16_t(12+i);auto t=s.commit_exact(cur.snapshot,x);v(t.result==Write::committed&&t.exact);}
  auto full=s.load_verified();v(full.state==State::full&&full.verified&&count(a)==8);
  v(s.commit_exact(full.snapshot,full.snapshot.values).result==Write::unchanged&&count(a)==8);
  v(s.commit_exact(full.snapshot,def).result==Write::refused&&count(a)==8);}
 {NativeTimingStore s(a.wstring(),true);auto r=s.load_verified();v(r.state==State::full&&r.snapshot.values.reply==19&&r.snapshot.values.poll==2);}
 for(auto item:{std::pair{b,Fault::before},std::pair{c,Fault::after}}){
  {NativeTimingStore s(item.first.wstring(),true,injected());auto r=s.load_verified();v(r.verified&&r.state==State::empty);fault=item.second;auto t=s.commit_exact(r.snapshot,choice);fault=Fault::none;
   if(item.second==Fault::before)v(t.result==Write::refused&&s.load_verified().state==State::empty&&count(item.first)==0);
   else{v(t.result==Write::uncertain&&s.load_verified().state==State::uncertain&&count(item.first)==1);v(s.commit_exact({},def).result==Write::uncertain);}}
  {NativeTimingStore s(item.first.wstring(),true);auto r=s.load_verified();v(r.verified&&r.snapshot.values==(item.second==Fault::before?def:choice));}
 }
 // Copy only a fixture-owned synthetic record to a different root: digest
 // binds directory identity, so old record is invalid in new namespace.
 {NativeTimingStore s(d.wstring(),true);v(s.load_verified().state==State::empty);}
 fs::copy_file(folder(c)/"PreviewSettings-0000000000000001.json",folder(d)/"PreviewSettings-0000000000000001.json");
 {NativeTimingStore s(d.wstring(),true);auto r=s.load_verified();v(!r.verified&&r.state==State::blocked);}
 for(auto p:{a,b,c,d})v(!fs::exists(p/"DottyNativePreviewPreferences")); // different namespaces, no v2 appearance writes
 std::cout<<"PASS separate native timing store "<<checks<<" synthetic checks\n";
 }blood_thread_leave();winrt::uninit_apartment();}
