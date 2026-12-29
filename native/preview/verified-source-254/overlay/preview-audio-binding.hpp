#pragma once
// Privileged PreviewHost STA binding. Construct only via explicitly verified
// future factory, or isolated fake-only fixture. Default host owns no instance.
#include "preview-audio-owner.hpp"
#include "native-audio-backend.hpp"
#include "audio-settings.hpp"
namespace dotty_preview_audio {
class Binding {
 Authority authority_;std::unique_ptr<AudioActor> actor_;std::optional<AudioSnapshot> latest_;Preferences prefs_{};
 uint64_t status_serial_{};bool closing_{};
public:
 Binding(std::function<std::unique_ptr<AudioActorBackend>()> factory,std::function<uint64_t()> clock,ThreadHooks thread_hooks):actor_(std::make_unique<AudioActor>(std::move(factory),std::move(clock),std::move(thread_hooks))){}
 Binding(Binding const&)=delete;Binding& operator=(Binding const&)=delete;
 // Only typed accepted native settings transaction. Hidden fixture supplies
 // synthetic preferences; production must use audio_settings(validated DPS1).
 bool configure(Preferences p){if(closing_||!p.revision||p.revision<=prefs_.revision||p.voice.revision!=p.revision||p.volume>100||p.voice.engine>3||p.voice.language>1)return false;if(prefs_.revision){actor_->invalidate();latest_.reset();}prefs_=std::move(p);return true;}
 bool configure_frame(dotty_voice_host::Bytes b,uint64_t rev){auto p=audio_settings(b,rev);return p&&configure(*p);}
 bool accepted(RemoteScope const& scope,uint64_t now){if(closing_||status_serial_==UINT64_MAX||!authority_.accepted(scope,++status_serial_,now)){invalidate();return false;}return true;}
 void invalidate(){authority_.invalidate();latest_.reset();if(actor_&&!closing_)actor_->invalidate();}
 // Called immediately after authoritative PanelState::synchronize Outcome.
 bool observe(RemoteScope const& r,LocalScope const& l,Facts const& f,ReplyLifecycle const& life,Outcome outcome,uint64_t now){if(closing_||!prefs_.revision)return false;auto next=authority_.snapshot(r,l,f,life,outcome,prefs_,now);if(!next){if(latest_){latest_.reset();actor_->invalidate();}return false;}if(!actor_->snapshot(*next)){latest_.reset();actor_->invalidate();return false;}latest_=std::move(next);return true;}
 // Timer obtains actual current source and accepted timestamp. Does not recreate
 // a proof or request polling merely because pet repaints. Local-only settings
 // sample can retain its blank lifecycle; remote speech stops when stale.
 void check(RemoteScope const& scope,uint64_t now){if(!closing_&&latest_&&latest_->owner.exact_remote&&!authority_.fresh(scope,now))invalidate();}
 AudioStatus status()const{return actor_?actor_->status():AudioStatus{};}
 bool exclusive_idle()const{return !closing_&&actor_&&actor_->exclusive_idle();}
 bool poll_needed()const{auto s=status();return !closing_&&(s.local_speaking||s.sound_active||s.pending||s.official_pending||s.stopping);}
 bool manual(Authority::Kind kind,RemoteScope const& r,LocalScope const& l,Facts const& f,uint64_t proven_gesture,uint64_t now,Preset preset=Preset::pop,unsigned volume=0){if(closing_||!latest_)return false;auto m=authority_.manual(kind,*latest_,r,l,f,proven_gesture,now);if(!m)return false;switch(kind){case Authority::Kind::read:return actor_->manual(m->owner,m->binding);case Authority::Kind::stop:return actor_->stop(m->owner);case Authority::Kind::preview:return actor_->preview(m->owner,m->binding,preset,volume);case Authority::Kind::voice_sample:return false;}return false;}
 bool voice_sample(RemoteScope const& r,LocalScope const& l,Facts const& f,uint64_t proven_gesture,uint64_t now,dotty_voice_sample::Candidate candidate){if(closing_||!latest_)return false;auto m=authority_.manual(Authority::Kind::voice_sample,*latest_,r,l,f,proven_gesture,now);return m&&actor_->voice_sample(m->owner,m->binding,std::move(candidate));}
 // Actual official host must reserve exact operation, verify completion and
 // settle only after proven exact stop/close. Not connected in this stage.
 std::optional<SpeechReadStamp> take_official(){return actor_?actor_->take_official():std::nullopt;}
 bool settled(SpeechReadStamp stamp,bool verified){return actor_&&actor_->settled(std::move(stamp),verified);}
 void shutdown(){if(!closing_){closing_=true;authority_.invalidate();latest_.reset();actor_->shutdown();}}
 bool joined(){return closing_&&actor_&&actor_->join_if_drained();}
};
}
