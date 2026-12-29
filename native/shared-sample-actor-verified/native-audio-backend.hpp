#pragma once
#include "reply-audio-actor.hpp"
#include <stdexcept>
namespace dotty_reply_audio {
// Factory creates actual or fake adapter objects on audio actor thread. Current
// installed preview must pass only fake/disabled adapters until owner explicitly
// authorizes end-to-end live sound, selected voices and cancellation QA.
class NativeAudioBackend final:public AudioActorBackend {
 std::unique_ptr<dotty_tts::WindowsWorker> windows_;std::unique_ptr<dotty_tts::NanoWorker> nano_;std::unique_ptr<AudioSink> sink_;
 dotty_tts::Host tts_;NativeSpeechPort speech_;Bridge bridge_;dotty_voice_sample::Port sample_;std::function<dotty_voice_host::CatalogProof(uint64_t)> catalog_;
 dotty_voice_host::CatalogProof catalog_cache_{};uint64_t catalog_attempt_{};
 std::optional<SpeechReadStamp> offer_,outstanding_;std::optional<AudioSnapshot> current_;uint64_t revision_{};Status state_=Status::idle;bool fault_{};template<class T> static T& require(const std::unique_ptr<T>& p){if(!p)throw std::invalid_argument("missing audio adapter");return *p;}
 static dotty_voice_sample::Scope sample_scope(AudioSnapshot const& s,Owner o){const bool local=s.local_owner&&s.local_generation&&s.local_focus&&s.local_layout&&o.foreground_local&&o.settings_panel;return {s.local_owner,s.local_generation,s.local_focus,s.local_layout,s.prefs.revision,local,local,local,o.settings_panel,o.calling,o.dictating,false,o.quitting};}
 void refresh_catalog(uint64_t now,bool needed){if(catalog_&&needed&&(catalog_cache_.revision!=revision_||now>=catalog_cache_.expires)&&(!catalog_attempt_||(now>=catalog_attempt_&&now-catalog_attempt_>=1000))){catalog_attempt_=now;try{catalog_cache_=catalog_(now);}catch(...){catalog_cache_={};}}}
 // Construction precondition: factory supplies all non-null adapter objects.
public:
 NativeAudioBackend(std::unique_ptr<dotty_tts::WindowsWorker> windows,std::unique_ptr<dotty_tts::NanoWorker> nano,std::unique_ptr<AudioSink> sink,dotty_tts::PinFactory pin,NativeSpeechPort::Normalize normalize,std::function<dotty_voice_host::CatalogProof(uint64_t)> catalog):windows_(std::move(windows)),nano_(std::move(nano)),sink_(std::move(sink)),tts_(require(windows_),require(nano_),require(sink_),pin),speech_(tts_,std::move(normalize)),bridge_(speech_,require(sink_)),sample_(require(windows_),require(nano_),require(sink_),pin),catalog_(std::move(catalog)){}
 bool apply(const AudioSnapshot& s,uint64_t now)override{if(!s.prefs.revision||s.prefs.revision<revision_)return false;if(s.prefs.revision!=revision_){if(sample_.active())sample_.stop();if(!bridge_.settings(s.prefs))return false;revision_=s.prefs.revision;catalog_cache_={};catalog_attempt_=0;}if(current_&&current_->life.generation()!=s.life.generation()){catalog_cache_={};catalog_attempt_=0;}current_=s;if(sample_.active())bridge_.stop();else bridge_.observe(s.life,s.outcome,s.owner,now);return true;}
 bool manual(const AudioSnapshot& s,Owner owner,uint64_t now)override{if(sample_.active()){sample_.stop();return true;}return bridge_.manual(s.life,owner,now);}
 bool preview(Owner owner,Preset p,unsigned volume)override{return !sample_.active()&&bridge_.preview_sound(owner,p,volume);}
 bool voice_sample(AudioSnapshot const& s,Owner o,dotty_voice_sample::Candidate const& c,uint64_t now)override{auto scope=sample_scope(s,o);if(!dotty_voice_sample::eligible(scope))return false;if(sample_.active())return sample_.begin(scope,c,o.gesture,false,catalog_cache_,now);if(bridge_.speech_active()){bridge_.stop();return true;}if(bridge_.sound_active()){bridge_.stop();if(bridge_.sound_active())return false;}refresh_catalog(now,c.engine==0||c.engine==2);return sample_.begin(scope,c,o.gesture,false,catalog_cache_,now);}
 void stop()override{if(sample_.active())sample_.stop();bridge_.stop();}
 void tick(const AudioSnapshot* s,uint64_t now)override{if(sample_.active()){bridge_.stop();if(s){current_=*s;state_=sample_.tick(sample_scope(*s,s->owner),catalog_cache_,now);}else{state_=sample_.stop();current_.reset();catalog_cache_={};catalog_attempt_=0;}if(state_==Status::quarantine)fault_=true;return;}if(s){current_=*s;bridge_.tick(s->life,s->owner,now);}else{bridge_.stop();current_.reset();catalog_cache_={};catalog_attempt_=0;}
  if(!speech_.active()){if(!bridge_.sound_active())state_=Status::idle;return;}
  // Cache exact same-account proof; never enumerate on each 25ms tick or for official/explicit Nano.
  refresh_catalog(now,s&&(s->prefs.voice.engine==0||s->prefs.voice.engine==2));
  const ReplyLifecycle empty;const Owner o{};state_=speech_.tick(s?s->life:empty,s?s->owner:o,revision_,catalog_cache_,now);
  if(state_==Status::official_delegate&&s&&!outstanding_){auto stamp=speech_.claim_official(s->life,s->owner,revision_);if(stamp){offer_=stamp;outstanding_=std::move(stamp);}}
  // An exact outstanding official lease is a normal cancellation barrier, not an adapter fault.
  if(state_==Status::quarantine&&!outstanding_)fault_=true;
 }
 bool drained()const override{return !sample_.active()&&!bridge_.speech_active()&&!bridge_.sound_active()&&!bridge_.read_pending()&&!sink_->owned()&&!outstanding_;}
 bool needs_tick()const override{return !drained();}
 AudioStatus status()const override{const bool official=outstanding_.has_value()||state_==Status::official_delegate||(current_&&current_->prefs.voice.engine==3&&bridge_.speech_active());return {0,sample_.active()||(bridge_.speech_active()&&!official),bridge_.sound_active(),bridge_.read_pending()||official,fault_,false,state_,official};}
 std::optional<SpeechReadStamp> take_official()override{auto out=std::move(offer_);offer_.reset();return out;}
 void settled(const SpeechReadStamp& s,bool verified)override{if(!verified||!outstanding_||*outstanding_!=s)return;const ReplyLifecycle empty;const Owner o{};state_=speech_.official_closed(s,current_?current_->life:empty,current_?current_->owner:o,revision_,true);if(state_==Status::pending&&speech_.active()){fault_=true;return;}outstanding_.reset();offer_.reset();}
};
}
