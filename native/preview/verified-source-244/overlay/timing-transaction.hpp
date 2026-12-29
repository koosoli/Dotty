#pragma once
#include "timing-record.hpp"
#include <thread>
#include <functional>
#include <utility>
namespace dotty_timing {
using Digest=std::array<uint8_t,32>;
struct Scope{
 uint64_t native_session=0,layout=0,focus=0,settings_revision=0;
 uint32_t local_generation=0;bool operator==(Scope const&)const=default;
 bool valid()const{return native_session&&layout&&focus&&settings_revision&&local_generation;}
};
struct AppearancePlan{
 Digest current_digest{},next_digest{};uint64_t revision=0;bool changed()const{return current_digest!=next_digest;}
 bool valid()const{return revision&&std::any_of(current_digest.begin(),current_digest.end(),[](auto n){return n!=0;})&&std::any_of(next_digest.begin(),next_digest.end(),[](auto n){return n!=0;});}
};
enum class DomainStatus{unchanged,committed,refused,uncertain};
struct AppearanceReceipt{DomainStatus status=DomainStatus::refused;Digest actual{};bool exact=false;};
struct AppearancePort{
 std::function<bool(AppearancePlan const&)> preflight;
 std::function<AppearanceReceipt(AppearancePlan const&)> commit;
};
enum class Result{no_change,saved,refused,appearance_uncertain,timing_uncertain,appearance_saved_timing_refused,appearance_saved_timing_uncertain,effect_fault};
struct Outcome{Result result=Result::refused;bool appearance_saved=false,timing_saved=false;std::optional<Snapshot> timing_effect;};
class Transaction{
 Store& timing_;AppearancePort appearance_;std::thread::id thread_=std::this_thread::get_id();bool blocked_=false;
 public:
 Transaction(Store& t,AppearancePort a):timing_(t),appearance_(std::move(a)){}
 bool blocked()const{return blocked_;}
 // Pure coordinator; caller already captured actual visible native owner
 // form and exact reviewed raw values. No renderer may call this directly.
 Outcome save(Scope scope,std::function<bool(Scope const&)> exact_owner,AppearancePlan appearance,Snapshot expected_timing,Values next_timing,bool native_manual_save){
  Outcome o;if(std::this_thread::get_id()!=thread_||blocked_||!native_manual_save||!scope.valid()||!appearance.valid()||appearance.revision!=scope.settings_revision||!next_timing.valid()||!expected_timing.values.valid())return o;
  bool ap=appearance.changed(),tm=next_timing!=expected_timing.values;
  try{
   if(!exact_owner||!exact_owner(scope))return o;
   if(!ap&&!tm){o.result=Result::no_change;return o;}
   // Changed domains only; no-op does not require the other store. Preflight
   // both changed domains before any commit; no transparent session fallback.
   if(ap&&(!appearance_.preflight||!appearance_.commit||!appearance_.preflight(appearance)))return o;
   if(tm){auto r=timing_.load_verified();if(!r.verified||r.snapshot!=expected_timing||(r.state!=State::empty&&r.state!=State::ready))return o;}
   if(!exact_owner(scope))return o;
   if(ap){AppearanceReceipt r;try{r=appearance_.commit(appearance);}catch(...){blocked_=true;o.result=Result::appearance_uncertain;return o;}
    if(r.status==DomainStatus::uncertain||(r.status==DomainStatus::committed&&(!r.exact||r.actual!=appearance.next_digest))){blocked_=true;o.result=Result::appearance_uncertain;return o;}
    if(r.status!=DomainStatus::committed)return o;
    o.appearance_saved=true;
   }
   if(!exact_owner(scope)){blocked_=true;o.timing_effect.reset();o.result=Result::effect_fault;return o;}
   if(tm){Receipt r;try{r=timing_.commit_exact(expected_timing,next_timing);}catch(...){blocked_=true;o.result=ap?Result::appearance_saved_timing_uncertain:Result::timing_uncertain;return o;}
    if(r.result==Write::uncertain||(r.result==Write::committed&&(!r.exact||r.snapshot.values!=next_timing||expected_timing.sequence==UINT64_MAX||r.snapshot.sequence!=expected_timing.sequence+1))){blocked_=true;o.result=ap?Result::appearance_saved_timing_uncertain:Result::timing_uncertain;return o;}
    if(r.result!=Write::committed){o.result=ap?Result::appearance_saved_timing_refused:Result::refused;return o;}
    o.timing_saved=true;o.timing_effect=r.snapshot;
   }
   if(!exact_owner(scope)){blocked_=true;o.timing_effect.reset();o.result=Result::effect_fault;return o;}
   o.result=Result::saved;return o;
  }catch(...){if(o.appearance_saved||o.timing_saved){blocked_=true;o.timing_effect.reset();o.result=Result::effect_fault;}return o;}
 }
};
}
