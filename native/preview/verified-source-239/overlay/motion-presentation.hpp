#pragma once
#include "runtime-core.h"
#include <cstdint>
#include <algorithm>
#include <cmath>
#include <optional>
#include <string_view>
namespace dotty_preview::motion {
inline constexpr uint64_t SourceToken=17249245195359535899ull,InvalidClock=UINT64_MAX;
enum class HopKind:uint8_t{none,joy,move};
enum class HopOrigin:uint8_t{none,remoteArrival,localLayout};
struct PhysicalRect {int left{},top{},right{},bottom{};unsigned dpi{};};
struct HopOffset {double x{},y{};};
inline std::optional<HopOffset> hopOffset(PhysicalRect before,PhysicalRect after)noexcept{
 // Original e43a28d app/geometry-reference.cjs:12; Electron dealt in
 // logical DIP bounds. Same-monitor physical deltas/expansion converted to
 // DIP; reject cross-DPI alias rather than making an inaccurate offset.
 if(before.dpi!=after.dpi||before.dpi<48||before.dpi>768||before.right<=before.left||before.bottom<=before.top||after.right<=after.left||after.bottom<=after.top)return {};
 const double dip=96.0/before.dpi;
 const double dx=(double(before.right)-after.right)*dip,dy=(double(before.bottom)-after.bottom)*dip;
 if(std::abs(dx)+std::abs(dy)<4.0)return {};
 auto limit=[](double v,double space){return std::max(-std::max(0.0,space),std::min(0.0,v));};
 return HopOffset{limit(dx,((double(after.right)-after.left)-(double(before.right)-before.left))*dip),limit(dy,((double(after.bottom)-after.top)-(double(before.bottom)-before.top))*dip)};
}
enum Mask:uint32_t {Hover=1,Attention=2,Work=4,Call=8,Hop=16,Seeing=32,Speaking=64,SleepFade=128,PoseAnimation=256};
// The authoritative ReplyLifecycle owns new reply recognition, request,
// unread counter, text/media/privacy and read/peek policy. This is only
// owner-presentation state: no parallel reply baseline or counter.
struct AuthoritativeFacts {
 uint32_t generation{},replySequence{},unread{};
 bool trustedOwner{},connected{},busy{},working{},calling{},newReplyPending{},joyArrival{};
 // Only actual current-generation trusted host mutation stamp, never renderer.
 bool sending{};
 // Only the same authoritative arrival may reserve one deferred visual joy.
 bool deferJoy{};
};
struct Frame {
 bool connected{},busy{},calling{},working{},newReplyPending{},hopPending{};
 uint32_t state{},pose{},unread{},mask{};uint64_t epoch{},start{},hopEpoch{};HopKind hopKind{};double hopX{},hopY{};HopOrigin hopOrigin{};bool sending{};
 std::wstring_view activity()const noexcept{return calling?L"idle":working?L"working":sending?L"thinking":L"idle";}
};
class Presentation {
 AuthoritativeFacts facts_{};uint64_t epoch_=1,start_{},hopEpoch_{},lastNow_{},boot_{};uint32_t joySequence_{},previousMask_{};bool clockReady_{},hopPending_{};HopKind hopKind_{};double hopX_{},hopY_{};HopOrigin hopOrigin_{};
 struct DeferredJoy{uint32_t generation{},sequence{};uint64_t hop{},created{};};std::optional<DeferredJoy> deferredJoy_;
 bool clock(uint64_t now)noexcept{
  if(now==InvalidClock||(clockReady_&&now<lastNow_))return false;
  if(!clockReady_){clockReady_=true;start_=boot_=now;}lastNow_=now;return true;
 }
 uint32_t maskCore()const noexcept{
  uint32_t mask=0;if(facts_.newReplyPending||facts_.unread)mask|=Attention;
  if((facts_.busy||facts_.working||facts_.sending)&&!facts_.calling)mask|=Work;
  if(facts_.calling)mask|=Call;if(hopPending_)mask|=Hop;
  // Actual connected idle state2 -> pose4; original pixel CSS breathes
  // indefinitely and its source t0 differs from pose0, so no false native idle.
  if(facts_.connected&&!facts_.busy&&!facts_.sending&&!facts_.calling&&!facts_.unread&&!facts_.newReplyPending)mask|=PoseAnimation;
  return mask;
 }
 void phase(uint64_t now,bool force=false)noexcept{
  auto mask=maskCore();if(mask==previousMask_&&!force)return;
  if(epoch_==InvalidClock-1)return;auto n=epoch_+1;
#ifdef DOTTY_MOTION_SCHEDULER_RUNTIME
  auto ts=dotty_motion_epoch_start(epoch_,n,start_,now);
#else
  // Temporary 92-export host compatibility: identical monotonic owner-start
  // guard; replace by the already verified 97-export pure ABI when staged.
  auto ts=now>=start_&&now!=InvalidClock?now:InvalidClock;
#endif
  if(ts!=InvalidClock){epoch_=n;start_=ts;previousMask_=mask;}
 }
 bool beginHop(HopKind kind,double x,double y,HopOrigin origin)noexcept{
  if(kind==HopKind::none||origin==HopOrigin::none||hopEpoch_>=9007199254740991ull||!std::isfinite(x)||!std::isfinite(y))return false;
  ++hopEpoch_;hopPending_=true;hopKind_=kind;hopX_=x;hopY_=y;hopOrigin_=origin;return true;
 }
public:
 bool observe(AuthoritativeFacts in,uint64_t now){
  if(!in.generation||in.generation<facts_.generation||in.unread>99||!clock(now))return false;
  const bool scope=in.generation!=facts_.generation;
  if(scope){if(hopOrigin_!=HopOrigin::localLayout)hopPending_=false;joySequence_=0;deferredJoy_.reset();}
  if(!in.trustedOwner){in.connected=in.busy=in.working=in.calling=in.newReplyPending=in.joyArrival=in.deferJoy=false;in.unread=0;if(hopOrigin_!=HopOrigin::localLayout)hopPending_=false;}
  if(deferredJoy_&&(!in.trustedOwner||!in.connected||!in.newReplyPending||in.generation!=deferredJoy_->generation||in.replySequence!=deferredJoy_->sequence))deferredJoy_.reset();
  // Outcome::joy is emitted only for authoritative Change::arrival. Guard
  // against repeat publication of the same event; no own arrival recognition.
  bool joy=in.trustedOwner&&in.joyArrival&&in.replySequence&&in.replySequence>joySequence_&&hopEpoch_<9007199254740991ull;
  if(joy){joySequence_=in.replySequence;deferredJoy_.reset();joy=beginHop(HopKind::joy,0,0,HopOrigin::remoteArrival);}
  else if(in.trustedOwner&&in.connected&&in.newReplyPending&&in.deferJoy&&in.replySequence>joySequence_&&hopEpoch_<9007199254740991ull){
   // Claim the arrival now; repeated publication cannot re-arm a canceled hop.
   joySequence_=in.replySequence;deferredJoy_=DeferredJoy{in.generation,in.replySequence,hopEpoch_,now};
  }
  bool changed=scope||joy||facts_.busy!=in.busy||facts_.working!=in.working||facts_.calling!=in.calling||facts_.sending!=in.sending||facts_.connected!=in.connected||facts_.newReplyPending!=in.newReplyPending||facts_.unread!=in.unread;
  facts_=in;facts_.joyArrival=false;phase(now,changed);return changed;
 }
 // Called only for an actual legacy layout(animate=true) event while the
 // mascot was visible. A reply/peek opening with no clamping displacement
 // uses the original zero-offset joy. Never invoke for manual resize.
 bool layoutHop(PhysicalRect before,PhysicalRect after,bool openingBubble,bool animations,bool wasVisible,uint64_t now){
  if(!animations||!wasVisible||!clock(now))return false;
  auto offset=hopOffset(before,after);
  bool ok=offset?beginHop(HopKind::move,offset->x,offset->y,HopOrigin::localLayout):openingBubble&&beginHop(HopKind::joy,0,0,HopOrigin::localLayout);
  if(ok){deferredJoy_.reset();phase(now,true);}return ok;
 }
 // A popup was safely refused after a real arrival. The host checks current
 // physical visibility/settings/trust before calling. Consume at most once,
 // and never supersede a newer layout/arrival hop or resurrect a stale event.
 bool deliverDeferredJoy(uint32_t gen,uint32_t seq,uint64_t now){
  if(!deferredJoy_||gen!=deferredJoy_->generation||seq!=deferredJoy_->sequence)return false;
  auto proof=*deferredJoy_;deferredJoy_.reset();
  if(!facts_.trustedOwner||!facts_.connected||!facts_.newReplyPending||gen!=facts_.generation||seq!=facts_.replySequence||proof.hop!=hopEpoch_||now<proof.created||now-proof.created>2000||!clock(now))return false;
  if(!beginHop(HopKind::joy,0,0,HopOrigin::remoteArrival))return false;phase(now,true);return true;
 }
 void discardDeferredJoy(uint32_t gen,uint32_t seq){if(deferredJoy_&&deferredJoy_->generation==gen&&deferredJoy_->sequence==seq)deferredJoy_.reset();}
 void discardDeferredJoy(){deferredJoy_.reset();}
 // Local layout is owner-proven UI motion, not remote account authority.
 // A disconnected or temporarily unauthorized Dot cannot cancel local hop.
 // Explicit user hide/quit or stale local owner must cancel the *presentation*
 // epoch instead, while native->local handover is not an explicit discard.
 bool cancelPresentationHop(uint64_t hop,bool exactLocalOwner,uint64_t now){
  if(!exactLocalOwner||!hopPending_||hop!=hopEpoch_||!clock(now))return false;
  hopPending_=false;phase(now,true);return true;
 }
 // Only current bound local controller's fixed original-source probe can
 // acknowledge same hop epoch consumption and finished WAAPI animation.
 bool sourceHopFinished(uint32_t gen,uint64_t hop,bool exactOwner,bool sourceConsumed,bool sourceStillActive,uint64_t now){
  if(!exactOwner||!sourceConsumed||sourceStillActive||!hopPending_||gen!=facts_.generation||hop!=hopEpoch_||!clock(now))return false;
  hopPending_=false;phase(now,true);return true;
 }
 Frame frame(uint64_t now)const noexcept{
  auto age=clockReady_&&now>=boot_?now-boot_:0;uint32_t state=facts_.connected?(facts_.busy?1u:2u):0u,pose=dotty_pose(state,uint32_t(age&0xffffffffull),facts_.unread);
  uint32_t mask=maskCore();if(pose!=0&&pose!=4)mask|=PoseAnimation;
  return {facts_.connected,facts_.busy||facts_.sending,facts_.calling,facts_.working,facts_.newReplyPending,hopPending_,state,pose,facts_.unread,mask,epoch_,start_,hopEpoch_,hopKind_,hopX_,hopY_,hopOrigin_,facts_.sending};
 }
 uint32_t route(uint64_t now,bool exactProfile,bool settled,bool ownerClear,uint32_t ownerMask=0)const noexcept{
  auto mask=frame(now).mask|ownerMask;
#ifdef DOTTY_MOTION_SCHEDULER_RUNTIME
  return dotty_motion_route(SourceToken,exactProfile,settled,ownerClear,mask);
#else
  return exactProfile&&settled&&ownerClear&&mask==0?1u:2u;
#endif
 }
};
}
