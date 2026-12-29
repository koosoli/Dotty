#pragma once
// Privileged local native audio preference transaction POLICY only.
// Storage must implement separate protected native audio scope, exact durable
// commit/readback and dirty-revoke crash safety before production activation.
// No microphone consent, actual account, cookie, file path, endpoint or IPC.
#include "audio-settings.hpp"
#include <functional>
namespace dotty_audio_preferences {
using namespace dotty_reply_audio;
struct Capabilities{bool writable{},windows{},nano{},official{},catalog{},sample{},read{},automatic{},sound{};};
struct ControlScope{uint64_t local_session{},controller_generation{},focus_epoch{},layout_epoch{},global_revision{};bool exact{},visible{},foreground{},settings{},modal{},quitting{},reply_surface{};friend bool operator==(ControlScope const&,ControlScope const&)=default;};
inline bool eligible(ControlScope const& s){return s.local_session&&s.controller_generation&&s.focus_epoch&&s.layout_epoch&&s.global_revision&&s.exact&&s.visible&&s.foreground&&s.settings&&!s.reply_surface&&!s.modal&&!s.quitting;}
enum Enable:uint32_t {normal_sound=1,clippy_sound=2,auto_read=4};
enum class Surface:uint8_t{settings,bubble_auto};
struct Intent{ControlScope scope;uint64_t native_gesture{};uint32_t explicit_enable{};Surface surface{Surface::settings};};
inline bool eligible_intent(ControlScope const& s,Surface surface){if(surface==Surface::settings)return eligible(s);if(surface!=Surface::bubble_auto||s.settings||!s.reply_surface)return false;return s.local_session&&s.controller_generation&&s.focus_epoch&&s.layout_epoch&&s.global_revision&&s.exact&&s.visible&&s.foreground&&!s.modal&&!s.quitting;}
// Only the real native owner generates Intent, from exact physical audio control
// activation + reviewed Save for the candidate. A renderer bool is not authority.
inline bool same_audio(Preferences const& a,Preferences const& b){return a.sound==b.sound&&a.clippySound==b.clippySound&&a.clippy==b.clippy&&a.preset==b.preset&&a.volume==b.volume&&a.voice.engine==b.voice.engine&&a.voice.language==b.voice.language&&a.voice.automatic==b.voice.automatic&&a.voice.read_button==b.voice.read_button&&a.voice.preferred==b.voice.preferred;}
inline bool exact_record(Preferences const& a,Preferences const& b){return a.revision==b.revision&&a.voice.revision==b.voice.revision&&same_audio(a,b);}
inline bool valid(Preferences const& p){return p.revision&&p.revision<=9007199254740991ULL&&p.voice.revision==p.revision&&p.volume<=100&&static_cast<unsigned>(p.preset)<=2&&p.voice.engine<=3&&p.voice.language<=1&&p.voice.preferred.size()<=160&&(p.voice.preferred.empty()||(p.voice.engine==2&&dotty_tts::utf16_valid(p.voice.preferred,false)));}
inline bool provider(Capabilities const& c,unsigned engine){switch(engine){case 0:return c.windows||c.nano;case 1:return c.nano;case 2:return c.windows;case 3:return c.official;default:return false;}}
inline uint32_t enabled(Preferences const& p){return (p.sound?normal_sound:0u)|(p.clippySound?clippy_sound:0u)|(p.voice.automatic?auto_read:0u);}
enum class Commit {committed,refused,uncertain};
struct Readback{Preferences audio;bool verified_native_record{},verified_activation_epoch{};};
struct Store{virtual ~Store()=default;virtual std::optional<Readback> load_verified()=0;virtual Commit commit(uint64_t expected_audio_revision,Preferences const& next)=0;};
// Store must mark a dirty epoch before restoring grants, persist revocations
// atomically, and refuse legacy raw booleans. Gate cannot promise durable
// rollback safety for a storage implementation lacking those guarantees.
enum class Result {saved,unchanged,denied,unavailable,blocked,stored_not_active};
class Gate {
 Store& store_;std::function<void()> invalidate_;std::function<bool(Preferences const&)> configure_;std::optional<Preferences> current_;bool blocked_{},effect_ready_{},record_exists_{};uint64_t gesture_high_{},global_high_{};
 void stop(){effect_ready_=false;try{if(invalidate_)invalidate_();}catch(...){blocked_=true;}}
 bool configure_current(){if(!current_||blocked_||!configure_)return false;try{effect_ready_=configure_(*current_);}catch(...){effect_ready_=false;}return effect_ready_;}
 static bool label_ok(Preferences const& candidate,Capabilities const& caps,dotty_voice_host::CatalogProof const& catalog,uint64_t audio_revision,uint64_t now){if(candidate.voice.preferred.empty())return true;if(!caps.catalog||catalog.revision!=audio_revision||now>=catalog.expires)return false;unsigned matches=0;for(auto const& v:catalog.voices)if(v.label==candidate.voice.preferred)++matches;return matches==1;}
public:
 Gate(Store& s,std::function<void()> invalidate,std::function<bool(Preferences const&)> configure):store_(s),invalidate_(std::move(invalidate)),configure_(std::move(configure)){}
 bool blocked()const{return blocked_;}bool effect_ready()const{return effect_ready_;}std::optional<Preferences> current()const{return current_;}
 // Invoke at real storage/provider/capability loss, not on renderer redraw.
 // A lost proof is not an implicit re-enable when the provider reappears.
 bool capabilities_current(Capabilities const& caps){if(blocked_||!current_||!effect_ready_)return false;const auto& p=*current_;if(!caps.writable||(p.voice.read_button&&(!caps.read||!provider(caps,p.voice.engine)))||((p.sound||p.clippySound)&&!caps.sound)||(p.voice.automatic&&(!caps.automatic||!provider(caps,p.voice.engine)))){blocked_=true;stop();return false;}return true;}
 // Only dedicated verified native settings scope, never ordinary legacy
 // cosmetics/auto flags. Absent record uses safe already-created defaults
 // (the UI/user may later explicitly enable actual available audio effects).
 bool initialize(Preferences defaults,Capabilities const& caps){if(current_||blocked_||!valid(defaults)||!caps.writable)return false;try{auto r=store_.load_verified();if(r){if(!r->verified_native_record||!r->verified_activation_epoch||!valid(r->audio)){blocked_=true;stop();return false;}current_=r->audio;record_exists_=true;}else{defaults.sound=defaults.clippySound=defaults.voice.automatic=false;current_=std::move(defaults);}if((current_->voice.automatic&&(!caps.automatic||!provider(caps,current_->voice.engine)))||((current_->sound||current_->clippySound)&&!caps.sound)){stop();return false;}return configure_current();}catch(...){blocked_=true;stop();return false;}}
 Result apply(Intent intent,Preferences requested,Capabilities const& caps,dotty_voice_host::CatalogProof const& catalog,uint64_t now,std::function<ControlScope()> actual){
  if(blocked_)return Result::blocked;if(!current_||!now)return Result::unavailable;
  if(!intent.native_gesture||intent.native_gesture<=gesture_high_||intent.native_gesture>9007199254740991ULL)return Result::denied;gesture_high_=intent.native_gesture;
  ControlScope source;try{source=actual();}catch(...){return Result::denied;}
  if(!eligible_intent(source,intent.surface)||source!=intent.scope||source.global_revision<global_high_||requested.revision!=source.global_revision||requested.voice.revision!=requested.revision||!valid(requested))return Result::denied;global_high_=source.global_revision;
  if(intent.surface==Surface::bubble_auto){auto only=requested;only.voice.automatic=current_->voice.automatic;if(!same_audio(only,*current_)||(intent.explicit_enable&~auto_read))return Result::denied;}
  const bool was_ready=effect_ready_;const bool revoking=(enabled(*current_)&~enabled(requested))!=0;
  if(revoking)stop(); // Cancel even if the durable write or new provider is unavailable.
  auto reject=[&](Result reason){if(revoking){blocked_=true;return Result::blocked;}return reason;};
  if(blocked_||!was_ready||!caps.writable)return reject(Result::unavailable);
  if(intent.explicit_enable&~7u)return reject(Result::denied);
  const uint32_t newly=enabled(requested)&~enabled(*current_);if((newly&intent.explicit_enable)!=newly||(intent.explicit_enable&~enabled(requested)))return reject(Result::denied);
  if((newly&(normal_sound|clippy_sound))&&!caps.sound)return reject(Result::unavailable);if((newly&auto_read)&&(!caps.automatic||!provider(caps,requested.voice.engine)))return reject(Result::unavailable);
  if(requested.voice.engine!=current_->voice.engine&&!provider(caps,requested.voice.engine))return reject(Result::unavailable);
  if((requested.voice.preferred!=current_->voice.preferred||requested.voice.engine!=current_->voice.engine)&&requested.voice.engine!=1&&requested.voice.engine!=3&&!label_ok(requested,caps,catalog,current_->revision,now))return reject(Result::unavailable);
  // Non-audio global revision (resize/theme/position) leaves semantic audio
  // revision and in-flight utterance unchanged. No write or device start.
  if(same_audio(requested,*current_))return Result::unchanged;
  if(current_->revision==9007199254740991ULL){blocked_=true;stop();return Result::blocked;}
  const auto expected=record_exists_?current_->revision:0;requested.revision=requested.voice.revision=current_->revision+1;
  // Stop old generation immediately, especially explicit revocation. Never
  // fall back to an old enabled record after failed/uncertain readback.
  if(!revoking)stop();if(blocked_)return Result::blocked;
  try{const auto outcome=store_.commit(expected,requested);if(outcome!=Commit::committed){blocked_=true;return Result::blocked;}auto read=store_.load_verified();if(!read||!read->verified_native_record||!read->verified_activation_epoch||!exact_record(read->audio,requested)){blocked_=true;return Result::blocked;}current_=std::move(read->audio);record_exists_=true;
   if(actual()!=source||!eligible_intent(source,intent.surface)){blocked_=true;return Result::stored_not_active;}if(!configure_current()){blocked_=true;stop();return Result::stored_not_active;}return Result::saved;
  }catch(...){blocked_=true;stop();return Result::blocked;}
 }
};
}
