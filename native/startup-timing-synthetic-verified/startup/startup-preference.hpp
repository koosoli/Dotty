#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <optional>
#include <thread>
#include <utility>
namespace dotty_startup_preference {
// This is an owner-side policy only. The platform port owns the fixed per-user
// OS registration location, exact native installed executable path, and the
// ONLY command shape (ordinary --preview, no hidden resume/sign-in argument).
// Never accept renderer paths, command strings, registry keys, launch actions.
using Id=std::array<uint8_t,24>;using Digest=std::array<uint8_t,32>;
template<class A>bool nonzero(A const& a){return std::any_of(a.begin(),a.end(),[](auto n){return n!=0;});}
struct Target{Id identity{};Digest content{};bool operator==(Target const&)const=default;bool valid()const{return nonzero(identity)&&nonzero(content);}};
struct Entry{Id identity{};Digest content{};Target target{};bool ordinary_preview_only=false;bool operator==(Entry const&)const=default;bool valid()const{return nonzero(identity)&&nonzero(content)&&target.valid()&&ordinary_preview_only;}};
enum class Kind{unavailable,absent,owned_exact,conflict};
enum class OsPermission{unknown,enabled,disabled_by_user,disabled_by_policy};
struct Observation{Kind kind=Kind::unavailable;std::optional<Entry> entry;Target target{};uint64_t generation=0;OsPermission os=OsPermission::unknown;bool operator==(Observation const&)const=default;
 bool valid()const{return generation&&target.valid()&&(kind==Kind::absent?!entry:kind==Kind::owned_exact?entry&&entry->valid()&&entry->target==target:false);}};
enum class Receipt{known,refused,uncertain};
struct Change{Receipt receipt=Receipt::refused;Observation readback;};
class Port{public:virtual ~Port()=default;virtual Observation observe()=0;virtual Change create_exclusive(Observation const& frozen_absent)=0;virtual Change remove_exact(Observation const& frozen_owned)=0;};
struct OwnerScope{uint64_t owner{},revision{};bool localVisible{},trustedManualGesture{},sameInstalledTarget{};bool valid()const{return owner&&revision&&localVisible&&trustedManualGesture&&sameInstalledTarget;}};
enum class Outcome{unavailable,stale,conflict,blocked_by_os,unchanged,saved,refused,uncertain};
struct Result{Outcome outcome=Outcome::unavailable;Observation actual;};
class Policy{
 Port& port_;std::thread::id thread_=std::this_thread::get_id();uint64_t owner_;bool uncertain_=false;
 bool owner(uint64_t a)const{return a==owner_&&a&&std::this_thread::get_id()==thread_;}
 Result stop(Outcome r,Observation actual={}){return {r,std::move(actual)};}
public:
 Policy(Port& p,uint64_t owner):port_(p),owner_(owner){}
 Observation inspect(uint64_t owner_id){if(!owner(owner_id)||uncertain_)return{};try{return port_.observe();}catch(...){return{};}}
 bool uncertain(uint64_t owner_id)const{return owner(owner_id)&&uncertain_;}
 Result apply(OwnerScope const& scope,Observation const& displayed,bool enabled){
  if(!owner(scope.owner)||!scope.valid()||uncertain_)return stop(uncertain_?Outcome::uncertain:Outcome::unavailable);
  try{auto actual=port_.observe();if(actual.kind==Kind::conflict)return stop(Outcome::conflict,actual);if(!actual.valid()||!displayed.valid())return stop(Outcome::unavailable,actual);if(actual!=displayed||scope.revision!=actual.generation)return stop(Outcome::stale,actual);
   if(enabled&&(actual.os==OsPermission::disabled_by_user||actual.os==OsPermission::disabled_by_policy))return stop(Outcome::blocked_by_os,actual);
   if(enabled==(actual.kind==Kind::owned_exact))return stop(Outcome::unchanged,actual);
   Change change;try{change=enabled?port_.create_exclusive(actual):port_.remove_exact(actual);}catch(...){uncertain_=true;return stop(Outcome::uncertain);}
   if(change.receipt==Receipt::uncertain){uncertain_=true;return stop(Outcome::uncertain);}
   if(change.receipt==Receipt::refused)return stop(Outcome::refused,port_.observe());
   Observation confirmed;try{confirmed=port_.observe();}catch(...){uncertain_=true;return stop(Outcome::uncertain);}
   bool exact=confirmed.valid()&&confirmed==change.readback&&confirmed.target==actual.target&&confirmed.generation>actual.generation&&confirmed.kind==(enabled?Kind::owned_exact:Kind::absent);
   if(!exact){uncertain_=true;return stop(Outcome::uncertain);}return stop(Outcome::saved,confirmed);
  }catch(...){return stop(Outcome::unavailable);}
 }
 // New explicit owner/host generation required to reconcile uncertainty;
 // never retry automatically or silently mutate an unrelated startup entry.
};
}
