#pragma once
#include <cstdint>
namespace dotty_main_retirement {
// Host-owned native controller identity only, never persisted or logged.
struct Scope{uint64_t epoch{};uintptr_t owner{};friend bool operator==(Scope const&,Scope const&)=default;};
enum class Stage:uint8_t{idle,waitCreation,closing,verified,detaching,quarantined};
class Gate {
 Scope scope_{};Stage stage_=Stage::idle;
 static bool exact(Scope s){return s.epoch&&s.owner;}
public:
 Stage stage()const noexcept{return stage_;}bool idle()const noexcept{return stage_==Stage::idle;}bool waiting()const noexcept{return stage_==Stage::waitCreation;}bool closing()const noexcept{return stage_==Stage::closing;}bool busy()const noexcept{return closing()||stage_==Stage::detaching;}bool quarantined()const noexcept{return stage_==Stage::quarantined;}
 bool wait_creation(uint64_t epoch)noexcept{if(!epoch||!idle())return false;scope_={epoch,0};stage_=Stage::waitCreation;return true;}
 bool creation_settled(uint64_t epoch)noexcept{if(!waiting()||!epoch||scope_.epoch!=epoch)return false;scope_={};stage_=Stage::idle;return true;}
 bool begin(Scope s)noexcept{if(!idle()||!exact(s))return false;scope_=s;stage_=Stage::closing;return true;}
 bool complete(Scope s,bool close_success)noexcept{if(!closing()||s!=scope_){stage_=Stage::quarantined;return false;}stage_=close_success?Stage::verified:Stage::quarantined;return close_success;}
 bool verified(Scope s)const noexcept{return stage_==Stage::verified&&s==scope_&&exact(s);}
 bool begin_detach(Scope s)noexcept{if(!verified(s))return false;stage_=Stage::detaching;return true;}
 bool release(Scope s)noexcept{if(stage_!=Stage::detaching||s!=scope_||!exact(s))return false;stage_=Stage::idle;scope_={};return true;}
 void fault()noexcept{stage_=Stage::quarantined;}
};
}