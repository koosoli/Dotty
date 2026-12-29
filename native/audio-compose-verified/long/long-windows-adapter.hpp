#pragma once
#include "stream-host.hpp"
namespace dotty_sapi_long {
// Private adapter bridging verified DSR2 StreamHost into same generation-owned
// provider scheduler. DSR1 remains unchanged for <=512-unit segments. One
// private increasing worker token per utterance; outer reply generation mapping
// remains held until exact worker/sink drain. Same trusted actor thread only.
class LongWindowsAdapter final:public dotty_tts::LongWindowsWorker {
 StreamHost stream_;uint64_t next_{0x200000000ULL},reply_owner_{};bool submitted_{};
public:
 LongWindowsAdapter(Pipe& p,AudioSink& sink):stream_(p,sink){}
 bool start(uint64_t reply,const Voice& v,std::span<const uint16_t> text,uint32_t timeout,uint64_t now,std::function<bool()> permit)override{
  if(owned()||!reply||!permit||next_>=9007199254740991ULL||text.size()<=512||text.size()>12000||!timeout||timeout>1200000)return false;
  submitted_=false;reply_owner_=reply;const auto token=++next_;if(!stream_.begin(token,v,text,Cap,timeout,now,true,std::move(permit))){if(!stream_.owner())reply_owner_=0;return false;}return true;
 }
 Status step(uint64_t now,bool fresh)override{if(!owned())return Status::idle;const auto result=stream_.tick(now,fresh);submitted_=submitted_||stream_.submitted()||result==Status::complete||result==Status::partial;if(!stream_.owner())reply_owner_=0;return result;}
 void cancel()override{if(owned()){submitted_=submitted_||stream_.submitted();auto result=stream_.cancel();if(result==Status::partial)submitted_=true;if(!stream_.owner())reply_owner_=0;}}
 bool owned()const override{return reply_owner_&&stream_.owner();}bool submitted()const override{return submitted_;}
};
}
