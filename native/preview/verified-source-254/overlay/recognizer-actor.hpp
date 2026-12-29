#pragma once
#include "mic-coordinator.hpp"
#include <condition_variable>
#include <mutex>
#include <thread>
#include <chrono>
namespace dotty_mic_host {
// Every backend call on the same dedicated actor thread. Actual SAPI backend
// may initialize its own MTA there, never inside WebView2 owner STA.
struct RecognizerBackend {virtual ~RecognizerBackend()=default;virtual int prepare(uint64_t,const RecognizerSpec&)=0;virtual int start(uint64_t,unsigned)=0;virtual int poll(uint64_t,U16&)=0;virtual int close(uint64_t)=0;virtual uint64_t owned()const=0;};
class CRecognizerBackend:public RecognizerBackend {
public:
 int prepare(uint64_t owner,const RecognizerSpec& s)override{return dotty_rec_prepare(owner,1,s.locally_vetted?1u:0u,s.token.data(),s.token.size(),s.locale.data(),s.locale.size());}
 int start(uint64_t owner,unsigned remaining)override{return dotty_rec_start(owner,1,1,remaining);}
 int poll(uint64_t owner,U16& text)override{return dotty_rec_poll(owner,text.data(),text.size());}
 int close(uint64_t owner)override{return dotty_rec_close(owner);}
 uint64_t owned()const override{return dotty_rec_owned();}
};
struct NativeStartHooks {std::function<bool(uint64_t,unsigned)> authorize;std::function<void(uint64_t)> revoke;};
class RecognizerActor final:public RecognizerPort {
 struct Command {RecOp op;uint64_t owner;RecognizerSpec spec;unsigned remaining{};std::chrono::steady_clock::time_point deadline{};};
 RecognizerBackend& backend_;NativeStartHooks hooks_;mutable std::mutex lock_;std::condition_variable cv_;std::optional<Command> command_;std::optional<RecEvent> event_;std::thread thread_;
 uint64_t claimed_=0;bool running_=false,closing_=false,exit_=false;
 static void clear_command(Command& c){wipe(c.spec.token);wipe(c.spec.locale);}
 void clear_event(){if(event_){wipe(event_->text);event_.reset();}}
 bool queue(RecOp op,uint64_t owner,RecognizerSpec spec={},unsigned remaining=0){std::lock_guard g(lock_);if(exit_||running_||command_||event_||closing_||!owner||((op==RecOp::prepare)?claimed_!=0:claimed_!=owner))return false;
  if(op==RecOp::prepare)claimed_=owner;command_=Command{op,owner,std::move(spec),remaining,std::chrono::steady_clock::now()+std::chrono::milliseconds(remaining)};cv_.notify_one();return true;}
 void run(){for(;;){Command c;{std::unique_lock g(lock_);cv_.wait(g,[&]{return exit_||command_.has_value();});if(exit_&&!command_)return;c=std::move(*command_);command_.reset();running_=true;}
   RecEvent e{c.op,c.owner,DOTTY_REC_ERROR,false,{}};
   try{switch(c.op){case RecOp::prepare:e.result=backend_.prepare(c.owner,c.spec);break;case RecOp::start:{const auto left=std::chrono::duration_cast<std::chrono::milliseconds>(c.deadline-std::chrono::steady_clock::now()).count();e.result=left<=0?DOTTY_REC_TIMEOUT:backend_.start(c.owner,static_cast<unsigned>(left>static_cast<int64_t>(c.remaining)?static_cast<int64_t>(c.remaining):left));break;}
     case RecOp::poll:e.text.resize(DOTTY_REC_MAX_TEXT);e.result=backend_.poll(c.owner,e.text);if(e.result<=0||e.result>static_cast<int>(e.text.size()))wipe(e.text);else e.text.resize(static_cast<size_t>(e.result));break;
     case RecOp::close:{const auto actual=backend_.owned();e.result=actual==0?DOTTY_REC_CLOSED:actual==c.owner?backend_.close(c.owner):DOTTY_REC_QUARANTINE;break;}}
     e.physical_owned=backend_.owned()!=0;
   }catch(...){e.result=DOTTY_REC_QUARANTINE;e.physical_owned=true;wipe(e.text);}clear_command(c);
   {std::lock_guard g(lock_);running_=false;
    if(closing_&&c.op!=RecOp::close){wipe(e.text);command_=Command{RecOp::close,c.owner,{},0};cv_.notify_one();}
    else{if(c.op==RecOp::close)closing_=false;event_=std::move(e);}
   }
  }}
public:
 explicit RecognizerActor(RecognizerBackend& b,NativeStartHooks hooks={}):backend_(b),hooks_(std::move(hooks)){thread_=std::thread([this]{run();});}
 RecognizerActor(const RecognizerActor&)=delete;RecognizerActor& operator=(const RecognizerActor&)=delete;
 // Host must keep object alive until exact drained; never detach an actor with
 // a potentially open device, never terminate a thread or silently claim stop.
 ~RecognizerActor(){if(!shutdown())std::terminate();}
 bool prepare(uint64_t owner,const RecognizerSpec& spec)override{return locale_ok(spec)&&queue(RecOp::prepare,owner,spec);}
 bool start(uint64_t owner,unsigned remaining)override{if(!remaining||remaining>18000)return false;try{if(hooks_.authorize&&!hooks_.authorize(owner,remaining))return false;}catch(...){return false;}if(queue(RecOp::start,owner,{},remaining))return true;try{if(hooks_.revoke)hooks_.revoke(owner);}catch(...){}return false;}
 bool poll(uint64_t owner)override{return queue(RecOp::poll,owner);}
 bool close(uint64_t owner)override{try{if(hooks_.revoke)hooks_.revoke(owner);}catch(...){}std::lock_guard g(lock_);if(exit_||!owner||claimed_!=owner)return false;if(closing_)return true;
  if(event_&&event_->op==RecOp::close&&event_->result==DOTTY_REC_CLOSED&&!event_->physical_owned)return true;
  clear_event();closing_=true;if(command_){clear_command(*command_);command_.reset();}
  if(!running_){command_=Command{RecOp::close,owner,{},0};cv_.notify_one();}return true;}
 uint64_t owned()const override{std::lock_guard g(lock_);return claimed_;}
 std::optional<RecEvent> take()override{std::lock_guard g(lock_);if(!event_)return std::nullopt;auto e=std::move(event_);event_.reset();if(e->op==RecOp::close&&e->result==DOTTY_REC_CLOSED&&!e->physical_owned&&e->owner==claimed_)claimed_=0;return e;}
 bool shutdown(){std::unique_lock g(lock_);if(!thread_.joinable())return true;if(claimed_||running_||command_||event_)return false;exit_=true;cv_.notify_one();g.unlock();thread_.join();return true;}
};
}
