#include "timing-ui-contract.hpp"
#include "timing-transaction.hpp"
#include "reply-fit.hpp"
#include "read-observer-policy.hpp"
#include "settings-panel-capabilities.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_timing;
using namespace dotty_timing_ui;
struct FakeStore:Store{
 Read state{State::empty,{0,{}},true}; bool refuse=false,uncertain=false;unsigned writes=0;
 Read load_verified()override{return state;}
 Receipt commit_exact(Snapshot const& old,Values next)override{++writes;if(old!=state.snapshot||refuse)return{};if(uncertain)return{Write::uncertain,{},false};state={State::ready,{old.sequence+1,next},true};return{Write::committed,state.snapshot,true};}
};
int main(){
 winrt::init_apartment(winrt::apartment_type::single_threaded);assert(blood_thread_enter()==0);
 {
 using namespace dotty_reply;using namespace dotty_receive;
 unsigned cases=0;
 auto state=dotty_settings_capability::state();auto count=state.GetNamedArray(L"writable").Size();
 auto base=project(state,{});assert(base.GetNamedArray(L"writable").Size()==count);
 Gate live{State::empty,true,true,true,true,false};auto caps=project(state,live);
 assert(caps.GetNamedArray(L"writable").Size()==count+4&&caps.GetNamedObject(L"audio").Stringify()==state.GetNamedObject(L"audio").Stringify());++cases;
 JsonObject displayed;assert(apply_verified_values(displayed,{},true));JsonObject edited=JsonObject::Parse(displayed.Stringify());Values desired{3,2,4,2};
 assert(apply_verified_values(edited,desired,true));auto changed=split(edited,displayed,{},live);assert(changed&&changed->changed&&changed->timing==desired&&!changed->appearance.Size());assert(!split(edited,displayed,{},{}));++cases;
 edited.Insert(L"timeout",JsonValue::CreateStringValue(L"3"));assert(!split(edited,displayed,{},live));++cases;
 edited=JsonObject::Parse(displayed.Stringify());edited.Remove(L"pollSeconds");assert(!split(edited,displayed,{},live));++cases;
 FakeStore disk;Digest d{};d[0]=1;Scope scope{1,2,3,4,5};AppearancePlan plan{d,d,4};Transaction tx(disk,{});
 auto owner=[&](Scope const& x){return x==scope;};auto result=tx.save(scope,owner,plan,disk.state.snapshot,desired,false);assert(result.result==Result::refused&&disk.writes==0);++cases;
 result=tx.save(scope,owner,plan,disk.state.snapshot,desired,true);assert(result.result==Result::saved&&result.timing_effect&&result.timing_effect->values==desired&&disk.writes==1);++cases;
 assert(apply_verified_values(displayed,result.timing_effect->values,true));Preferences p;
 p.replyTimeout=int32_t(displayed.GetNamedNumber(L"timeout"));p.peekTimeout=int32_t(displayed.GetNamedNumber(L"peekTimeout"));p.chatTimeout=int32_t(displayed.GetNamedNumber(L"chatTimeout"));int poll=int(displayed.GetNamedNumber(L"pollSeconds"));
 Blockers clear;clear.trusted=true;PanelTimeout timer;auto oldEpoch=timer.epoch();timer.set_panel(Panel::other,true,100,p);assert(timer.epoch()!=oldEpoch&&!timer.probe_due(100000));++cases;
 for(auto [panel,sec]:{std::pair{Panel::reply,3},std::pair{Panel::peek,2},std::pair{Panel::chat,4}}){
  timer.set_panel(panel,true,10000,p);assert(timer.tick(10000+sec*1000-1,p,clear)==TimeoutAction::none);
  assert(timer.probe_due(10000+sec*1000));assert(timer.tick(10000+sec*1000,p,clear)==TimeoutAction::showFade);
  assert(timer.tick(10000+sec*1000+240,p,clear)==TimeoutAction::collapse);++cases;
 }
 timer.set_panel(Panel::reply,true,20000,p);auto retired=timer.epoch();timer.set_panel(Panel::other,true,20001,p);assert(timer.epoch()!=retired&&!timer.probe_due(90000));++cases;
 for(int value=2;value<=5;++value){assert(poll_ms(false,value)==unsigned(value*1000));assert(poll_ms(true,value)==1000);assert(poll_ms(true,value,false,true)==750);assert(poll_ms(true,value,true,true)==5000);++cases;}
 assert(poll_ms(false,poll)==2000);ReadClock clock;clock.begin(10000);auto due=clock.finish(10100,poll_ms(false,poll),false);assert(due==12100);
 due=clock.hint(10200,due,false);assert(due==11000);clock.begin(due);assert(clock.finish(11100,poll_ms(false,poll,false,true),false)==11850);++cases;
 clock.begin(11850);due=clock.finish(11900,poll_ms(false,poll,true,true),true);assert(due==16900);assert(clock.hint(12000,due,false)==due);++cases;
 disk.refuse=true;result=tx.save(scope,owner,plan,disk.state.snapshot,{},true);assert(result.result==Result::refused&&!result.timing_effect&&disk.state.snapshot.values==desired);++cases;
 disk.refuse=false;disk.uncertain=true;result=tx.save(scope,owner,plan,disk.state.snapshot,{},true);assert(result.result==Result::timing_uncertain&&tx.blocked()&&!result.timing_effect);++cases;
 assert(displayed.GetNamedNumber(L"pollSeconds")==2);++cases;
 std::cout<<"timing UI 241/116 synthetic host wrappers PASS "<<cases<<"\n";
 }
 blood_thread_leave();winrt::uninit_apartment();
}
