#pragma once
// Native-only typed audio control pointer lease, pure policy. Rects come only
// from verified current static local document and exact layout epoch; this does
// not accept renderer coordinates as authority or install a hook.
#include "audio-preference-transaction.hpp"
#include <array>
namespace dotty_audio_preferences {
enum class AudioControl:uint8_t{none,read,stop,sample,sound_preview,normal_toggle,clippy_toggle,auto_toggle};
struct ControlPoint{int32_t x{},y{};friend bool operator==(ControlPoint const&,ControlPoint const&)=default;};
struct ControlRect{int32_t left{},top{},right{},bottom{};friend bool operator==(ControlRect const&,ControlRect const&)=default;bool hit(ControlPoint p)const{return left<=p.x&&p.x<right&&top<=p.y&&p.y<bottom&&right>left&&bottom>top;}};
struct AudioControlRegion{AudioControl kind{};ControlRect rect;};
struct AudioControlStamp{ControlScope scope;uint64_t remote_generation{},reply_sequence{},reply_revision{};bool reply{},peek{},settings{},exact_document{},native_layout_settled{};friend bool operator==(AudioControlStamp const&,AudioControlStamp const&)=default;};
struct ControlLease{AudioControl kind{};uint64_t serial{};AudioControlStamp stamp;};
class AudioControlGate {
 struct Candidate{AudioControl kind;AudioControlStamp stamp;ControlRect rect;ControlPoint point;uint64_t at,gesture;};
 std::optional<Candidate> down_,ready_;uint64_t high_{};
 static constexpr uint64_t MaxSafe=9007199254740991ULL;
 static bool elapsed(uint64_t a,uint64_t b,uint64_t max){return a&&b>=a&&b-a<=max;}
 static bool fits(AudioControlStamp const& s,AudioControl k){const auto& a=s.scope;const bool local=a.local_session&&a.controller_generation&&a.focus_epoch&&a.layout_epoch&&a.global_revision&&a.exact&&a.visible&&a.foreground&&!a.modal&&!a.quitting&&s.exact_document&&s.native_layout_settled;const unsigned panels=unsigned(s.reply)+unsigned(s.peek)+unsigned(s.settings);if(!local||panels!=1||a.settings!=s.settings||a.reply_surface!=(s.reply||s.peek))return false;
  if(k==AudioControl::read)return (s.reply||s.peek)&&s.remote_generation&&s.reply_sequence&&s.reply_revision;
  if(k==AudioControl::auto_toggle)return s.settings||((s.reply||s.peek)&&s.remote_generation&&s.reply_sequence&&s.reply_revision);
  if(k==AudioControl::stop)return s.reply||s.peek||s.settings; // cancellation only, remote proof not required.
  return s.settings&&(k==AudioControl::sample||k==AudioControl::sound_preview||k==AudioControl::normal_toggle||k==AudioControl::clippy_toggle);
 }
 static std::optional<AudioControlRegion> hit(AudioControlStamp const& s,std::span<const AudioControlRegion> regions,ControlPoint p){if(regions.size()>16)return {};std::optional<AudioControlRegion> one;for(auto const& r:regions)if(r.rect.hit(p)){if(one||!fits(s,r.kind))return {};one=r;}return one;}
public:
 void clear(){down_.reset();ready_.reset();}
 bool pointer_down(AudioControlStamp const& s,std::span<const AudioControlRegion> plan,ControlPoint point,bool native_hardware,uint64_t now){clear();if(!native_hardware||!now)return false;auto r=hit(s,plan,point);if(!r)return false;down_=Candidate{r->kind,s,r->rect,point,now,0};return true;}
 bool pointer_up(AudioControlStamp const& s,std::span<const AudioControlRegion> plan,ControlPoint point,bool native_hardware,uint64_t now,uint64_t shared_native_gesture){auto d=down_;clear();if(!shared_native_gesture||shared_native_gesture<=high_||shared_native_gesture>MaxSafe)return false;high_=shared_native_gesture;if(!native_hardware||!d||d->stamp!=s||!elapsed(d->at,now,1200))return false;auto r=hit(s,plan,point);if(!r||r->kind!=d->kind||r->rect!=d->rect)return false;ready_=Candidate{r->kind,s,r->rect,point,now,shared_native_gesture};return true;}
 std::optional<ControlLease> take(AudioControlStamp const& s,AudioControl kind,ControlPoint renderer_corroboration,uint64_t now){auto d=ready_;clear();if(!d||d->stamp!=s||d->kind!=kind||!fits(s,kind)||!elapsed(d->at,now,800)||!d->gesture||d->gesture!=high_)return {};const int64_t dx=int64_t(renderer_corroboration.x)-d->point.x,dy=int64_t(renderer_corroboration.y)-d->point.y;if(dx<-2||dx>2||dy<-2||dy>2)return {};return ControlLease{kind,d->gesture,s};}
};
}
