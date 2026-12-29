#pragma once
#include "reply-lifecycle.hpp"
#include "tts-session.hpp"
#include <cmath>
#include <functional>
#include <numbers>
#include <string_view>
namespace dotty_reply_audio {
using dotty_reply::Change;
using dotty_reply::Outcome;
using dotty_reply::ReplyLifecycle;
using dotty_tts::AudioSink;
using dotty_tts::Vec;
using dotty_tts::Bytes;
using dotty_tts::Status;
// Exact original sound-presets.js algorithm at native sink rate. No music,
// external samples, model, gain changes or generated speech. Double math then
// two Float32 rounding steps mirror original buffer and volume multiplication.
enum class Preset:uint8_t{pop,bubble,tap};
inline Vec pcm(Preset style,unsigned volume){
 if(volume>100||volume==0||static_cast<unsigned>(style)>2)return {};
 double duration=.095,from=420,to=190;
 if(style==Preset::bubble){duration=.135;from=245;to=335;}
 if(style==Preset::tap){duration=.067;from=265;to=190;}
 constexpr unsigned rate=24000;const auto n=static_cast<size_t>(std::floor(duration*rate+.5));Vec out(n*2);
 double phase=0,filtered=0;uint32_t seed=7331;const auto scale=static_cast<double>(volume)/100;
 for(size_t i=0;i<n;++i){const double t=static_cast<double>(i)/rate,u=t/duration,attack=std::min(1.0,t/.008),tail=std::pow(1-u,3),env=attack*tail,frequency=from+(to-from)*(1-std::exp(-4*u));
  phase+=2*std::numbers::pi*frequency/rate;seed=seed*1664525u+1013904223u;filtered=filtered*.8+(static_cast<double>(seed)/2147483648-1)*.2;
  double signal=std::sin(phase);if(style==Preset::pop)signal=.85*signal+.15*std::sin(phase*.5);else if(style==Preset::bubble)signal=.9*signal+.1*std::sin(phase*1.65);else signal=.7*signal+.3*filtered;
  const float sample=static_cast<float>(signal*env*.24),scaled=static_cast<float>(static_cast<double>(sample)*scale);const auto s=static_cast<int16_t>(std::floor(static_cast<double>(scaled)*32767+.5));dotty_tts::put16(out,2*i,static_cast<uint16_t>(s));
 }return out;
}
struct Preferences {uint64_t revision{};bool sound{},clippy{},clippySound=true;Preset preset=Preset::pop;unsigned volume=30;dotty_voice_host::VoiceSettings voice;};
// All fields manufactured by trusted native route/local owner, never from IPC
// strings or boolean claims. Same authoritative ReplyLifecycle consumed by UI.
struct Owner {bool exact_remote{},foreground_local{},trusted_gesture{},busy{},calling{},dictating{},sleeping{},demo{},hint{},quitting{},settings_panel{},reply_panel{};uint64_t gesture{};};
inline bool safe(Owner o){return o.exact_remote&&!o.calling&&!o.dictating&&!o.sleeping&&!o.demo&&!o.hint&&!o.quitting;}
struct SpeechIntent{uint32_t route{},sequence{};uint64_t gesture{};uint32_t mode{},flags{};dotty_voice_host::VoiceSettings voice;std::wstring_view id,text;};
struct SpeechPort {virtual ~SpeechPort()=default;virtual bool active()const=0;virtual bool begin(const SpeechIntent&,uint64_t)=0;virtual void stop()=0;};
// Shared device actor: no physical open in tests. One bounded notification only;
// exact cancel/reap before TTS can start. New notifications never queue/replay if
// speech already owns sink. Existing renderer audio MUST be disabled if enabled.
class SoundJob {
 AudioSink& sink_;uint64_t generation_{0x100000000ULL},ticket_{},offset_{};Vec data_;bool draining_{},stopping_{};
 bool release(){if(sink_.owned())return false;dotty_tts::erase(data_);ticket_=offset_=0;draining_=stopping_=false;return true;}
public:
 explicit SoundJob(AudioSink& s):sink_(s){}
 bool active()const{return ticket_!=0;}
 bool start(Preset p,unsigned volume){if(ticket_||sink_.owned()||generation_==UINT64_MAX)return false;auto next=pcm(p,volume);if(next.empty())return false;ticket_=++generation_;data_=std::move(next);if(sink_.open(ticket_,24000)!=1){stop();return false;}return true;}
 bool stop(){if(!ticket_)return !sink_.owned();stopping_=true;if(sink_.owned()==ticket_)sink_.cancel(ticket_);return release();}
 bool tick(){if(!ticket_)return true;if(stopping_)return stop();if(sink_.owned()!=ticket_){stop();return false;}
  if(draining_){const auto r=sink_.poll(ticket_);if(r==0)return false;if(r==2&&!sink_.owned())return release();stop();return false;}
  const auto frames=data_.size()/2;if(offset_==frames){if(sink_.end(ticket_)!=0){stop();return false;}draining_=true;return false;}
  const auto sent=sink_.write(ticket_,offset_,Bytes(data_).subspan(static_cast<size_t>(offset_)*2));if(sent<0||static_cast<uint64_t>(sent)>frames-offset_){stop();return false;}offset_+=static_cast<unsigned>(sent);return false;
 }
};
class Bridge {
 SpeechPort& speech_;SoundJob sound_;Preferences prefs_{};uint32_t route_{},highest_{},pending_{};uint64_t readyAt_{},gesture_{},lastNow_{};std::wstring pendingId_;
 bool armed_{},preview_{};
 void clear_pending(){pending_=0;readyAt_=0;pendingId_.clear();}
 bool consume_gesture(Owner o){if(!o.foreground_local||!o.trusted_gesture||!o.gesture||o.gesture<=gesture_)return false;gesture_=o.gesture;return true;}
 bool exact(const ReplyLifecycle& life,Owner o)const{return safe(o)&&life.fresh()&&life.has_reply()&&life.generation()==route_&&!life.id().empty();}
 bool start_read(const ReplyLifecycle& life,Owner o,uint32_t mode,uint64_t now){if(!exact(life,o)||o.busy||speech_.active()||life.text(true).empty()||life.text(true).size()>12000||!sound_.stop())return false;
  const SpeechIntent in{route_,life.sequence(),mode?o.gesture:0,mode,mode?5u:3u,prefs_.voice,life.id(),life.text(true)};return speech_.begin(in,now);
 }
public:
 Bridge(SpeechPort& speech,AudioSink& sink):speech_(speech),sound_(sink){}
 bool settings(Preferences p){if(!p.revision||p.revision<=prefs_.revision||p.voice.revision!=p.revision||p.volume>100||static_cast<unsigned>(p.preset)>2)return false;
  if(prefs_.revision){if(!p.voice.automatic||p.voice.engine!=prefs_.voice.engine||p.voice.language!=prefs_.voice.language||p.voice.preferred!=prefs_.voice.preferred){clear_pending();speech_.stop();}if(p.sound!=prefs_.sound||p.clippySound!=prefs_.clippySound||p.clippy!=prefs_.clippy||p.volume!=prefs_.volume||p.preset!=prefs_.preset)sound_.stop();}
  prefs_=std::move(p);return true;}
 // Called once after owner-authenticated accepted observation. Sequence is
 // arrival-only, not media revision. Reconnect baseline cannot play old replies.
 void observe(const ReplyLifecycle& life,Outcome outcome,Owner o,uint64_t now){
  if(now<lastNow_){stop();return;}lastNow_=now;if(life.generation()!=route_){stop();route_=life.generation();highest_=life.sequence();armed_=false;}
  if(!safe(o)||!life.fresh()){if(preview_&&o.settings_panel&&o.foreground_local&&!o.calling&&!o.dictating&&!o.quitting){clear_pending();speech_.stop();return;}stop();return;}
  if(outcome.change==Change::baseline){highest_=life.sequence();armed_=true;clear_pending();return;}
  if(!armed_){highest_=life.sequence();armed_=true;return;}
  if(outcome.change==Change::arrival&&life.sequence()>highest_){highest_=life.sequence();clear_pending();if(!exact(life,o))return;
   if((prefs_.clippy?prefs_.clippySound:prefs_.sound)&&!speech_.active()){preview_=false;sound_.stop();if(!sound_.active())sound_.start(prefs_.preset,prefs_.volume);}
   if(prefs_.voice.automatic&&now<=UINT64_MAX-850){pending_=highest_;pendingId_=life.id();readyAt_=now+850;}
  }else if(outcome.change==Change::stream&&pending_==life.sequence()&&pendingId_==life.id()&&now<=UINT64_MAX-850)readyAt_=now+850;
 }
 void tick(const ReplyLifecycle& life,Owner o,uint64_t now){if(now<lastNow_){stop();return;}lastNow_=now;if(preview_){if(!o.settings_panel||!o.foreground_local||o.calling||o.dictating||o.quitting){sound_.stop();preview_=false;}else{sound_.tick();if(!sound_.active())preview_=false;}if(!safe(o)||!life.fresh()||life.generation()!=route_){clear_pending();speech_.stop();return;}}else{if(!safe(o)||!life.fresh()||life.generation()!=route_){stop();return;}sound_.tick();}
  if(!pending_)return;if(!prefs_.voice.automatic||!exact(life,o)||pending_!=life.sequence()||pendingId_!=life.id()){clear_pending();return;}
  if(now<readyAt_||o.busy||speech_.active()||sound_.active())return;clear_pending();start_read(life,o,0,now);
 }
 bool manual(const ReplyLifecycle& life,Owner o,uint64_t now){if(!o.reply_panel||!consume_gesture(o)||!prefs_.voice.read_button||!exact(life,o)||o.busy||now<lastNow_)return false;
  lastNow_=now;clear_pending();if(speech_.active()){speech_.stop();return true;}return start_read(life,o,1,now);}
 bool preview_sound(Owner o,Preset preset,unsigned volume){if(!o.settings_panel||!consume_gesture(o)||o.calling||o.dictating||o.quitting||speech_.active()||volume>100)return false;sound_.stop();preview_=!sound_.active()&&sound_.start(preset,volume);return preview_;}
 bool user_stop(Owner o){if(!consume_gesture(o))return false;stop();return true;}
 void stop(){clear_pending();speech_.stop();sound_.stop();preview_=false;}
 bool sound_active()const{return sound_.active();}bool speech_active()const{return speech_.active();}bool read_pending()const{return pending_!=0;}
};
}
