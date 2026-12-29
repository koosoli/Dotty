#pragma once
#include "reply-audio.hpp"
namespace dotty_reply_audio {
// Integration seam to actual generation-owned TTS host. `Normalize` is host
// supplied, exact old normalization/segmentation proof required. Until wired,
// fail closed. No renderer may provide arbitrary parts or voice labels.
// This wrapper is invoked on same actor thread as memory workers and sink.
struct SpeechReadStamp {uint64_t ticket{},revision{};uint32_t route{},sequence{};std::wstring message;friend bool operator==(SpeechReadStamp const&,SpeechReadStamp const&)=default;};
class NativeSpeechPort final:public SpeechPort {
public:
 using Normalize=std::function<std::optional<std::vector<dotty_voice_host::U16>>(std::wstring_view,const dotty_voice_host::VoiceSettings&)>;
private:
 dotty_tts::Host& host_;Normalize normalize_;std::optional<SpeechReadStamp> stamp_;bool official_taken_{};
 bool exact(const ReplyLifecycle& life,Owner o,uint64_t revision)const{return stamp_&&safe(o)&&!o.busy&&host_.ticket()==stamp_->ticket&&revision==stamp_->revision&&life.fresh()&&life.has_reply()&&life.generation()==stamp_->route&&life.sequence()==stamp_->sequence&&life.id()==stamp_->message;}
 void release(){if(!host_.ticket()){stamp_.reset();official_taken_=false;}}
public:
 NativeSpeechPort(dotty_tts::Host& h,Normalize n):host_(h),normalize_(std::move(n)){}
 bool active()const override{return host_.ticket()!=0;}
 bool begin(const SpeechIntent& i,uint64_t now)override{if(i.id.empty()||i.id.size()>512||i.text.empty()||i.text.size()>12000||active()||!i.voice.revision)return false;
  try{std::optional<std::vector<dotty_voice_host::U16>> parts;
   // Official provider's existing native Host only uses phase and ownership;
   // do not send user content to local renderer or add a replacement voice.
   if(i.voice.engine==3)parts=std::vector<dotty_voice_host::U16>{{111,102,102,105,99,105,97,108}};
   else if(normalize_)parts=normalize_(i.text,i.voice);
   if(!parts||!host_.begin(i.voice,i.route,i.sequence,i.gesture,i.mode,i.flags,std::move(*parts),now))return false;
   stamp_=SpeechReadStamp{host_.ticket(),i.voice.revision,i.route,i.sequence,std::wstring(i.id)};official_taken_=false;return true;
  }catch(...){if(host_.ticket())host_.cancel();return false;}}
 Status tick(const ReplyLifecycle& life,Owner o,uint64_t revision,const dotty_voice_host::CatalogProof& catalog,uint64_t now){if(!active()){release();return Status::idle;}
   auto status=host_.step(revision,exact(life,o,revision),catalog,now);release();return status;}
 // Called only when Host emitted official_delegate and exact official selected
 // route adapter is verified. Sole one-use native lease, message ID never from
 // local renderer or arbitrary DOM text. Host owns exact current script action.
 std::optional<SpeechReadStamp> claim_official(const ReplyLifecycle& life,Owner o,uint64_t revision){if(official_taken_||!exact(life,o,revision)||!host_.claim_official(revision,true))return {};official_taken_=true;return stamp_;}
 Status official_closed(SpeechReadStamp const& supplied,const ReplyLifecycle& life,Owner o,uint64_t revision,bool verified_exact_settlement){if(!stamp_||*stamp_!=supplied||!official_taken_||!verified_exact_settlement)return Status::pending;
  const auto status=host_.official_settled(supplied.ticket,revision,exact(life,o,revision),true);release();return status;}
 void stop()override{if(active())host_.cancel();release();}
};
}
