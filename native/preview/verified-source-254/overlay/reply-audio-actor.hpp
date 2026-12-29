#pragma once
#include "native-speech-port.hpp"
#include "voice-sample-port.hpp"
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
#include <chrono>
#include <stdexcept>
namespace dotty_reply_audio {
// Values constructed ONLY by privileged native UI owner after authoritative
// ReplyLifecycle observation, exact local gesture and accepted settings. Never
// expose this ABI from raw WebMessage or arbitrary assistant text. A snapshot
// carries only current accepted reply, no history, credentials or profile data.
struct AudioSnapshot{uint64_t serial{},observed{},local_owner{},local_generation{};ReplyLifecycle life;Outcome outcome;Owner owner;Preferences prefs;uint64_t local_focus{},local_layout{};};
struct GestureBinding{uint64_t local_owner{},local_generation{},settings_revision{};uint32_t route{},sequence{};uint64_t focus{},layout{};friend bool operator==(GestureBinding const&,GestureBinding const&)=default;};
struct AudioStatus{uint64_t serial{};bool local_speaking{},sound_active{},pending{},fault{},stopping{};Status state=Status::idle;bool official_pending{};};
struct AudioActorBackend {
 virtual ~AudioActorBackend()=default;
 virtual bool apply(const AudioSnapshot&,uint64_t)=0;
 virtual bool manual(const AudioSnapshot&,Owner,uint64_t)=0;
 virtual bool preview(Owner,Preset,unsigned)=0;
 virtual bool voice_sample(const AudioSnapshot&,Owner,dotty_voice_sample::Candidate const&,uint64_t){return false;}
 virtual void stop()=0;
 virtual void tick(const AudioSnapshot*,uint64_t)=0;
 virtual bool drained()const=0;
 virtual bool needs_tick()const=0;
 virtual AudioStatus status()const=0;
 virtual std::optional<SpeechReadStamp> take_official()=0;
 virtual void settled(const SpeechReadStamp&,bool)=0;
};
// Actor factory creates all real platform adapters *on actor thread*. Host UI
// never instantiates SAPI/WASAPI or calls synchronous process startup directly.
// This candidate tested with fake backend only. Actual device factory disabled.
struct ThreadHooks{std::function<bool()> enter;std::function<void()> leave;};
class AudioActor final {
 enum class Kind{snapshot,manual,preview,settlement,voice_sample};
 struct Command{Kind kind;std::optional<AudioSnapshot> snapshot;Owner owner;Preset preset=Preset::pop;unsigned volume{};std::optional<SpeechReadStamp> stamp;bool verified{};GestureBinding binding;std::optional<dotty_voice_sample::Candidate> sample;};
 std::function<std::unique_ptr<AudioActorBackend>()> factory_;std::function<uint64_t()> clock_;ThreadHooks hooks_;
 mutable std::mutex lock_;std::condition_variable cv_;std::deque<Command> queue_;std::thread thread_;
 uint64_t latest_serial_{},gesture_{};bool stop_requested_{},invalidate_requested_{},finishing_{},done_{},fault_{},in_flight_{true},backend_drained_{};AudioStatus status_{};std::optional<SpeechReadStamp> lease_;
 static constexpr size_t MaxQueue=8;
 static bool bounded(const AudioSnapshot& s){return s.serial&&s.observed&&((s.local_owner&&s.local_generation)||(!s.local_owner&&!s.local_generation&&!s.owner.foreground_local&&!s.owner.reply_panel&&!s.owner.settings_panel))&&(s.life.generation()||(!s.owner.exact_remote&&!s.life.has_reply()))&&s.life.id().size()<=512&&s.life.text(true).size()<=12000&&s.prefs.revision&&s.prefs.voice.revision==s.prefs.revision;}
 bool gesture(Owner o){if(!o.foreground_local||!o.trusted_gesture||!o.gesture||o.gesture<=gesture_||o.gesture>9007199254740991ULL)return false;gesture_=o.gesture;return true;}
 void drop_pending(){for(auto it=queue_.begin();it!=queue_.end();)if(it->kind!=Kind::settlement)it=queue_.erase(it);else ++it;}
 bool push(Command c){if(finishing_||done_||fault_)return false;if(queue_.size()>=MaxQueue){drop_pending();stop_requested_=true;fault_=true;cv_.notify_one();return false;}queue_.push_back(std::move(c));cv_.notify_one();return true;}
 uint64_t now()const{try{return clock_?clock_():0;}catch(...){return 0;}}
 static GestureBinding binding(AudioSnapshot const& s){return {s.local_owner,s.local_generation,s.prefs.revision,s.life.generation(),s.life.sequence(),s.local_focus,s.local_layout};}
 static Owner rechecked(Owner current,Owner gesture){current.gesture=gesture.gesture;current.trusted_gesture=gesture.trusted_gesture;return current;}
 static bool fresh(AudioSnapshot const& s,uint64_t t){return t&&t>=s.observed&&t-s.observed<=6000;}
 void publish(AudioActorBackend& b,uint64_t serial,bool stopping){std::lock_guard g(lock_);status_=b.status();if(status_.fault&&!fault_){fault_=true;drop_pending();stop_requested_=true;}status_.serial=serial;status_.fault=status_.fault||fault_;status_.stopping=stopping;backend_drained_=b.drained();in_flight_=false;
  if(auto x=b.take_official()){if(lease_){fault_=true;drop_pending();stop_requested_=true;status_.fault=true;}else lease_=std::move(x);}cv_.notify_all();}
 void run(){
  // Native Blood runtime lease belongs to actor thread, not the STA creator.
  // Destruction order: backend and all platform adapters before runtime leave.
  struct ThreadLease{ThreadHooks const& hooks;bool entered{};~ThreadLease(){if(entered&&hooks.leave)try{hooks.leave();}catch(...){std::terminate();}}} lease{hooks_};
  std::unique_ptr<AudioActorBackend> backend;try{if(bool(hooks_.enter)!=bool(hooks_.leave))throw std::runtime_error("incomplete audio runtime thread lease");lease.entered=hooks_.enter?hooks_.enter():false;if(!hooks_.enter||lease.entered)backend=factory_?factory_():nullptr;}catch(...){}
  if(!backend){std::lock_guard g(lock_);fault_=done_=status_.fault=true;cv_.notify_all();return;}
  std::optional<AudioSnapshot> current;bool stopping=false;uint64_t last=0;
  for(;;){std::optional<Command> command;bool stop=false,finish=false,invalid=false,faulted=false;
   {std::unique_lock g(lock_);if(!stop_requested_&&queue_.empty()&&!finishing_){if(backend->needs_tick()||stopping)cv_.wait_for(g,std::chrono::milliseconds(25),[&]{return stop_requested_||!queue_.empty()||finishing_;});else cv_.wait(g,[&]{return stop_requested_||!queue_.empty()||finishing_;});}
    in_flight_=true;backend_drained_=false;stop=std::exchange(stop_requested_,false);invalid=std::exchange(invalidate_requested_,false);finish=finishing_;faulted=fault_;if(!queue_.empty()){command=std::move(queue_.front());queue_.pop_front();}}
   if(invalid||finish||faulted)current.reset();if(faulted)stop=true;const auto t=now();if(!t||t<last){stop=true;std::lock_guard g(lock_);fault_=true;}else last=t;
   if(current&&!fresh(*current,t)){stop=true;current.reset();}
   try{
    if(stop||finish){backend->stop();stopping=true;}
    if(command&&(!faulted||command->kind==Kind::settlement)){switch(command->kind){case Kind::snapshot:{auto next=std::move(command->snapshot);if(!finish&&next&&fresh(*next,t)){if(current&&next->life.generation()!=current->life.generation()){backend->stop();stopping=true;}
      if(!stopping||backend->drained()){stopping=false;current=std::move(next);if(!backend->apply(*current,t)){backend->stop();stopping=true;}}else{current=std::move(next);current->outcome.change=Change::none;}}
      break;}
     case Kind::manual:if(!finish&&!stopping&&current&&fresh(*current,t)&&binding(*current)==command->binding&&current->owner.reply_panel&&current->owner.foreground_local)backend->manual(*current,rechecked(current->owner,command->owner),t);break;
     case Kind::preview:if(!finish&&!stopping&&current&&fresh(*current,t)&&binding(*current)==command->binding&&current->owner.settings_panel&&current->owner.foreground_local)backend->preview(rechecked(current->owner,command->owner),command->preset,command->volume);break;
     case Kind::voice_sample:if(!finish&&!stopping&&current&&fresh(*current,t)&&binding(*current)==command->binding&&current->local_focus&&current->local_layout&&current->owner.settings_panel&&current->owner.foreground_local&&command->sample)backend->voice_sample(*current,rechecked(current->owner,command->owner),*command->sample,t);break;
     case Kind::settlement:if(command->stamp)backend->settled(*command->stamp,command->verified);break;}}
    if(stopping||finish){backend->stop();backend->tick(nullptr,t);if(backend->drained())stopping=false;}
    else backend->tick(current&&fresh(*current,t)?&*current:nullptr,t);
    publish(*backend,current?current->serial:0,stopping);
   }catch(...){try{backend->stop();}catch(...){}stopping=true;std::lock_guard g(lock_);fault_=true;drop_pending();stop_requested_=true;status_.fault=true;status_.stopping=true;backend_drained_=false;in_flight_=false;}
   if(finish&&backend->drained()){std::lock_guard g(lock_);if(queue_.empty()&&!lease_){backend.reset();done_=true;cv_.notify_all();return;}}
   // During shutdown/quarantine with no queued settlement, bound polling rather
   // than spin. Actual driver/official stop may require owner response.
   if(finish)std::this_thread::sleep_for(std::chrono::milliseconds(25));
  }
 }
public:
 AudioActor(std::function<std::unique_ptr<AudioActorBackend>()> f,std::function<uint64_t()> clock,ThreadHooks hooks={}):factory_(std::move(f)),clock_(std::move(clock)),hooks_(std::move(hooks)){thread_=std::thread([this]{run();});}
 AudioActor(const AudioActor&)=delete;AudioActor& operator=(const AudioActor&)=delete;
 ~AudioActor(){if(!join_if_drained())std::terminate();}
 bool snapshot(AudioSnapshot s){std::lock_guard g(lock_);if(!bounded(s)||s.serial<=latest_serial_||finishing_||done_||fault_)return false;latest_serial_=s.serial;
  // Coalesce rapidly streaming/media updates for same sequence only. Preserve
  // actual arrival/baseline until actor sees it; never treat stream as arrival.
  if(!queue_.empty()&&queue_.back().kind==Kind::snapshot){auto& old=*queue_.back().snapshot;if(old.life.generation()==s.life.generation()&&old.life.sequence()==s.life.sequence()){if(old.outcome.change==Change::arrival||old.outcome.change==Change::baseline)s.outcome=old.outcome;queue_.back().snapshot=std::move(s);cv_.notify_one();return true;}}
  return push(Command{Kind::snapshot,std::move(s),{}});}
 bool manual(Owner owner,GestureBinding exact){std::lock_guard g(lock_);if(!gesture(owner)||!owner.reply_panel||!exact.local_owner||!exact.local_generation||!exact.settings_revision||!exact.route||!exact.sequence)return false;Command c{Kind::manual,{},owner};c.binding=exact;return push(std::move(c));}
 bool preview(Owner owner,GestureBinding exact,Preset preset,unsigned volume){std::lock_guard g(lock_);if(!gesture(owner)||!owner.settings_panel||!exact.local_owner||!exact.local_generation||!exact.settings_revision||volume>100||static_cast<unsigned>(preset)>2)return false;Command c{Kind::preview,{},owner,preset,volume};c.binding=exact;return push(std::move(c));}
 bool voice_sample(Owner owner,GestureBinding exact,dotty_voice_sample::Candidate candidate){std::lock_guard g(lock_);if(!gesture(owner)||!owner.settings_panel||!exact.local_owner||!exact.local_generation||!exact.settings_revision||!exact.focus||!exact.layout||candidate.engine>2||candidate.language>1||candidate.preferred.size()>160)return false;Command c{Kind::voice_sample,{},owner};c.binding=exact;c.sample=std::move(candidate);return push(std::move(c));}
 bool stop(Owner owner){std::lock_guard g(lock_);if(!gesture(owner)||done_)return false;drop_pending();stop_requested_=true;cv_.notify_one();return true;}
 void invalidate(){std::lock_guard g(lock_);drop_pending();invalidate_requested_=true;stop_requested_=true;cv_.notify_one();}
 AudioStatus status()const{std::lock_guard g(lock_);return status_;}
 bool exclusive_idle()const{std::lock_guard g(lock_);return !fault_&&!finishing_&&!done_&&!in_flight_&&backend_drained_&&!stop_requested_&&!invalidate_requested_&&queue_.empty()&&!lease_;}
 std::optional<SpeechReadStamp> take_official(){std::lock_guard g(lock_);if(!lease_)return {};auto out=std::move(lease_);lease_.reset();return out;}
 // Exact owner-only UI completion after official controller/action settlement,
 // not a renderer claim. Settlement accepted while stopping/finishing.
 bool settled(SpeechReadStamp stamp,bool verified){std::lock_guard g(lock_);if(!verified||done_||!stamp.ticket)return false;if(queue_.size()>=MaxQueue){drop_pending();if(queue_.size()>=MaxQueue)return false;}queue_.push_back(Command{Kind::settlement,{}, {},Preset::pop,0,std::move(stamp),true});cv_.notify_one();return true;}
 void shutdown(){std::lock_guard g(lock_);finishing_=true;drop_pending();stop_requested_=true;cv_.notify_one();}
 bool join_if_drained(){std::unique_lock g(lock_);if(!thread_.joinable())return true;if(!done_)return false;g.unlock();thread_.join();return true;}
};
}
