#pragma once
#include <cstdint>
#include <limits>
namespace dotty_google_reset {
// No URI/DOM/credential input. One recovery attempt per explicit visible
// setup controller+epoch after a definitive owned Google denial.
struct Scope{uint64_t controller{},setup{};bool operator==(Scope const&)const=default;};
enum class Origin:uint8_t{main,popup};
enum class Stage:uint8_t{idle,waitCancel,ready,issued,restored,rejected};
struct Facts{Scope scope{};bool visibleAuth{},disconnected{},noProtectedWork{},knownLoginSource{},mainNavIdle{},popupRetired{};};
class Gate{
 Scope scope_{};uint64_t navigation_{},deadline_{},resetNavigation_{};Stage stage_=Stage::idle;bool attempted_{};
 static bool scoped(Facts f){return f.scope.controller&&f.scope.setup&&f.visibleAuth&&f.disconnected&&f.noProtectedWork&&f.knownLoginSource;}
 bool alive(Facts f,uint64_t now)const{return scoped(f)&&f.scope==scope_&&now<=deadline_;}
public:
 void clear(){scope_={};navigation_=deadline_=resetNavigation_=0;stage_=Stage::idle;attempted_=false;}
 Stage stage()const{return stage_;}
 bool arm(Facts f,Origin origin,uint64_t navigation,uint64_t now){if(!scoped(f)||now>UINT64_MAX-5000||stage_!=Stage::idle||((origin==Origin::main)!=bool(navigation)))return false;scope_=f.scope;navigation_=navigation;deadline_=now+5000;stage_=origin==Origin::main?Stage::waitCancel:Stage::ready;return true;}
 bool completeMain(Scope s,uint64_t navigation,bool definitiveCanceled,uint64_t now){if(stage_!=Stage::waitCancel||s!=scope_||navigation!=navigation_||!navigation||now>deadline_)return false;stage_=definitiveCanceled?Stage::ready:Stage::rejected;return definitiveCanceled;}
 // Called before accepting any new top-level navigation, not on rejected
 // same-id redirects. Invalidate queued work on superseding navigation.
 void superseded(Scope s,uint64_t navigation){if(s!=scope_)return;if((stage_==Stage::waitCancel||stage_==Stage::ready)&&navigation!=navigation_)stage_=Stage::rejected;}
 bool take(Facts f,uint64_t now){if(stage_!=Stage::ready)return false;if(!alive(f,now)){stage_=Stage::rejected;return false;}if(!f.mainNavIdle||!f.popupRetired)return false;stage_=Stage::issued;attempted_=true;return true;}
 // Preserve existing warning for the single fixed reset navigation only.
 // No arbitrary URL accepted by this helper: caller compares exact constant.
 bool preserveResetStart(Scope s,uint64_t id,bool exactFixedLogin,bool knownLoginDestination,uint64_t now){if(stage_!=Stage::issued||s!=scope_||!id||now>deadline_)return false;if(!resetNavigation_){if(!exactFixedLogin){stage_=Stage::rejected;return false;}resetNavigation_=id;return true;}if(id==resetNavigation_&&knownLoginDestination)return true;stage_=Stage::rejected;return false;}
 bool completeReset(Scope s,uint64_t id,bool succeededAndKnownLogin){if(stage_!=Stage::issued||s!=scope_||!id||id!=resetNavigation_)return false;stage_=succeededAndKnownLogin?Stage::restored:Stage::rejected;return succeededAndKnownLogin;}
 void immediateFailure(Scope s){if(s==scope_&&stage_==Stage::issued)stage_=Stage::rejected;}
 bool attempted(Scope s)const{return s==scope_&&attempted_;}
 bool restored(Scope s)const{return s==scope_&&stage_==Stage::restored;}
 void expire(Facts f,uint64_t now){if((stage_==Stage::waitCancel||stage_==Stage::ready)&&!alive(f,now))stage_=Stage::rejected;}
};
}