#pragma once
#include "film-native-host.hpp"
namespace dotty_film_native {
// Direct native consumer only, not a WebView IPC, player, media decoder,
// clock source, remote command or filesystem/export route. Host owns actual
// selected Dot/panel authorization and local timer; exact current scope passed
// for each event. No actual 239 renderer change.
enum class Event:uint32_t { toggle=1,tick=2,scrub=3,pause=4 };
struct Scope{uint64_t owner,controller,local_generation,remote_generation,reply_sequence,reply_revision;bool operator==(Scope const&)const=default;};
inline bool valid_scope(Scope const& s){return s.owner&&s.controller&&s.local_generation&&s.remote_generation&&s.reply_sequence&&s.reply_revision;}
struct Frame{uint32_t actions=0;double time=0;bool playing=false,retired=false;std::optional<Points> points;};
class Playback{
 Model model_;Scope scope_;std::array<double,4> clock_{};bool active_=true,initial_=true;
 Playback(Model model,Scope scope):model_(std::move(model)),scope_(scope){}
 std::optional<Frame> retire(){if(!active_)return {};active_=false;initial_=false;clock_[3]=0;return Frame{4,clock_[0],false,true,{}};}
 std::optional<Frame> outcome(uint32_t action){if(!(action==1||action==2||action==3||action==4||action==5))return retire();Frame f{action,clock_[0],clock_[3]==1,false,{}};if(action&1){f.points=model_.sample(clock_[0]);if(!f.points)return retire();}return f;}
 public:
 static std::optional<Playback> create(Model model,Scope scope){if(!valid_scope(scope)||!model.tracks())return {};Playback out(std::move(model),scope);auto r=dotty_film_timeline_step(out.clock_.data(),out.clock_.size(),0,out.model_.duration(),0,0,1);if(r!=1||blood_last_trap_code()!=0)return {};return out;}
 std::optional<Frame> initial_frame(Scope const& actual){if(!active_)return {};if(actual!=scope_)return retire();if(!initial_)return {};initial_=false;return outcome(1);}
 std::optional<Frame> advance(Scope const& actual,Event event,double now,double slider,bool visible){
  if(!active_)return {};if(actual!=scope_)return retire();if(initial_)return {};
  auto copy=clock_;auto action=dotty_film_timeline_step(copy.data(),copy.size(),uint32_t(event),model_.duration(),now,slider,visible?1:0);
  if(blood_last_trap_code()!=0)return retire();if(!action)return {};
  clock_=copy;return outcome(action);
 }
 bool active()const{return active_;}
 bool playing()const{return active_&&clock_[3]==1;}
};
}
