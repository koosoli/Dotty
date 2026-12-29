#include "native-timing-store.hpp"
#include <cassert>
#include <filesystem>
#include <iostream>
using namespace dotty_timing;namespace fs=std::filesystem;
int wmain(int argc,wchar_t**argv){
 if(argc!=2)return 2;winrt::init_apartment(winrt::apartment_type::single_threaded);assert(blood_thread_enter()==0);
 {
  fs::path anchor(argv[1]);assert(!fs::exists(anchor));assert(fs::create_directory(anchor));auto a=anchor/"absent",b=anchor/"complete",c=anchor/"missinglog",d=anchor/"missinglock";for(auto p:{a,b,c,d})assert(fs::create_directory(p));unsigned n=0;
  auto api=dotty_static_settings::private_api();
  auto expected=[&](fs::path p,OpenState state){bool ok=false;try{NativeTimingStore s(p.wstring(),true,api,false);}catch(OpenError const& e){ok=e.state==state;}assert(ok);++n;};
  expected(a,OpenState::absent);assert(!fs::exists(a/"DottyNativePreviewTiming"));++n;
  // Create only ACL-pinned root in test-owned scratch, no actual user root.
  {auto path=c.wstring();Owned anchorHandle(api,api.open(units(path),path.size()));assert(anchorHandle.get());auto id=anchorHandle.identity();uint64_t h=0;assert(dotty_timing_root_probe(anchorHandle.get(),units(path),path.size(),idbytes(id),sizeof id,&h,1,1)==0&&h);Owned root(api,h);}
  expected(c,OpenState::blocked);assert(!fs::exists(c/"DottyNativePreviewTiming"/"DottyPreviewSettings"));++n;
  {NativeTimingStore s(b.wstring(),true);auto old=s.load_verified();assert(old.verified&&old.state==State::empty);assert(s.commit_exact(old.snapshot,{3,4,5,2}).result==Write::committed);}
  auto dir=b/"DottyNativePreviewTiming"/"DottyPreviewSettings";auto file=dir/"PreviewSettings-0000000000000001.json";auto stamp=fs::last_write_time(file);
  {NativeTimingStore s(b.wstring(),true,api,false);auto read=s.load_verified();assert((read.verified&&read.snapshot==Snapshot{1,{3,4,5,2}}));assert(fs::last_write_time(file)==stamp);++n;}
  {NativeTimingStore s(d.wstring(),true);assert(s.load_verified().state==State::empty);}
  auto lock=d/"DottyNativePreviewTiming"/"DottyPreviewSettings"/".writer.lock";assert(fs::remove(lock));expected(d,OpenState::blocked);assert(!fs::exists(lock));++n;
  std::cout<<"PASS timing existing-only "<<n<<"\n";
 }blood_thread_leave();winrt::uninit_apartment();
}
