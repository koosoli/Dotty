#pragma once
#include <cstdint>
#include <optional>
namespace dotty_retirement{
// Only authorizes graceful local renderer retirement. Never sends input or
// touches official transport/profile. A missing fact is false.
struct Identity{uint64_t session{},localGeneration{},remoteGeneration{},panelGeneration{},sequence{},revision{},settings{};bool operator==(const Identity&)const=default;};
struct Scope{Identity id{};uint64_t owner{},layout{};bool operator==(const Scope&)const=default;};
struct Source{uint32_t request{};uint32_t sequence{};uint64_t revision{};bool clean{};};
struct Facts{Scope scope{};bool exactNativeKey{},noWork{},sourceQuiescent{},noEditableVisit{},exclusiveOwner{};};
enum class Stage:uint8_t{idle,visibleProbe,hiddenGrace,hiddenProbe,complete};
class Lease{
 Stage stage_=Stage::idle;Scope scope_{};uint32_t request_{};uint64_t due_{},deadline_{},began_{};bool visibleProved_{};
 static bool good(Facts f){return f.scope.id.session&&f.scope.id.localGeneration&&f.scope.owner&&f.scope.layout&&f.exactNativeKey&&f.noWork&&f.sourceQuiescent&&f.noEditableVisit&&f.exclusiveOwner;}
 bool exact(Facts f,uint64_t now)const{return good(f)&&now>=began_&&now<=deadline_&&f.scope==scope_;}
 static bool applied(Facts f,Source s){return s.clean&&s.sequence==f.scope.id.sequence&&s.revision==f.scope.id.revision;}
public:
 Stage stage()const noexcept{return stage_;}bool active()const noexcept{return stage_!=Stage::idle&&stage_!=Stage::complete;}
 void clear()noexcept{stage_=Stage::idle;scope_={};request_=0;due_=deadline_=began_=0;visibleProved_=false;}
 bool begin(Facts f,uint64_t now){if(active()||!good(f)||now>UINT64_MAX-5000)return false;scope_=f.scope;began_=now;visibleProved_=false;deadline_=now+5000;stage_=Stage::visibleProbe;return true;}
 bool visible(Facts f,Source s,uint64_t now){if(stage_!=Stage::visibleProbe||visibleProved_||!exact(f,now)||!applied(f,s))return false;request_=s.request;visibleProved_=true;return true;}
 bool transferred(Facts before,Facts after,Source s,uint64_t now){if(stage_!=Stage::visibleProbe||!visibleProved_||!exact(before,now)||!applied(before,s)||s.request!=request_||!good(after)||after.scope.id!=before.scope.id||before.scope.owner==UINT64_MAX||before.scope.layout==UINT64_MAX||after.scope.owner!=before.scope.owner+1||after.scope.layout!=before.scope.layout+1||now>UINT64_MAX-5000)return false;scope_=after.scope;began_=now;due_=now+1500;deadline_=now+5000;stage_=Stage::hiddenGrace;return true;}
 bool probeHidden(Facts f,uint64_t now){if(stage_!=Stage::hiddenGrace||now<due_||!exact(f,now))return false;stage_=Stage::hiddenProbe;return true;}
 bool complete(Facts f,Source s,uint64_t now){if(stage_!=Stage::hiddenProbe||!exact(f,now)||!applied(f,s)||s.request!=request_)return false;stage_=Stage::complete;return true;}
 bool current(Facts f,uint64_t now)const{return active()&&exact(f,now);}
};
}
