#include "timing-pointer-transaction.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_timing_pointer;
struct Fake :Store{
 Read state{State::empty,{0,{}},true};Write write=Write::committed;unsigned reads=0,writes=0;
 Read load_verified()override{++reads;return state;}
 Receipt commit_exact(Snapshot const& old,Values next)override{++writes;if(old!=state.snapshot)return{};if(write!=Write::committed)return{write,{},false};state={State::ready,{old.sequence+1,next},true};return{Write::committed,state.snapshot,true};}
};
int main(){
 unsigned cases=0;
 Scope s{1,2,0,4,5,0,6,true};assert(s.valid());auto fakeFocus=s;fakeFocus.focus=1;assert(!fakeFocus.valid());auto origin=s;origin.pointerSave=false;assert(!origin.valid());++cases;
 Digest a{},b{};a[0]=1;b[0]=2;AppearancePlan changed{a,b,4,false},same{a,a,4,true};Values v{3,4,5,2};
 for(int mode=0;mode<9;++mode){
  Fake f;unsigned pre=0,writes=0,publishes=0;bool owner=true;
  AppearanceStorage port{[&](AppearancePlan const&){++pre;return mode!=4;},[&](AppearancePlan const&){++writes;if(mode==5)owner=false;return AppearanceReceipt{mode==6?Domain::uncertain:Domain::committed,b,true};}};
  Transaction tx(f,port);
  if(mode==2)f.write=Write::refused;if(mode==3)f.write=Write::uncertain;
  auto exact=[&](Scope const& x){return owner&&x==s;};
  auto pub=[&](Scope const&,Publication const& p){++publishes;assert(p.changed());assert((mode==1)==!p.appearance.has_value());assert((mode==2)==!p.timing.has_value());assert(p.clearResize==(mode!=1));assert(f.writes==1);return mode!=7;};
  auto o=tx.save(s,exact,mode==1?same:changed,{0,{}},v,mode!=8,pub);
  if(mode==0||mode==1){assert(o.status==Status::saved&&o.published&&publishes==1&&o.timing_saved);assert(o.appearance_saved==(mode==0));}
  if(mode==2){assert(o.status==Status::partial_refused&&o.appearance_saved&&!o.timing_saved&&o.published&&publishes==1&&!tx.blocked());}
  if(mode==3){assert(o.status==Status::partial_uncertain&&o.appearance_saved&&!o.timing_saved&&!o.published&&publishes==0&&tx.blocked());}
  if(mode==4||mode==8){assert(o.status==Status::refused&&!writes&&!f.writes&&!publishes);}
  if(mode==5){assert(o.status==Status::owner_lost&&o.appearance_saved&&!f.writes&&!publishes&&tx.blocked());}
  if(mode==6){assert(o.status==Status::appearance_uncertain&&!o.appearance_saved&&!f.writes&&!publishes&&tx.blocked());}
  if(mode==7){assert(o.status==Status::effect_fault&&o.appearance_saved&&o.timing_saved&&!o.published&&publishes==1&&tx.blocked());}
  ++cases;
 }
 // Changed appearance with prior volatile resize must not silently write it.
 Fake f;unsigned attempts=0;Transaction tx(f,{[&](auto const&){++attempts;return true;},[&](auto const&){++attempts;return AppearanceReceipt{};}});
 auto p=changed;p.pendingResize=true;auto exact=[&](auto const& x){return x==s;};auto pub=[&](auto const&,auto const&){++attempts;return true;};
 assert(tx.save(s,exact,p,{0,{}},v,true,pub).status==Status::refused&&!attempts&&!f.reads);
 assert(tx.save(s,exact,same,{0,{}},{},true,pub).status==Status::no_change&&!attempts&&!f.reads);++cases;
 std::cout<<"PASS 243 pointer timing transaction "<<cases<<"\n";
}
