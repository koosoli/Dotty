#pragma once
#include <cstdint>
#include <optional>
namespace dotty_lazy_native{
// Only a presentation lease. Never grants local input, remote action or focus.
struct Scope{uint64_t owner{},session{},generation{},panelGeneration{},sequence{},revision{},settings{},visual{}; bool operator==(const Scope&)const=default;};
struct Facts{Scope scope{};bool pendingOwner{},visualOnly{},exactKey{},unblocked{};};
class Lease{
 std::optional<Scope> scope_;uint64_t deadline_{};
public:
 bool active()const noexcept{return scope_.has_value();}
 void clear()noexcept{scope_.reset();deadline_=0;}
 bool arm(Scope s,bool exactColdPlan,uint64_t now)noexcept{
  if(active()||!exactColdPlan||!s.owner||!s.session||!s.visual||now>UINT64_MAX-30000)return false;
  scope_=s;deadline_=now+30000;return true;
 }
 bool matches(Scope s,uint64_t now)const noexcept{return scope_&&now<=deadline_&&s==*scope_;}
 bool current(Facts f,uint64_t now)const noexcept{return matches(f.scope,now)&&f.pendingOwner&&f.visualOnly&&f.exactKey&&f.unblocked;}
 bool release(Facts f,uint64_t now,bool exactSourceLayout)noexcept{if(!exactSourceLayout||!current(f,now))return false;clear();return true;}
};
}
