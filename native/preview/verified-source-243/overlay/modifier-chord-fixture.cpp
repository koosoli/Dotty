#include "modifier-chord.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_preview::shortcut;
struct Legacy{unsigned held;bool armed,contaminated;uint64_t start;};
static bool old(Legacy& s,unsigned key,bool down,uint64_t now){
 if(!key){if(s.held)s.contaminated=true;return false;}
 if(down){if(!s.held){s.start=now;s.armed=false;s.contaminated=false;}s.held|=key;
 if(s.held&ra)s.contaminated=true;
 if((s.held&(lc|rc))&&(s.held&la)&&(s.held&(ls|rs))&&!s.contaminated)s.armed=true;return false;}
 s.held&=~key;if(s.held)return false;
 const bool fire=s.armed&&!s.contaminated&&now>=s.start&&now-s.start<=1500;
 s.armed=s.contaminated=false;s.start=0;return fire;
}
int main(){
 uint32_t rng=0x5ca1ab1e;auto rand=[&](){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;};
 constexpr unsigned keys[]={0,lc,rc,la,ra,ls,rs};unsigned fires=0;
 for(unsigned trial=0;trial<10000;++trial){
  ChordState x{};Legacy y{};uint64_t t=10;
  for(unsigned event=0;event<30;++event){auto k=keys[rand()%7];auto down=bool(rand()&1);t+=rand()%250;auto a=x.step(k,down,t),b=old(y,k,down,t);
   assert(a==b&&x.held==y.held&&x.armed==y.armed&&x.contaminated==y.contaminated&&x.start==y.start);fires+=a;}
 }
 ChordState x;assert(!x.step(lc,true,1)&&!x.step(la,true,2)&&!x.step(ls,true,3)&&!x.step(ls,false,4)&&!x.step(la,false,5)&&x.step(lc,false,6));
 for(unsigned b=0;b<8;++b)assert(toggle(b&1,b&2,b&4)==(!(b&1)?Toggle::refuse:(b&6)?Toggle::close:Toggle::open));
 GlobalChord neverRegistered;assert(!neverRegistered.registered()); // no configure/hook/keyboard/foreground calls
 std::cout<<"PASS 300000 exact old chord state transitions, "<<fires<<" fires; toggle policy; no hook enabled\n";
}
