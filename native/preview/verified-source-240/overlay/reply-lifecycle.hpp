#pragma once
#include "runtime-core.h"
#include <cstdint>
#include <array>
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
 // A failed safe read may leave last verified authority cached, but may
 // not claim continuously observed remote work. This is presentation only.
 bool remoteWorkUnknown=false;
};
enum class Change:uint8_t{none,baseline,arrival,stream,media,invalid,scope};
struct Outcome{ Change change=Change::none;bool peek=false;bool joy=false;bool requested=false;bool invalidateMedia=false; };
class ReplyLifecycle {
 std::array<uint64_t,6>s_{0,1,0,1,0,0};
 std::wstring id_,text_,image_,card_,pendingUser_;
 static constexpr uint32_t Bad=2147483648u;
 bool flag(uint64_t mask)const{return (s_[5]&mask)!=0;}
 static bool bounded(Observation const& o)noexcept{
  return o.generation&&o.id.size()<=512&&o.text.size()<=12000&&o.imageId.size()<=512&&o.cardId.size()<=512&&o.userId.size()<=512&&
   (o.id.empty()?o.text.empty()&&o.imageId.empty()&&o.cardId.empty():true)&&(o.imageId.empty()||o.imageId==o.id)&&(o.cardId.empty()||o.cardId==o.id);
 }
 uint64_t facts(Observation const& o)const{
  return uint64_t(o.trusted)|uint64_t(o.latest)<<1|uint64_t(bounded(o))<<2|uint64_t(o.busy)<<3|uint64_t(o.working)<<4|
   uint64_t(o.pendingUser)<<5|uint64_t(!o.userId.empty())<<6|uint64_t(!o.id.empty())<<7|uint64_t(id_==o.id)<<8|uint64_t(text_==o.text)<<9|
   uint64_t(image_==o.imageId&&card_==o.cardId)<<10|uint64_t(!image_.empty()||!card_.empty())<<11|uint64_t(pendingUser_==o.userId)<<12|
   uint64_t(!o.imageId.empty()||!o.cardId.empty())<<13;
 }
 static uint32_t pref_bits(Preferences p){return uint32_t(p.badge)|uint32_t(p.replyBubbles)<<1|uint32_t(p.autoPopup)<<2|uint32_t(p.showWhileOpen)<<3|uint32_t(p.animations)<<4;}
 static uint32_t owner_bits(OwnerFacts f){return uint32_t(f.officialVisible)|uint32_t(f.localDraft)<<1|uint32_t(f.modal)<<2|uint32_t(f.dictating)<<3|uint32_t(f.localVisible)<<4|uint32_t(f.sending)<<5|uint32_t(f.calling)<<6|uint32_t(f.review)<<7|uint32_t(f.attachments)<<8;}
 void strings(uint32_t out,Observation const& o={}){
  if(out==Bad){s_[5]=32ull;s_[2]=s_[4]=0;id_.clear();text_.clear();image_.clear();card_.clear();pendingUser_.clear();return;}
  if(out&128){id_.clear();text_.clear();image_.clear();card_.clear();pendingUser_.clear();}
  if(out&256){id_=o.id;text_=o.text;}
  if(out&512){image_=o.imageId;card_=o.cardId;}
  if(out&1024){image_.clear();card_.clear();}
  if(out&2048)pendingUser_=o.userId;
  if(out&4096)pendingUser_.clear();
 }
 uint32_t call(uint32_t event,uint64_t gen,uint64_t obs,uint32_t p,uint32_t owner,Panel panel,uint64_t now){
  return dotty_receive_reduce(s_.data(),s_.size(),event,gen,obs,p,owner,uint32_t(panel),now);
 }
public:
 bool reset_scope(uint32_t gen){auto o=call(0,gen,0,0,0,Panel::other,0);strings(o);return (o&7)==6;}
 uint32_t generation()const{return uint32_t(s_[0]);}
 uint32_t sequence()const{return uint32_t(s_[1]);}
 uint64_t revision()const{return s_[3];}
 bool fresh()const{return flag(8)&&!flag(32);}
 bool has_reply()const{return fresh()&&flag(16)&&!id_.empty();}
 bool waiting()const{return flag(2);}
 bool working()const{return flag(64);}
 bool new_pending()const{return fresh()&&flag(4);}
 uint32_t unread()const{return fresh()?uint32_t(s_[2]):0;}
 std::wstring_view id()const{return has_reply()?std::wstring_view(id_):std::wstring_view{};}
 std::wstring_view text(bool show)const{return has_reply()&&show?std::wstring_view(text_):std::wstring_view{};}
 std::wstring_view image(Panel p,bool show)const{return has_reply()&&show&&readable_panel(p)?std::wstring_view(image_):std::wstring_view{};}
 std::wstring_view card(bool show)const{return has_reply()&&show?std::wstring_view(card_):std::wstring_view{};}
 void read(Panel p,bool explicitRead){auto o=call(1,s_[0],explicitRead?16384:0,0,0,p,0);strings(o);}
 bool request_reply(Observation const& o){auto v=call(2,o.generation,facts(o),0,0,Panel::other,0);strings(v,o);return v!=Bad&&(v&8192)!=0;}
 Outcome observe(Observation const& o,Preferences p,OwnerFacts owner,uint64_t now){
  auto v=call(3,o.generation,facts(o),pref_bits(p),owner_bits(owner),owner.panel,now);strings(v,o);
  if(v==Bad)return {Change::invalid,false,false,false,true};
  return {Change(v&7),bool(v&8),bool(v&16),bool(v&32),bool(v&64)};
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

