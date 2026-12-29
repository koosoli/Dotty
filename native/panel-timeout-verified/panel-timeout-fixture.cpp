#include "reply-fit.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
#include <array>
extern "C" uint32_t dotty_panel_timeout_step(uint64_t* s,size_t len,uint32_t event,uint32_t panel,uint32_t explicit_focus,uint64_t now,int32_t chat,int32_t peek,int32_t reply,uint32_t animations,uint32_t blockers);
using namespace dotty_reply;
class BloodTimeout{
 std::array<uint64_t,6>s_{6,1,0,0,0,0};
 static uint32_t mask(Blockers b){
  return uint32_t(b.trusted)|uint32_t(b.editing)<<1|uint32_t(b.hovered)<<2|uint32_t(b.attachments)<<3|uint32_t(b.sending)<<4|uint32_t(b.dictating)<<5|
   uint32_t(b.focused)<<6|uint32_t(b.dialog)<<7|uint32_t(b.calling)<<8|uint32_t(b.review)<<9;
 }
 TimeoutAction call(uint32_t event,Panel panel,bool focus,uint64_t now,Preferences p={},Blockers b={}){
  auto out=dotty_panel_timeout_step(s_.data(),s_.size(),event,uint32_t(panel),focus,now,p.chatTimeout,p.peekTimeout,p.replyTimeout,p.animations,mask(b));
  assert(out<=3);return TimeoutAction(out);
 }
public:
 uint64_t epoch()const{return s_[1];}
 bool fading()const{return (s_[5]&2)!=0;}
 bool probe_due(uint64_t now)const{return (s_[2]&&now>=s_[2])||(s_[3]&&now>=s_[3])||(s_[4]&&now>=s_[4]);}
 TimeoutAction activity(uint64_t now,Preferences const&p){return call(1,Panel::other,false,now,p);}
 TimeoutAction set_panel(Panel panel,bool focus,uint64_t now,Preferences const&p){return call(0,panel,focus,now,p);}
 void focus(){call(2,Panel::other,false,0);}
 void blur(uint64_t now,Blockers const&b){call(3,Panel::other,false,now,{},b);}
 TimeoutAction tick(uint64_t now,Preferences const&p,Blockers const&b){return call(4,Panel::other,false,now,p,b);}
};
uint32_t rng=0x9ca821d1;uint32_t rnd(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}bool coin(){return (rnd()&1)!=0;}
int main(){
 if(blood_thread_enter()!=0)return 2;struct Exit{~Exit(){blood_thread_leave();}}ex;
 // Exhaustively every trusted/unknown source and blocker combination
 // at exact old blur/fade boundaries, including chat/peek/reply, explicit
 // focus, and animations off. Each run has an independent caller state.
 size_t exhaustive=0;
 for(unsigned mask=0;mask<1024;mask++)for(auto panel:{Panel::chat,Panel::peek,Panel::reply})for(bool explicitFocus:{false,true})for(bool animations:{false,true}){
  auto on=[&](unsigned bit){return bool(mask&(1u<<bit));};
  Blockers x{on(0),on(1),on(2),on(3),on(4),on(5),on(6),on(7),on(8),on(9)};
  Preferences p;p.chatTimeout=p.peekTimeout=p.replyTimeout=1;p.animations=animations;
  PanelTimeout a;BloodTimeout b;
  assert(a.set_panel(panel,explicitFocus,100,p)==b.set_panel(panel,explicitFocus,100,p));
  a.blur(200,x);b.blur(200,x);
  for(uint64_t now:{339,340,1099,1100,1339,1340,2100,2340}){
   assert(a.probe_due(now)==b.probe_due(now));
   assert(a.tick(now,p,x)==b.tick(now,p,x));
   assert(a.epoch()==b.epoch()&&a.fading()==b.fading());++exhaustive;
  }
 }
 std::cout<<exhaustive<<" exact exhaustive blocker/legacy panel deadline cases\n";
 // ABI rejection never mutates prior exact state and cannot collapse.
 std::array<uint64_t,6> wire{6,1,0,0,0,0};const auto unchanged=wire;
 constexpr uint32_t bad=2147483648u;
 assert(dotty_panel_timeout_step(wire.data(),5,4,0,0,1,1,1,1,1,0)==bad&&wire==unchanged);
 assert(dotty_panel_timeout_step(wire.data(),6,99,0,0,1,1,1,1,1,0)==bad&&wire==unchanged);
 assert(dotty_panel_timeout_step(wire.data(),6,4,99,0,1,1,1,1,1,0)==bad&&wire==unchanged);
 assert(dotty_panel_timeout_step(wire.data(),6,4,0,0,1,1,1,1,1,1024)==bad&&wire==unchanged);
 PanelTimeout a;BloodTimeout b;uint64_t now=0;
 for(unsigned i=0;i<200000;i++){
  now+=rnd()%20000;if(i%997==0&&now>500000)now-=500000;if(i==199995)now=UINT64_MAX-30;
  Preferences p;p.chatTimeout=int32_t(rnd()%185)-2;p.peekTimeout=int32_t(rnd()%185)-2;p.replyTimeout=int32_t(rnd()%185)-2;p.animations=coin();
  Blockers x{coin(),coin(),coin(),coin(),coin(),coin(),coin(),coin(),coin(),coin()};
  auto panel=Panel(rnd()%7);bool explicitFocus=coin();auto ev=rnd()%7;
  if(ev==0){assert(a.set_panel(panel,explicitFocus,now,p)==b.set_panel(panel,explicitFocus,now,p));}
  else if(ev==1){assert(a.activity(now,p)==b.activity(now,p));}
  else if(ev==2){a.focus();b.focus();}
  else if(ev==3){a.blur(now,x);b.blur(now,x);}
  else{assert(a.tick(now,p,x)==b.tick(now,p,x));}
  assert(a.epoch()==b.epoch()&&a.fading()==b.fading()&&a.probe_due(now)==b.probe_due(now));
  uint64_t future=now>UINT64_MAX-200000?UINT64_MAX:now+200000;
  assert(a.probe_due(future)==b.probe_due(future));
 }
 std::cout<<"200k exact PanelTimeout synthetic transitions incl source blockers and max-clock\n";
 auto bench=[](auto& state){
  auto t=std::chrono::steady_clock::now();uint64_t sum=0;
  Preferences p;p.chatTimeout=5;p.peekTimeout=5;p.replyTimeout=10;p.animations=true;
  Blockers x;x.trusted=true;
  for(unsigned i=0;i<200000;i++){
   auto now=uint64_t(i)*200;
   switch(i%41){
    case 0:sum+=uint32_t(state.set_panel(i%2?Panel::peek:Panel::reply,true,now,p));break;
    case 1:sum+=uint32_t(state.activity(now,p));break;
    case 2:state.blur(now,x);break;
    case 3:state.focus();break;
    default:x.hovered=i%53==0;sum+=uint32_t(state.tick(now,p,x));break;
   }
   sum+=state.epoch()+state.fading()+state.probe_due(now);
  }
  return std::pair{std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count(),sum};
 };
 PanelTimeout reference;BloodTimeout candidate;
 auto x=bench(reference),y=bench(candidate);assert(x.second==y.second);
 std::cout<<"200k timeout events C++ "<<x.first<<"ms Blood "<<y.first<<"ms checksum "<<x.second<<"\n";

}
