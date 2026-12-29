#pragma once
#include "reply-lifecycle.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <string_view>
namespace dotty_reply {
struct Size{int32_t w=0,h=0;friend bool operator==(Size const&,Size const&)=default;};
inline Size estimate(Panel p,std::u16string_view source,bool image){
 if(!readable_panel(p)||source.size()>1000000)return{};
 const uint64_t packed=dotty_bubble_estimate(uint32_t(p),reinterpret_cast<uint16_t const*>(source.data()),source.size(),uint32_t(image));
 const auto w=int32_t(packed>>32),h=int32_t(packed);
 if(w<1||w>1100||h<1||h>1100)return{};
 return {w,h};
}
// A sourceLayout request stamps every field at dispatch. The host only accepts
// if source/controller local generation, panel, layout epoch and reply revision
// match at callback; no raw geometry action via renderer messages.
struct FitStamp{uint32_t localGeneration=0,remoteGeneration=0,replySequence=0;uint64_t layoutEpoch=0,replyRevision=0;
 Panel panel=Panel::none;friend bool operator==(FitStamp const&,FitStamp const&)=default;};
struct FitMeasurement {double viewport=0,content=0;};
struct FitFacts{
 FitStamp current;bool trusted=false,visible=false,adaptive=false,manual=false,fading=false,image=false;
 int32_t avatarSize=75,workHeightDip=0;
};
class BubbleFit{
 Panel panel_=Panel::none;uint32_t generation_=0;std::wstring id_;
 bool manual_=false;std::optional<int32_t> measured_;
 public:
 bool reset(Panel p,uint32_t generation,std::wstring_view id){
  if(p==panel_&&generation==generation_&&id==id_)return false;
  panel_=p;generation_=generation;id_=id;manual_=false;measured_.reset();return true;
 }
 void manual_resize(){manual_=true;measured_.reset();}
 void image_changed(){measured_.reset();}
 bool manual()const{return manual_;}
 Size dimensions(Panel p,bool adaptive,std::u16string_view text,bool image,Size userOrDefault)const{
  if(!readable_panel(p)||!adaptive||manual_)return userOrDefault;
  auto d=estimate(p,text,image);if(d.w<1||d.h<1)return userOrDefault;
  if(!image&&measured_)d.h=*measured_;
  return d;
 }
 std::optional<int32_t> apply(FitStamp sent,FitFacts const& now,FitMeasurement m,int32_t current){
  if(sent!=now.current||sent.remoteGeneration!=generation_||sent.panel!=panel_||!sent.localGeneration||!sent.layoutEpoch||
   !sent.replySequence||!sent.replyRevision||!now.trusted||!now.visible||!readable_panel(panel_)||!now.adaptive||
   manual_||now.manual||now.fading||now.image||now.avatarSize<50||now.avatarSize>150||now.workHeightDip<32||now.workHeightDip>32768||
   current<1||current>1100||!std::isfinite(m.viewport)||!std::isfinite(m.content)||m.viewport<12||m.viewport>32768||m.content<0||m.content>1000000)return{};
  const auto screenLimit=dotty_max_panel_height(dotty_footprint_axis(now.avatarSize,193),int32_t(std::floor(now.workHeightDip*.88)));
  const double next=dotty_fitted_bubble(panel_==Panel::peek,current,m.viewport,std::min(12000.0,m.content),screenLimit);
  if(!std::isfinite(next)||std::abs(next-current)<8||next<1||next>1100||std::floor(next)!=next)return{};
  measured_=int32_t(next);return measured_;
 }
};
// Timer uses host monotonic ticks only. A timeout callback never closes when
// draft/hover/modal/call/review status is unknown. The native owner decides
// collapse without activation; this seam never touches HWND or WebView.
struct Blockers{
 bool trusted=false,editing=false,hovered=false,attachments=false,sending=false,dictating=false;
 bool focused=false,dialog=false,calling=false,review=false;
 uint32_t can_fade_mask()const{
  // Fail closed on unavailable source measurement. Modal/call/review fold
  // into old sending blocker for timer policy.
  return (!trusted||editing?1u:0)|(hovered?2u:0)|(attachments?4u:0)|
   (sending||dialog||calling||review?8u:0)|(dictating?16u:0);
 }
 uint32_t dismiss_mask()const{
  // Preserve old onAvatarBlur flags; old hover wasn't consulted by blur,
  // but active hovered panel is conservatively considered a blocker here.
  return can_fade_mask()|(focused?32u:0)|(dialog?64u:0)|(calling?128u:0)|(review?256u:0);
 }
};
enum class TimeoutAction:uint8_t{none,showFade,clearFade,collapse};
class PanelTimeout{
 std::array<uint64_t,6>s_{6,1,0,0,0,0};
 static uint32_t mask(Blockers b){
  return uint32_t(b.trusted)|uint32_t(b.editing)<<1|uint32_t(b.hovered)<<2|uint32_t(b.attachments)<<3|uint32_t(b.sending)<<4|uint32_t(b.dictating)<<5|
   uint32_t(b.focused)<<6|uint32_t(b.dialog)<<7|uint32_t(b.calling)<<8|uint32_t(b.review)<<9;
 }
 TimeoutAction call(uint32_t event,Panel panel,bool focus,uint64_t now,Preferences p={},Blockers b={}){
  auto out=dotty_panel_timeout_step(s_.data(),s_.size(),event,uint32_t(panel),focus,now,p.chatTimeout,p.peekTimeout,p.replyTimeout,p.animations,mask(b));
  if(out>3){s_[1]=UINT64_MAX;s_[2]=s_[3]=s_[4]=s_[5]=0;return TimeoutAction::none;}return TimeoutAction(out);
 }
public:
 uint64_t epoch()const{return s_[1];}
 bool fading()const{return (s_[5]&2)!=0;}
 bool probe_due(uint64_t now)const{return (s_[2]&&now>=s_[2])||(s_[3]&&now>=s_[3])||(s_[4]&&now>=s_[4]);}
 TimeoutAction activity(uint64_t now,Preferences const&p){return call(1,Panel::other,false,now,p);}
 TimeoutAction set_panel(Panel panel,bool focus,uint64_t now,Preferences const&p){return call(0,panel,focus,now,p);}
 void focus(){call(2,Panel::other,false,0);}
 void blur(uint64_t now,Blockers const&b){call(3,Panel::other,false,now,{},b);}
 TimeoutAction tick(uint64_t now,Preferences const&p,Blockers const&b){return call(4,Panel::other,false,now,p,b);}
};
}

