#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
namespace dotty_receive {
constexpr uint64_t due_after(uint64_t now,uint64_t delta){return now>UINT64_MAX-delta?UINT64_MAX:now+delta;}
constexpr uint32_t poll_ms(bool working,int32_t seconds,bool failed=false,bool hiddenLatestPending=false){
 if(failed)return 5000;if(hiddenLatestPending)return 750;if(working)return 1000;
 return uint32_t(seconds<2?2:seconds>5?5:seconds)*1000;
}
// A settled collapsed local original-source owner is just as safe as
// the native atlas owner for this read-only observer. No focus or new DOM
// scope, never an open panel, interaction, draft or active owner mutation.
struct ObserverOwnerFacts {
 bool nativePresented=false,localPresented=false,collapsed=false,settled=false;
 bool pointerBusy=false,draft=false,modal=false,attachments=false,dictating=false,calling=false,working=false;
 bool trustedSource=false,connected=false,review=true;
};
constexpr bool observer_owner_idle(ObserverOwnerFacts f){
 return f.trustedSource&&f.connected&&!f.review&&(f.nativePresented!=f.localPresented)&&f.collapsed&&f.settled&&!f.pointerBusy&&!f.draft&&!f.modal&&!f.attachments&&!f.dictating&&!f.calling&&!f.working;
}
// Context IDs and frame IDs are bounded internal routing identifiers, never
// exported in diagnostics. Duplicate/overflow state has no proof.
class ContextProof {
 struct Entry{uint32_t id=0;std::wstring frame;};
 std::array<Entry,64> entries_{};std::wstring root_;bool invalid_=false;
 static bool frame_ok(std::wstring_view f){return !f.empty()&&f.size()<=128&&std::all_of(f.begin(),f.end(),[](wchar_t c){return c>=L'!'&&c<=L'~';});}
 public:
 void reset(){entries_={};root_.clear();invalid_=false;}
 bool add(uint32_t id,std::wstring_view frame){
  if(invalid_||!id||!frame_ok(frame))return false;
  for(auto& e:entries_)if(e.id==id){if(e.frame==frame)return true;invalid_=true;return false;}
  for(auto& e:entries_)if(!e.id){e.id=id;e.frame=frame;return true;}
  invalid_=true;return false;
 }
 void remove(uint32_t id){for(auto& e:entries_)if(e.id==id){e={};return;}}
 bool root(std::wstring_view f){if(invalid_||!frame_ok(f)||(!root_.empty()&&root_!=f)){invalid_=true;return false;}root_=f;return true;}
 bool ambiguous()const{if(invalid_)return true;if(root_.empty())return false;unsigned matches=0;for(auto const& e:entries_)if(e.id&&e.frame==root_&&++matches>1)return true;return false;}
 std::optional<uint32_t> context()const{
  if(invalid_||root_.empty())return{};uint32_t result=0;
  for(auto const& e:entries_)if(e.id&&e.frame==root_){if(result)return{};result=e.id;}
  return result?std::optional<uint32_t>(result):std::nullopt;
 }
};
class ReadClock {
 uint64_t last_attempt_=0,failure_floor_=0;bool pending_=false;
 uint64_t earlier(uint64_t now,uint64_t current)const{
  auto target=std::max({due_after(now,200),due_after(last_attempt_,1000),failure_floor_});
  return current?std::min(current,target):target;
 }
 public:
 void reset(){last_attempt_=failure_floor_=0;pending_=false;}
 uint64_t hint(uint64_t now,uint64_t current,bool readActive){
  if(now<failure_floor_)return current;
  pending_=true;return readActive?current:earlier(now,current);
 }
 void begin(uint64_t now){last_attempt_=now;pending_=false;}
 uint64_t finish(uint64_t now,uint32_t interval,bool failed){
  if(failed){failure_floor_=due_after(now,5000);pending_=false;return failure_floor_;}
  failure_floor_=0;auto regular=due_after(now,interval);
  auto due=pending_?earlier(now,regular):regular;pending_=false;return due;
 }
};
enum class Reason:uint8_t {unbound,waiting,read_failed,not_latest,connected_latest,connected_not_ready,disconnected};
enum class ObserveReason:uint8_t {disabled,starting,context_missing,context_ambiguous,frame_verified,install_pending,installed,backoff};
constexpr void count(uint32_t& v){if(v!=UINT32_MAX)++v;}
struct Diagnostics {
 Reason reason=Reason::unbound;ObserveReason observer=ObserveReason::disabled;
 uint32_t generation=0,sequence=0,unread=0,status_attempts=0,status_success=0,status_failed=0,observer_accepted=0,observer_rejected=0;
 uint64_t last_success=0;
 bool connected=false,ready=false,latest_known=false,latest=false;
 void scope(uint32_t g){generation=g;sequence=unread=0;connected=ready=latest_known=latest=false;last_success=0;reason=Reason::unbound;observer=ObserveReason::disabled;}
 void started(){count(status_attempts);reason=Reason::waiting;}
 void failed(){count(status_failed);reason=Reason::read_failed;ready=false;latest_known=false;latest=false;}
 void observed(uint64_t now,bool connected_,bool ready_,bool latest_,uint32_t sequence_,uint32_t unread_){
  count(status_success);last_success=now;connected=connected_;ready=ready_;latest_known=connected_;latest=connected_&&latest_;sequence=sequence_;unread=unread_;
  reason=!connected?Reason::disconnected:!latest?Reason::not_latest:!ready?Reason::connected_not_ready:Reason::connected_latest;
 }
 uint32_t age(uint64_t now)const{return !last_success||now<last_success||now-last_success>UINT32_MAX?UINT32_MAX:uint32_t(now-last_success);}
};
}
