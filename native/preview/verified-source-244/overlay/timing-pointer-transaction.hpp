#pragma once
#include "timing-record.hpp"
#include <thread>
#include <functional>
#include <utility>
namespace dotty_timing_pointer {
using namespace dotty_timing;
using Digest=std::array<uint8_t,32>;
struct Scope{
 uint64_t session=0,layout=0,focus=0,settings=0;
 uint32_t localGen=0,remoteGen=0,request=0;
 bool pointerSave=false;
 bool operator==(Scope const&)const=default;
 // 243 manual_scope(click) intentionally has focus=0; remoteGen may be
 // zero when signed out. Both remain frozen exact observed values.
 bool valid()const{return pointerSave&&session&&layout&&!focus&&settings&&localGen&&request;}
};
struct AppearancePlan{
 Digest durable{},next{};uint64_t revision=0;bool pendingResize=false;
 bool changed()const{return durable!=next;}
 bool valid()const{return revision&&std::any_of(durable.begin(),durable.end(),[](auto n){return n!=0;})&&std::any_of(next.begin(),next.end(),[](auto n){return n!=0;});}
};
enum class Domain{unchanged,committed,refused,uncertain};
struct AppearanceReceipt{Domain state=Domain::refused;Digest actual{};bool exact=false;};
struct AppearanceStorage{
 // Both callbacks are storage only: no PanelState, host revision, timer,
 // resize, shortcut registration, native/UI publication or retention grant.
 std::function<bool(AppearancePlan const&)> preflight;
 std::function<AppearanceReceipt(AppearancePlan const&)> commit;
};
enum class Status{no_change,saved,refused,appearance_uncertain,timing_uncertain,partial_refused,partial_uncertain,owner_lost,effect_fault};
struct Publication{
 std::optional<Digest> appearance;
 std::optional<Snapshot> timing;
 bool clearResize=false;
 bool changed()const{return appearance.has_value()||timing.has_value();}
};
struct Outcome{Status status=Status::refused;bool appearance_saved=false,timing_saved=false,published=false;};
class Transaction{
 Store& timing_;AppearanceStorage ap_;std::thread::id thread_=std::this_thread::get_id();bool blocked_=false;
 public:
 Transaction(Store& t,AppearanceStorage a):timing_(t),ap_(std::move(a)){}
 bool blocked()const{return blocked_;}
 // Calls exact owner closure before and after each storage phase. The
 // consumed native pointer admission must be retained by the trusted host;
 // a renderer request itself cannot authorize this pure coordinator.
 Outcome save(Scope scope,std::function<bool(Scope const&)> exact_owner,AppearancePlan appearance,Snapshot expected,Values next,bool consumed_native_pointer,std::function<bool(Scope const&,Publication const&)> publish_once){
  Outcome o;Publication effects;
  if(std::this_thread::get_id()!=thread_||blocked_||!consumed_native_pointer||!scope.valid()||!appearance.valid()||appearance.revision!=scope.settings||!next.valid()||!expected.values.valid()||!exact_owner||!publish_once)return o;
  bool ap=appearance.changed(),tm=next!=expected.values;
  try{
   if(!exact_owner(scope))return o;
   if(!ap&&!tm){o.status=Status::no_change;return o;}
   // Pending volatile resize and reviewed durable-vs-visible mismatch must
   // be reconciled in a separate existing debounce or inline review.
   if(ap&&appearance.pendingResize)return o;
   if(ap&&(!ap_.preflight||!ap_.commit||!ap_.preflight(appearance)))return o;
   if(tm){auto r=timing_.load_verified();if(!r.verified||r.snapshot!=expected||(r.state!=State::empty&&r.state!=State::ready))return o;}
   if(!exact_owner(scope))return o;
   if(ap){
    AppearanceReceipt receipt;try{receipt=ap_.commit(appearance);}catch(...){blocked_=true;o.status=Status::appearance_uncertain;return o;}
    if(receipt.state==Domain::uncertain||(receipt.state==Domain::committed&&(!receipt.exact||receipt.actual!=appearance.next))){blocked_=true;o.status=Status::appearance_uncertain;return o;}
    if(receipt.state!=Domain::committed)return o;
    o.appearance_saved=true;effects.appearance=receipt.actual;effects.clearResize=true;
   }
   if(!exact_owner(scope)){blocked_=true;o.status=Status::owner_lost;return o;}
   if(tm){
    Receipt receipt;try{receipt=timing_.commit_exact(expected,next);}catch(...){receipt.result=Write::uncertain;}
    if(receipt.result==Write::uncertain||(receipt.result==Write::committed&&(!receipt.exact||receipt.snapshot.values!=next||expected.sequence==UINT64_MAX||receipt.snapshot.sequence!=expected.sequence+1))){
     // Known appearance may be durably committed but uncertain mixed save
     // suppresses all runtime effects; explicit reopen/readback required.
     blocked_=true;o.status=ap?Status::partial_uncertain:Status::timing_uncertain;return o;
    }
    if(receipt.result!=Write::committed){o.status=ap?Status::partial_refused:Status::refused;}
    else{o.timing_saved=true;effects.timing=receipt.snapshot;o.status=Status::saved;}
   }else o.status=Status::saved;
   if(!exact_owner(scope)){blocked_=true;o.status=Status::owner_lost;return o;}
   if(effects.changed()){
    // Single publication point, no callback before both domains settle.
    // Adapter stages all potentially fallible allocations then applies once;
    // a failed/throwing effect callback is uncertain, not rolled back.
    if(!publish_once(scope,effects)){blocked_=true;o.status=Status::effect_fault;return o;}o.published=true;
   }
   return o;
  }catch(...){if(o.appearance_saved||o.timing_saved){blocked_=true;o.status=Status::effect_fault;}return o;}
 }
};
}
