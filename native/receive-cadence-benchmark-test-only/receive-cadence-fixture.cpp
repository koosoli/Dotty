#include "oracle.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
#include <random>
#include <vector>
extern "C" uint32_t dotty_receive_cadence_step(uint64_t*,size_t,uint32_t,uint64_t,uint64_t,int32_t,uint32_t);
extern "C" int32_t blood_thread_enter();
extern "C" void blood_thread_leave();
using namespace dotty_receive;
int main(){assert(blood_thread_enter()==0);std::array<uint64_t,4>s{};unsigned long long checks=0;
 auto step=[&](uint32_t e,uint64_t n,uint64_t c,int32_t sec,uint32_t f){assert(dotty_receive_cadence_step(s.data(),s.size(),e,n,c,sec,f)==1);++checks;return s[3];};
 for(uint32_t m=0;m<16384;++m){ObserverOwnerFacts f{bool(m&1),bool(m&2),bool(m&4),bool(m&8),bool(m&16),bool(m&32),bool(m&64),bool(m&128),bool(m&256),bool(m&512),bool(m&1024),bool(m&2048),bool(m&4096),bool(m&8192)};assert(step(5,0,0,0,m)==observer_owner_idle(f));}
 for(int sec=-32;sec<=32;++sec)for(unsigned f=0;f<8;++f)assert(step(4,0,0,sec,f)==poll_ms(f&1,sec,f&2,f&4));
 for(int sec:{INT32_MIN,INT32_MAX})for(unsigned f=0;f<8;++f)assert(step(4,0,0,sec,f)==poll_ms(f&1,sec,f&2,f&4));
 std::mt19937_64 rng(20261229);ReadClock c;uint64_t now=0,due=0;
 for(unsigned i=0;i<200000;++i){auto e=uint32_t(rng()%4);now=due_after(now,rng()%9000);if(i%9999==0)now=UINT64_MAX-rng()%1000;
  if(e==0){c.reset();step(0,0,0,0,0);due=0;now=0;}else if(e==1){c.begin(now);step(1,now,0,0,0);}
  else if(e==2){auto a=uint32_t(rng()%2);auto want=c.hint(now,due,a);auto got=step(2,now,due,0,a);assert(want==got);due=want;}
  else {auto f=uint32_t(rng()%8);auto sec=int32_t(rng()%12)-3;auto want=c.finish(now,poll_ms(f&1,sec,f&2,f&4),f&2);auto got=step(3,now,0,sec,f);assert(want==got);due=want;}
 }
 auto before=s;assert(dotty_receive_cadence_step(s.data(),4,6,0,0,0,0)==0&&s==before);assert(dotty_receive_cadence_step(s.data(),4,5,0,0,0,16384)==0&&s==before);
 // Timed matched deterministic event stream; no RNG, assertions or output in loop.
 struct E{uint32_t e,f;uint64_t now;int32_t sec;};std::vector<E> ev;ev.reserve(400000);
 for(uint32_t i=0;i<400000;++i){auto e=i%4;ev.push_back({e==0?1u:e==1?2u:e==2?3u:4u,e==1?i/4%2:e==2||e==3?i/4%8:0,uint64_t(i)*500,2+int(i/4%4)});}
 auto run=[&](bool blood){ReadClock ref;std::array<uint64_t,4> st{};uint64_t d=0,sum=0;for(auto const& x:ev){if(blood){dotty_receive_cadence_step(st.data(),4,x.e,x.now,d,x.sec,x.f);if(x.e!=1&&x.e!=4)d=st[3];sum+=st[3];}
 else {uint64_t out=0;if(x.e==1)ref.begin(x.now);else if(x.e==2){d=ref.hint(x.now,d,x.f);out=d;}else if(x.e==3){d=ref.finish(x.now,poll_ms(x.f&1,x.sec,x.f&2,x.f&4),x.f&2);out=d;}else out=poll_ms(x.f&1,x.sec,x.f&2,x.f&4);sum+=out;}}return sum;};
 assert(run(false)==run(true));for(int i=0;i<5;++i){for(bool b:{bool(i%2),!bool(i%2)}){auto start=std::chrono::steady_clock::now();volatile auto sink=run(b);auto ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/ev.size();std::cout<<(b?"blood":"cpp")<<" ns/event "<<ns<<" checksum "<<sink<<"\n";}}
 blood_thread_leave();std::cout<<"PASS receive cadence exact "<<checks<<" differential steps\n";
}
