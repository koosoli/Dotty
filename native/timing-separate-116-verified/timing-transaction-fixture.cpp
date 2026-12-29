#include "timing-transaction.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_timing;
struct Fake:Store{Snapshot current{};State state=State::empty;Write fault=Write::committed;bool mismatch=false;uint64_t gap=1;std::function<void()> after;int writes=0,reads=0;
 Read load_verified()override{++reads;return {state,current,state==State::empty||state==State::ready||state==State::full};}
 Receipt commit_exact(Snapshot const& expected,Values v)override{++writes;if(current!=expected||fault!=Write::committed)return {fault,current,false};current={current.sequence+gap,v};state=State::ready;auto actual=current;if(after)after();if(mismatch)actual.values.reply++;return {Write::committed,actual,true};}
};
int main(){int n=0;auto v=[&](bool ok){assert(ok);++n;};Values def{},next{12,8,5,2};v(def.valid()&&next.valid());v(!Values{181,0,0,5}.valid()&&!Values{0,0,0,1}.valid());
 auto packed=pack({9,next});v(packed&&parse(*packed,9)==Snapshot{9,next}&&!parse(*packed,8));(*packed)[0]=0;v(!parse(*packed,9));
 Scope scope{1,2,3,4,5};AppearancePlan ap;ap.revision=scope.settings_revision;ap.current_digest[0]=1;ap.next_digest[0]=2;auto no=ap;no.next_digest=no.current_digest;
 int pre=0,writes=0;bool owner=true;DomainStatus status=DomainStatus::committed;bool mismatch=false;
 AppearancePort port{[&](auto const&){++pre;return true;},[&](auto const& p){++writes;auto d=p.next_digest;if(mismatch)d[0]++;return AppearanceReceipt{status,d,true};}};
 auto exact=[&](Scope const& x){return owner&&x==scope;};Fake store;Transaction t(store,port);
 auto wrong=ap;wrong.revision++;auto r=t.save(scope,exact,wrong,store.current,next,true);v(r.result==Result::refused&&writes==0&&store.writes==0);r=t.save(scope,exact,no,store.current,def,true);v(r.result==Result::no_change&&writes==0&&store.writes==0);
 r=t.save(scope,exact,no,store.current,next,true);v(r.result==Result::saved&&!r.appearance_saved&&r.timing_saved&&writes==0&&store.current.values==next);
 r=t.save(scope,exact,ap,store.current,next,true);v(r.result==Result::saved&&r.appearance_saved&&!r.timing_saved&&writes==1&&store.writes==1);
 store.state=State::full;r=t.save(scope,exact,ap,store.current,def,true);v(r.result==Result::refused&&writes==1&&store.writes==1);store.state=State::ready;
 store.fault=Write::refused;r=t.save(scope,exact,ap,store.current,def,true);v(r.result==Result::appearance_saved_timing_refused&&r.appearance_saved&&!r.timing_saved&&writes==2&&store.writes==2&&!t.blocked());
 store.fault=Write::uncertain;r=t.save(scope,exact,ap,store.current,def,true);v(r.result==Result::appearance_saved_timing_uncertain&&r.appearance_saved&&!r.timing_saved&&t.blocked());auto w=writes;r=t.save(scope,exact,ap,store.current,def,true);v(r.result==Result::refused&&writes==w);
 Fake second;Transaction t2(second,port);status=DomainStatus::uncertain;r=t2.save(scope,exact,ap,second.current,next,true);v(r.result==Result::appearance_uncertain&&second.writes==0&&t2.blocked());
 status=DomainStatus::committed;Fake third;Transaction t3(third,port);owner=false;r=t3.save(scope,exact,ap,third.current,next,true);v(r.result==Result::refused&&third.writes==0);owner=true;r=t3.save(scope,exact,ap,third.current,next,false);v(r.result==Result::refused&&third.writes==0);
 third.mismatch=true;r=t3.save(scope,exact,no,third.current,next,true);v(r.result==Result::timing_uncertain&&t3.blocked()&&!r.timing_effect);
 Fake fourth;fourth.gap=2;Transaction t4(fourth,port);r=t4.save(scope,exact,no,fourth.current,next,true);v(r.result==Result::timing_uncertain&&t4.blocked()&&!r.timing_effect);Fake fifth;fifth.after=[&](){owner=false;};Transaction t5(fifth,port);r=t5.save(scope,exact,no,fifth.current,next,true);v(r.result==Result::effect_fault&&r.timing_saved&&!r.timing_effect&&t5.blocked());owner=true;std::cout<<"PASS separate timing record/transaction "<<n<<" synthetic checks\n";
}
