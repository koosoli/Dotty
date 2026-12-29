#include "read-observer-policy.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_receive;
int main(){
 assert(!observer_owner_idle({}));unsigned checked=0;
 for(unsigned bits=0;bits<16384;++bits){
  auto b=[&](unsigned i){return (bits&(1u<<i))!=0;};
  ObserverOwnerFacts f{b(0),b(1),b(2),b(3),b(4),b(5),b(6),b(7),b(8),b(9),b(10),b(11),b(12),b(13)};
  assert(observer_owner_idle(f)==((b(0)!=b(1))&&b(2)&&b(3)&&!(bits&0x7f0)&&b(11)&&b(12)&&!b(13)));++checked;
 }
 for(int seconds=-20;seconds<=20;++seconds)for(unsigned b=0;b<8;++b){
  bool working=b&1,failed=b&2,pending=b&4;
  assert(poll_ms(working,seconds,failed,pending)==(failed?5000u:pending?750u:working?1000u:uint32_t(seconds<2?2:seconds>5?5:seconds)*1000u));++checked;
 }
 ReadClock c;c.begin(10000);assert(c.finish(10010,750,false)==10760);c.begin(10760);assert(c.finish(10770,5000,true)==15770);assert(c.hint(10800,15770,false)==15770);
 std::cout<<"PASS "<<checked<<" observer owner and cadence exact synthetic cases\n";
}
