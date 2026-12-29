#pragma once
// Privileged STA owner boundary. This file is not renderer IPC and does not
// initialize audio, microphone, a profile, a browser or an account.
#include "reply-audio-actor.hpp"
namespace dotty_preview_audio {
using namespace dotty_reply_audio;
struct RemoteScope{uint64_t controller{};uint32_t generation{};bool exact_route{},named_profile{},connected{},setup{},review{};friend bool operator==(RemoteScope const&,RemoteScope const&)=default;};
struct LocalScope{uint64_t session{},generation{};bool exact_current{},visible{},foreground{},reply{},settings{};uint64_t focus{},layout{};};
struct Facts{bool busy{},calling{},dictating{},sleeping{},demo{},hint{},quitting{},modal{};};
struct StatusProof{RemoteScope scope;uint64_t serial{},accepted_at{};};
inline bool remote_ready(RemoteScope const& x){return x.controller&&x.generation&&x.exact_route&&x.named_profile&&x.connected&&!x.setup&&!x.review;}
inline bool local_ready(LocalScope const& x){return x.session&&x.generation&&x.exact_current&&x.visible;}
class Authority {
 std::optional<StatusProof> proof_;uint64_t proof_high_{},snapshot_high_{},gesture_high_{};
 static constexpr uint64_t MaxSafe=9007199254740991ULL;
 static Owner owner(RemoteScope const& r,LocalScope const& l,Facts const& f,bool remote){Owner o;o.exact_remote=remote&&remote_ready(r)&&!f.modal;o.foreground_local=local_ready(l)&&l.foreground&&!f.modal;o.reply_panel=o.foreground_local&&l.reply&&!l.settings;o.settings_panel=o.foreground_local&&l.settings&&!l.reply;o.busy=f.busy||f.modal;o.calling=f.calling;o.dictating=f.dictating;o.sleeping=f.sleeping;o.demo=f.demo;o.hint=f.hint;o.quitting=f.quitting;return o;}
public:
 // Call ONLY from accepted exact selected official status/observer completion.
 // Do not call from renderer repaint, settings update or synthetic local UI tick.
 bool accepted(RemoteScope scope,uint64_t serial,uint64_t now){if(!remote_ready(scope)||!serial||serial<=proof_high_||!now||(proof_&&now<proof_->accepted_at)){proof_.reset();return false;}proof_high_=serial;proof_=StatusProof{scope,serial,now};return true;}
 void invalidate(){proof_.reset();}
 bool fresh(RemoteScope const& scope,uint64_t now) const{return remote_ready(scope)&&proof_&&proof_->scope==scope&&now>=proof_->accepted_at&&now-proof_->accepted_at<=6000;}
 // Parent must invalidate the actor *immediately* when exact scope/freshness
 // fails, even if there is no local panel. A fresh scope is not a new arrival.
 // No WebView is required for autonomous notifications or opted-in auto read.
 std::optional<AudioSnapshot> snapshot(RemoteScope const& r,LocalScope const& l,Facts const& f,ReplyLifecycle const& life,Outcome outcome,Preferences const& prefs,uint64_t now){
  if(!now||snapshot_high_==MaxSafe||!prefs.revision||prefs.revision!=prefs.voice.revision)return {};
  const bool remote=fresh(r,now)&&life.fresh()&&life.generation()==r.generation&&!f.modal;
  const bool local=local_ready(l);if(!remote&&!local)return {};
  if(!remote){if(!l.foreground||!l.settings||l.reply||f.modal||f.quitting)return {};return AudioSnapshot{++snapshot_high_,now,l.session,l.generation,{}, {},owner(r,l,f,false),prefs,l.focus,l.layout};}
  // Use accepted official proof timestamp, not now, even when local geometry
  // changes or the user explicitly clicks a native control.
  return AudioSnapshot{++snapshot_high_,proof_->accepted_at,local?l.session:0,local?l.generation:0,life,outcome,owner(r,l,f,true),prefs,local?l.focus:0,local?l.layout:0};
 }
 // Caller must already consume one actual HWND pointer down/up, keyboard or
 // native confirmation for this exact control. Browser message trust flags,
 // renderer `isTrusted`, old DOM coordinates or arbitrary caller booleans alone
 // cannot construct this proof. Actor independently rechecks snapshot binding.
 enum class Kind{read,stop,preview,voice_sample};
 struct Manual{Owner owner;GestureBinding binding;};
 std::optional<Manual> manual(Kind kind,AudioSnapshot const& snapshot,RemoteScope const& r,LocalScope const& l,Facts const& f,uint64_t trusted_hardware_serial,uint64_t now){
  if(!trusted_hardware_serial||trusted_hardware_serial<=gesture_high_||trusted_hardware_serial>MaxSafe)return {};gesture_high_=trusted_hardware_serial; if(!local_ready(l)||!l.foreground||f.modal||f.quitting||snapshot.serial!=snapshot_high_||snapshot.local_owner!=l.session||snapshot.local_generation!=l.generation||!snapshot.prefs.revision||now<snapshot.observed||(kind!=Kind::stop&&now-snapshot.observed>6000))return {};
  const bool remote=fresh(r,now)&&snapshot.owner.exact_remote&&snapshot.life.generation()==r.generation;
  auto o=owner(r,l,f,remote);if(kind==Kind::read&&(!o.reply_panel||!remote||o.busy||o.calling||o.dictating||!snapshot.prefs.voice.read_button))return {};
  if((kind==Kind::preview||kind==Kind::voice_sample)&&(!o.settings_panel||o.calling||o.dictating))return {};
  if(kind==Kind::voice_sample&&(!l.focus||!l.layout||snapshot.local_focus!=l.focus||snapshot.local_layout!=l.layout))return {};
  // Stop is cancellation-only: permit exact visible foreground panel even when
  // remote navigation has changed, but never activate or start audio.
  if(kind==Kind::stop&&!o.reply_panel&&!o.settings_panel)return {};
  o.gesture=trusted_hardware_serial;o.trusted_gesture=true;
  return Manual{o,{l.session,l.generation,snapshot.prefs.revision,snapshot.life.generation(),snapshot.life.sequence(),snapshot.local_focus,snapshot.local_layout}};
 }
};
}
