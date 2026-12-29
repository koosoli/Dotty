#pragma once
#include "runtime-core.h"
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
namespace dotty_reply {
// Trusted host supplies only already validated coordinator facts. No access to
// account, remote DOM, filesystem, devices, clocks, HWND or renderer actions.
enum class Panel : uint8_t { other,chat,peek,reply,history,coding,none };
inline int abi_panel(Panel p){return p==Panel::chat?1:p==Panel::peek?2:p==Panel::reply?3:0;}
inline bool readable_panel(Panel p){return p==Panel::reply||p==Panel::peek;}
struct Preferences{
 bool showText=true,badge=true,replyBubbles=true,autoPopup=true,showWhileOpen=true,adaptive=true,animations=true;
 int32_t chatTimeout=0,peekTimeout=0,replyTimeout=0;
};
struct Observation{
 uint32_t generation=0;bool trusted=false,latest=false,busy=false,working=false,pendingUser=false;
 std::wstring_view id,text,imageId,cardId,userId;
};
struct OwnerFacts{
 Panel panel=Panel::none;bool officialVisible=false,localDraft=false,modal=false,dictating=false,localVisible=false;
 bool sending=false,calling=false,review=false,attachments=false,trustedSource=true;
};
enum class Change:uint8_t{none,baseline,arrival,stream,media,invalid,scope};
struct Outcome{ Change change=Change::none;bool peek=false;bool joy=false;bool requested=false;bool invalidateMedia=false; };
class ReplyLifecycle {
 uint32_t gen_=0,sequence_=1,unread_=0;uint64_t revision_=1,pendingSince_=0;
 bool baseline_=false,requested_=false,pending_=false,valid_=false,present_=false,exhausted_=false,working_=false;
 std::wstring id_,text_,image_,card_,pendingUser_;
 static bool bounded(Observation const& o) noexcept {
  return o.generation&&o.id.size()<=512&&o.text.size()<=12000&&o.imageId.size()<=512&&o.cardId.size()<=512&&o.userId.size()<=512
   &&(o.id.empty()?o.text.empty()&&o.imageId.empty()&&o.cardId.empty():true)
   &&(o.imageId.empty()||o.imageId==o.id)&&(o.cardId.empty()||o.cardId==o.id);
 }
 void bump_revision(){if(revision_!=UINT64_MAX)++revision_;else exhausted_=true;}
 void expose(bool yes) {if(valid_!=yes){valid_=yes;bump_revision();}}
 void erase_media(){if(!image_.empty()||!card_.empty()){image_.clear();card_.clear();bump_revision();}}
 // Explicitly called on scope loss/change BEFORE new content is published.
 public:
 bool reset_scope(uint32_t generation){
  if(generation==gen_)return false;
  gen_=generation;baseline_=requested_=pending_=valid_=present_=working_=false;unread_=0;pendingSince_=0;
  id_.clear();text_.clear();image_.clear();card_.clear();pendingUser_.clear();bump_revision();return true;
 }
 uint32_t generation()const{return gen_;}
 uint32_t sequence()const{return sequence_;}
 uint64_t revision()const{return revision_;}
 bool fresh()const{return valid_&&!exhausted_;}
 bool has_reply()const{return fresh()&&present_&&!id_.empty();}
 bool waiting()const{return requested_;}
 bool working()const{return working_;}
 bool new_pending()const{return fresh()&&pending_;}
 uint32_t unread()const{return fresh()?unread_:0;}
 std::wstring_view id()const{return has_reply()?std::wstring_view(id_):std::wstring_view{};}
 std::wstring_view text(bool show)const{return has_reply()&&show?std::wstring_view(text_):std::wstring_view{};}
 std::wstring_view image(Panel p,bool show)const{return has_reply()&&show&&readable_panel(p)?std::wstring_view(image_):std::wstring_view{};}
 std::wstring_view card(bool show)const{return has_reply()&&show?std::wstring_view(card_):std::wstring_view{};}
 void read(Panel p,bool explicitRead){
  if(!explicitRead||!(p==Panel::chat||p==Panel::reply||p==Panel::peek||p==Panel::history||p==Panel::coding))return;
  pending_=false;unread_=dotty_unread(unread_,0,1);
 }
 // The host arms only after exact current-generation confirmed/attempted send.
 // Preserve the actual pre-send baseline; no speculative send or retry.
 bool request_reply(Observation const& prior){
  if(exhausted_||prior.generation!=gen_||!prior.trusted||!prior.latest||!bounded(prior))return false;
  id_=prior.id;text_=prior.text;present_=!id_.empty();
  baseline_=true;requested_=true;working_=true;return true;
 }
 Outcome observe(Observation const& o,Preferences p,OwnerFacts owner,uint64_t now){
  const bool changedScope=reset_scope(o.generation);
  if(!p.badge)unread_=0;
  // Lost trust/atLatest=false: suppress output immediately, do not interpret an
  // old row when official history is scrolled. Retain private baseline only
  // for same-generation reconnect; no display, card action or image.
  if(exhausted_||!o.trusted||!o.latest||!bounded(o)){
   bool was=valid_;expose(false);present_=false;erase_media();working_=o.trusted&&(o.busy||o.working||requested_);pendingSince_=0;pendingUser_.clear();
   return {changedScope?Change::scope:Change::invalid,false,false,false,was||changedScope};
  }
  expose(true);present_=!o.id.empty();
  if(o.pendingUser&&!o.userId.empty()){
   if(pendingUser_!=o.userId){pendingUser_=o.userId;pendingSince_=now;}
  }else{pendingUser_.clear();pendingSince_=0;}
  working_=o.busy||o.working||requested_||(!pendingUser_.empty()&&now>=pendingSince_&&now-pendingSince_<600000);
  const bool mediaChanged=image_!=o.imageId||card_!=o.cardId;
  image_=o.imageId;card_=o.cardId;if(mediaChanged)bump_revision();
  if(!baseline_){
   baseline_=true;id_=o.id;text_=o.text;bump_revision();
   return {Change::baseline,false,false,false,mediaChanged||changedScope};
  }
  if(o.id.empty())return {mediaChanged?Change::media:Change::none,false,false,false,mediaChanged};
  const bool arrival=id_!=o.id||(requested_&&text_!=o.text);
  const bool stream=!arrival&&text_!=o.text;
  if(arrival){
   if(sequence_==UINT32_MAX){exhausted_=true;expose(false);erase_media();return {Change::invalid,false,false,false,true};}
   id_=o.id;text_=o.text;++sequence_;bump_revision();
   const bool wasRequested=requested_;pending_=true;
   if(p.badge&&!owner.officialVisible)unread_=dotty_unread(unread_,1,0);
   requested_=false;working_=o.busy||o.working||(!pendingUser_.empty()&&now>=pendingSince_&&now-pendingSince_<600000);
   const bool policy=dotty_show_reply(p.replyBubbles,owner.officialVisible,p.showWhileOpen||wasRequested,1)!=0;
   // Old showBubble opens unsolicited peek only when policy and autoPopup or
   // requested, never while local draft/modal/dictation holds chat. Additional
   // trusted native review/call/sending blockers fail closed.
   const bool safe=!owner.modal&&!owner.dictating&&!owner.sending&&!owner.calling&&!owner.review&&!owner.attachments&&!owner.localDraft;
   const bool peek=policy&&(p.autoPopup||wasRequested)&&safe&&(owner.panel==Panel::none||owner.panel==Panel::chat);
   return {Change::arrival,peek,p.animations&&owner.localVisible,wasRequested,true};
  }
  if(stream){text_=o.text;bump_revision();return {Change::stream,false,false,false,mediaChanged};}
  return {mediaChanged?Change::media:Change::none,false,false,false,mediaChanged};
 }
};
// History authorization is scope-local and must be cleared on any panel/generation
// transition or trust loss. Rows remain in host data, not this policy.
struct HistoryStamp{uint32_t generation=0;uint64_t panelEpoch=0;uint64_t request=0;friend bool operator==(HistoryStamp const&,HistoryStamp const&)=default;};
class HistoryScope{
 uint32_t generation_=0;uint64_t epoch_=1;Panel panel_=Panel::none;
 bool authorized_=false, trusted_=false;std::optional<HistoryStamp> pending_;
 public:
 bool transition(uint32_t generation,Panel panel,bool trusted){
   bool invalid=trusted_!=trusted||generation_!=generation||panel_!=panel;trusted_=trusted;
   if(invalid){generation_=generation;panel_=panel;authorized_=false;pending_.reset();if(epoch_!=UINT64_MAX)++epoch_;}
   return invalid;
 }
 std::optional<HistoryStamp> approve(uint32_t generation,uint64_t request,bool trusted){
   if(!trusted||!trusted_||generation!=generation_||!request||epoch_==UINT64_MAX||pending_)return{};
   pending_=HistoryStamp{generation_,epoch_,request};return pending_;
 }
 bool accept_open(HistoryStamp stamp,bool trusted){
   if(!trusted||!pending_||*pending_!=stamp||stamp.generation!=generation_||stamp.panelEpoch!=epoch_)return false;
   pending_.reset();panel_=Panel::history;authorized_=true;if(epoch_!=UINT64_MAX)++epoch_;return true;
 }
 std::optional<HistoryStamp> refresh(uint64_t request,bool trusted){
   if(!trusted||!authorized_||panel_!=Panel::history||!request||pending_||epoch_==UINT64_MAX)return{};
   pending_=HistoryStamp{generation_,epoch_,request};return pending_;
 }
 bool accept_refresh(HistoryStamp stamp,bool trusted){
   if(!trusted||!authorized_||panel_!=Panel::history||!pending_||*pending_!=stamp)return false;
   pending_.reset();return true;
 }
 void cancel(){pending_.reset();}
 bool visible(uint32_t generation,Panel panel,bool trusted)const{return trusted&&authorized_&&generation_==generation&&panel_==Panel::history&&panel==Panel::history;}
};
}

