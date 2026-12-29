#pragma once
// Local settings voice preview, never assistant content or remote route proof.
// Calls the same generation-owned Host, sharing the *same* workers and sink;
// only dedicated audio actor may construct/start. Actual factory disabled.
#include "tts-session.hpp"
namespace dotty_voice_sample {
using namespace dotty_tts;
struct Scope{uint64_t session{},generation{},focus{},layout{},revision{};bool exact{},visible{},foreground{},settings{},call{},dictation{},modal{},quitting{};friend bool operator==(Scope const&,Scope const&)=default;};
inline bool eligible(Scope const& s){return s.session&&s.generation&&s.focus&&s.layout&&s.revision&&s.exact&&s.visible&&s.foreground&&s.settings&&!s.call&&!s.dictation&&!s.modal&&!s.quitting;}
struct Candidate{uint32_t engine{},language{};U16 preferred;};
inline U16 units(std::u16string_view text){return U16(text.begin(),text.end());}
inline U16 fixed_text(uint32_t language){return language==1?units(u"Hallo. Dies ist Test Nummer 42."):units(u"Hello. This is test number 42.");}
class Port {
 Host host_;std::optional<Scope> scope_;uint64_t gesture_high_{},sequence_{};
 static constexpr uint64_t MaxSafe=9007199254740991ULL;
 void release(){if(!host_.ticket())scope_.reset();}
public:
 Port(WindowsWorker& w,NanoWorker& n,AudioSink& sink,PinFactory pin=nullptr):host_(w,n,sink,pin){}
 bool active()const{return host_.ticket()!=0;}
 Status stop(){auto s=host_.cancel();release();return s;}
 // This gesture is consumed already by exact visible native settings hardware
 // gate. It cannot be reused after a rejection or used to start a real reply.
 // `other_audio_active` is actual same-thread Bridge/Host ownership, not IPC.
 bool begin(Scope const& scope,Candidate const& c,uint64_t gesture,bool other_audio_active,CatalogProof const& catalog,uint64_t now){
  if(!gesture||gesture<=gesture_high_||gesture>MaxSafe)return false;gesture_high_=gesture;
  if(!eligible(scope)||!now||scope.session>MaxSafe||scope.generation>MaxSafe||scope.revision>MaxSafe||sequence_==MaxSafe)return false;
  // Original sample button clicks while playing toggle stop, not replay.
  if(active()){stop();return true;}if(other_audio_active||c.engine>2||c.language>1||c.preferred.size()>160||(!c.preferred.empty()&&!utf16_valid(c.preferred,false)))return false;
  // Explicit selected label must be present in current trusted local catalog,
  // never launch arbitrary/unknown text as provider name. Empty selects default.
  if(c.engine!=1&&!c.preferred.empty()){
   if(catalog.revision!=scope.revision||now>=catalog.expires)return false;unsigned matches=0;for(auto const& v:catalog.voices)if(v.label==c.preferred)++matches;if(matches!=1)return false;
  }
  VoiceSettings prefs{c.engine,c.language,false,true,c.preferred,scope.revision};
  // Local sample gate identity is the local native session, NOT selected Dot
  // remote route, and never forwarded to any WebView official action. Fixed
  // localized phrase exactly from e43a28d, read button setting irrelevant.
  if(!host_.begin(prefs,scope.session,++sequence_,gesture,1,5,{fixed_text(c.language)},now))return false;
  scope_=scope;return true;
 }
 Status tick(Scope const& current,CatalogProof const& catalog,uint64_t now){if(!active()){release();return Status::idle;}if(!scope_||!eligible(current)||*scope_!=current)return stop();auto s=host_.step(current.revision,true,catalog,now);if(s==Status::official_delegate){stop();return Status::unavailable;}release();return s;}
};
}
