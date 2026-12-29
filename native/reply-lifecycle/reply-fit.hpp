#pragma once
#include "reply-lifecycle.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <string_view>
namespace dotty_reply {
// Exact JS String.trim whitespace (ECMAScript, not locale iswspace).
inline bool trim_space(char16_t c) noexcept{
 return c==0x0009||c==0x000a||c==0x000b||c==0x000c||c==0x000d||c==0x0020||c==0x00a0||c==0x1680||
  (c>=0x2000&&c<=0x200a)||c==0x2028||c==0x2029||c==0x202f||c==0x205f||c==0x3000||c==0xfeff;
}
inline std::u16string_view normalized(std::u16string_view s)noexcept{
 while(!s.empty()&&trim_space(s.front()))s.remove_prefix(1);
 while(!s.empty()&&trim_space(s.back()))s.remove_suffix(1);
 return s.substr(0,12000);
}
inline int32_t codepoints(std::u16string_view s)noexcept{
 int32_t n=0;
 for(size_t i=0;i<s.size();++i){auto c=s[i];if(c>=0xd800&&c<=0xdbff&&i+1<s.size()&&s[i+1]>=0xdc00&&s[i+1]<=0xdfff)++i;++n;}
 return n;
}
struct Size{int32_t w=0,h=0;friend bool operator==(Size const&,Size const&)=default;};
inline Size estimate(Panel p,std::u16string_view source,bool image){
 if(!readable_panel(p))return{};
 auto s=normalized(source);const int32_t peek=p==Panel::peek;
 const auto w=dotty_bubble_width(peek,codepoints(s));const auto cols=dotty_bubble_columns(w);
 int32_t lines=0;size_t start=0;
 for(size_t pos=0;pos<=s.size();++pos){
  if(pos<s.size()&&s[pos]!=u'\n')continue;
  auto end=pos;if(pos<s.size()&&end>start&&s[end-1]==u'\r')--end;
  lines+=dotty_bubble_lines(codepoints(s.substr(start,end-start)),cols);
  start=pos+1;
 }
 return {w,dotty_bubble_height(peek,lines,image)};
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
  auto d=estimate(p,text,image);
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
 Panel panel_=Panel::none;uint64_t epoch_=1,deadline_=0,fadeDeadline_=0,blurDeadline_=0;
 bool explicitReply_=false,fading_=false;
 static uint64_t after(uint64_t now,uint64_t delta){return now>UINT64_MAX-delta?UINT64_MAX:now+delta;}
 void advance(){if(epoch_!=UINT64_MAX)++epoch_;}
 int32_t seconds(Preferences const& p)const{
  if(p.chatTimeout<0||p.chatTimeout>180||p.peekTimeout<0||p.peekTimeout>180||p.replyTimeout<0||p.replyTimeout>180)return 0;
  return dotty_panel_seconds(abi_panel(panel_),p.chatTimeout,p.peekTimeout,p.replyTimeout);
 }
 public:
 uint64_t epoch()const{return epoch_;}bool fading()const{return fading_;} bool probe_due(uint64_t now)const{return (deadline_&&now>=deadline_)||(fadeDeadline_&&now>=fadeDeadline_)||(blurDeadline_&&now>=blurDeadline_); }
 TimeoutAction activity(uint64_t now,Preferences const& p){
  bool had=fading_;advance();fadeDeadline_=blurDeadline_=0;fading_=false;
  auto s=seconds(p);deadline_=s&&epoch_!=UINT64_MAX?after(now,uint64_t(s)*1000):0;
  return had?TimeoutAction::clearFade:TimeoutAction::none;
 }
 TimeoutAction set_panel(Panel panel,bool explicitFocus,uint64_t now,Preferences const& p){
  panel_=panel;explicitReply_=panel==Panel::reply&&explicitFocus;return activity(now,p);
 }
 void focus(){blurDeadline_=0;}
 void blur(uint64_t now,Blockers const& b){
  if(epoch_==UINT64_MAX||!b.trusted||!dotty_panel_can_dismiss(abi_panel(panel_),explicitReply_,b.dismiss_mask())){blurDeadline_=0;return;}
  blurDeadline_=after(now,140);
 }
 TimeoutAction tick(uint64_t now,Preferences const& p,Blockers const& b){
  if(epoch_==UINT64_MAX)return TimeoutAction::none;
  if(blurDeadline_&&now>=blurDeadline_){
   blurDeadline_=0;
   if(b.trusted&&dotty_panel_can_dismiss(abi_panel(panel_),explicitReply_,b.dismiss_mask())){deadline_=fadeDeadline_=0;fading_=false;advance();return TimeoutAction::collapse;}
  }
  if(fading_&&fadeDeadline_&&now>=fadeDeadline_){
   if(!dotty_panel_can_fade(b.can_fade_mask()))return activity(now,p);
   deadline_=fadeDeadline_=0;fading_=false;advance();return TimeoutAction::collapse;
  }
  if(deadline_&&now>=deadline_){
   if(!dotty_panel_can_fade(b.can_fade_mask()))return activity(now,p);
   deadline_=0;advance();
   if(!p.animations)return TimeoutAction::collapse;
   fading_=true;fadeDeadline_=after(now,240);return TimeoutAction::showFade;
  }
  return TimeoutAction::none;
 }
};
}

