#pragma once
#include "tts-session.hpp"
#include <array>
extern "C" {
uint32_t sapi_stream_init(uint64_t*,size_t,uint64_t,uint64_t);
uint32_t sapi_stream_header(uint64_t*,size_t,const uint8_t*,size_t);
uint32_t sapi_stream_packet(uint64_t*,size_t,const uint8_t*,size_t);
uint32_t sapi_stream_ack(uint64_t*,size_t,uint64_t,uint64_t,uint64_t);
uint32_t sapi_stream_end(uint64_t*,size_t,const uint8_t*,size_t);
uint32_t sapi_stream_finish(uint64_t*,size_t,uint64_t,uint32_t);
uint32_t sapi_stream_cancel(uint64_t*,size_t,uint64_t);
int dotty_stream_job_start(const uint8_t*,size_t,unsigned);
int dotty_stream_job_read(uint64_t,uint8_t*,size_t);
int dotty_stream_job_cancel(uint64_t);
uint64_t dotty_stream_job_owned(void);
}
namespace dotty_sapi_long {
using namespace dotty_tts;
constexpr uint32_t Cap=52920000,Packet=65536;
struct Pipe {virtual ~Pipe()=default;virtual int start(Bytes,uint32_t)=0;virtual int read(uint64_t,std::span<uint8_t>)=0;virtual int cancel(uint64_t)=0;virtual uint64_t owned()const=0;};
class NativePipe final:public Pipe{
public:int start(Bytes frame,uint32_t timeout)override{return dotty_stream_job_start(frame.data(),frame.size(),timeout);}int read(uint64_t owner,std::span<uint8_t> b)override{return dotty_stream_job_read(owner,b.data(),b.size());}int cancel(uint64_t owner)override{return dotty_stream_job_cancel(owner);}uint64_t owned()const override{return dotty_stream_job_owned();}};
inline void put64(Vec& f,size_t p,uint64_t x){put32(f,p,static_cast<uint32_t>(x));put32(f,p+4,static_cast<uint32_t>(x>>32));}
inline std::optional<Vec> request(uint64_t owner,const Voice& v,std::span<const uint16_t> text,uint32_t cap){
 if(!owner||owner>9007199254740991ULL||v.label.empty()||v.label.size()>256||v.locale.empty()||v.locale.size()>64||text.empty()||text.size()>12000||!utf16_valid(v.label,false)||!utf16_valid(v.locale,false)||!utf16_valid(text,true)||cap<2||cap>Cap||cap%2)return {};
 Vec f(32+2*(v.label.size()+v.locale.size()+text.size()));f[0]=68;f[1]=83;f[2]=82;f[3]=50;put16(f,4,static_cast<uint16_t>(v.label.size()));put16(f,6,static_cast<uint16_t>(v.locale.size()));put16(f,8,static_cast<uint16_t>(text.size()));put16(f,10,0);put16(f,12,100);put16(f,14,1);put32(f,16,cap);put32(f,20,0);put64(f,24,owner);
 size_t pos=32;for(auto u:{std::span<const uint16_t>(v.label),std::span<const uint16_t>(v.locale),text})for(auto c:u){put16(f,pos,c);pos+=2;}return f;
}
// All operations on single dedicated host worker actor, never WebView/UI STA.
// Own exact trusted voice/generation already admitted by main TTS gate. No
// arbitrary executable/path/PCM/voice from web messages. Fake-only fixture.
class StreamHost {
 enum class Stage{idle,header,packet_header,payload,write,settle,stopping};
 Pipe& pipe_;AudioSink& sink_;std::array<uint64_t,7> gate_{};Vec frame_;size_t filled_{};uint64_t owner_{},ownerHigh_{},deadline_{},last_{};Stage stage_=Stage::idle;Status terminal_=Status::unavailable;
 bool started_sink_{},submitted_{},eof_{},drained_{};std::function<bool()> permit_sink_;
 bool size(size_t n){if(n>Packet+20)return false;erase(frame_);frame_.resize(n);filled_=0;return true;}
 bool fill(){if(filled_>=frame_.size())return true;const auto n=pipe_.read(owner_,std::span<uint8_t>(frame_).subspan(filled_));if(n<0||static_cast<size_t>(n)>frame_.size()-filled_){fail();return false;}filled_+=static_cast<unsigned>(n);return filled_==frame_.size();}
 Status complete(Status s){if(pipe_.owned()||sink_.owned())return Status::quarantine;erase(frame_);filled_=0;owner_=0;stage_=Stage::idle;gate_.fill(0);permit_sink_=nullptr;started_sink_=submitted_=eof_=drained_=false;return s;}
 Status stop(Status s){if(stage_!=Stage::stopping){terminal_=s;stage_=Stage::stopping;sapi_stream_cancel(gate_.data(),gate_.size(),owner_);erase(frame_);filled_=0;}if(pipe_.owned()==owner_)pipe_.cancel(owner_);if(sink_.owned()==owner_)sink_.cancel(owner_);return complete(terminal_);}
 Status fail(){return stop(submitted_?Status::partial:Status::unavailable);}
 bool magic(std::string_view m)const{return frame_.size()>=4&&m.size()==4&&std::equal(m.begin(),m.end(),frame_.begin());}
public:
 StreamHost(Pipe& p,AudioSink& s):pipe_(p),sink_(s){}
 uint64_t owner()const{return owner_;}bool submitted()const{return submitted_;}
 bool begin(uint64_t owner,const Voice& voice,std::span<const uint16_t> text,uint32_t cap,uint32_t timeout,uint64_t now,bool verified_generation_and_voice,std::function<bool()> permit_sink={}){if(owner_||owner<=ownerHigh_||pipe_.owned()||sink_.owned()||!verified_generation_and_voice||!timeout||timeout>1200000||now>UINT64_MAX-timeout)return false;auto f=request(owner,voice,text,cap);if(!f||!sapi_stream_init(gate_.data(),gate_.size(),owner,cap))return false;
  owner_=owner;ownerHigh_=owner;permit_sink_=std::move(permit_sink);deadline_=now+timeout;last_=now;stage_=Stage::header;size(32);auto r=pipe_.start(*f,timeout);erase(*f);if(r!=1||pipe_.owned()!=owner_){fail();return false;}return true;}
 Status tick(uint64_t now,bool current_generation){if(!owner_)return Status::idle;if(stage_==Stage::stopping)return stop(terminal_);if(!current_generation||now<last_||now>=deadline_)return stop(Status::cancelled);last_=now;
  if(stage_==Stage::header){if(!fill())return owner_?Status::pending:terminal_;if(!sapi_stream_header(gate_.data(),gate_.size(),frame_.data(),frame_.size())||!size(20))return fail();stage_=Stage::packet_header;return Status::pending;}
  if(stage_==Stage::packet_header){if(!fill())return owner_?Status::pending:terminal_;if(magic("PCM2")){const auto n=le32(frame_,8);if(n<2||n>Packet||n%2||n>gate_[3]-gate_[4])return fail();frame_.resize(20+n);stage_=Stage::payload;return Status::pending;}
   if(!magic("END2")||!sapi_stream_end(gate_.data(),gate_.size(),frame_.data(),frame_.size())||!started_sink_||sink_.owned()!=owner_||sink_.end(owner_)!=0)return fail();erase(frame_);stage_=Stage::settle;return Status::pending;}
  if(stage_==Stage::payload){if(!fill())return owner_?Status::pending:terminal_;if(!sapi_stream_packet(gate_.data(),gate_.size(),frame_.data(),frame_.size()))return fail();if(!started_sink_){if((permit_sink_&&!permit_sink_())||sink_.owned()||sink_.open(owner_,22050)!=1)return fail();started_sink_=true;}stage_=Stage::write;return Status::pending;}
  if(stage_==Stage::write){if(sink_.owned()!=owner_||!gate_[6])return fail();const auto offset=frame_.size()-static_cast<size_t>(gate_[6]);const auto n=sink_.write(owner_,gate_[5]/2,Bytes(frame_).subspan(offset));if(n<0||static_cast<uint64_t>(n)>gate_[6]/2)return fail();if(n>0)submitted_=true;if(!sapi_stream_ack(gate_.data(),gate_.size(),owner_,gate_[5],static_cast<uint64_t>(n)*2))return fail();if(!gate_[6]){size(20);stage_=Stage::packet_header;}return Status::pending;}
  if(stage_==Stage::settle){if(!eof_){uint8_t extra=0;auto n=pipe_.read(owner_,std::span<uint8_t>(&extra,1));if(n==-5&&pipe_.owned()==0)eof_=true;else if(n!=0)return fail();}
   if(!drained_){if(sink_.owned()!=owner_)return fail();auto n=sink_.poll(owner_);if(n==2&&sink_.owned()==0)drained_=true;else if(n!=0)return fail();}
   if(!eof_||!drained_)return Status::pending;if(!sapi_stream_finish(gate_.data(),gate_.size(),owner_,7))return fail();return complete(Status::complete);}
  return fail();
 }
 Status cancel(){return owner_?stop(Status::cancelled):Status::idle;}
};
}
