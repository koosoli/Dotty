#pragma once
#include "recognizer-actor.hpp"
#include <functional>
namespace dotty_mic_host {
// This stamp is manufactured by trusted native owner/route/focus dispatcher,
// never by a WebMessage, assistant content or renderer-supplied booleans.
enum class LocalPanel:uint32_t {invalid=0,chat=1,reply=2};
struct LocalDictStamp {uint64_t controller{},local_generation{},request{},scope{},settings{},focus{},composer{},composer_revision{};LocalPanel panel=LocalPanel::invalid;friend bool operator==(const LocalDictStamp&,const LocalDictStamp&)=default;};
struct LocalDraftSample {LocalDictStamp stamp;uint64_t serial{},sampled_at{};Draft draft;};
struct DraftDelivery {LocalDictStamp stamp;U16 transcript;};
inline bool stamp_valid(const LocalDictStamp& s){return s.controller&&s.local_generation&&s.request&&s.request<=0xffffffffULL&&s.scope&&s.settings&&s.focus&&s.composer&&s.composer_revision&&(s.panel==LocalPanel::chat||s.panel==LocalPanel::reply);}
inline bool same_context(const LocalDictStamp& s,const DictContext& c){return c.scope==s.scope&&c.settings_revision==s.settings&&c.focus==s.focus&&c.composer==s.composer&&c.composer_revision==s.composer_revision;}
// Async WebView snapshot mailbox. Native owner supplies fresh exact local DOM
// samples after a fixed local-only ExecuteScript callback. Clock/current permit
// verify actual native owner, foreground/focus, route/revision and OS status.
// This mailbox never sends messages, writes UI or performs arbitrary eval.
class DraftMailbox final:public DraftEditor {
 std::optional<LocalDictStamp> active_;std::optional<Draft> latest_,original_;std::optional<DraftDelivery> delivery_;uint64_t serial_{},sampled_{},deadline_{};
 std::function<uint64_t()> clock_;std::function<std::optional<DictContext>(const LocalDictStamp&)> current_;
 std::optional<DictContext> trusted(const LocalDictStamp& s)const{try{if(!current_)return std::nullopt;auto c=current_(s);if(!c||!same_context(s,*c)||context_flags(*c)!=15||c->os>2)return std::nullopt;return c;}catch(...){return std::nullopt;}}
 std::optional<DictContext> fresh()const{if(!active_||!latest_||!clock_||!current_)return std::nullopt;try{const auto now=clock_();if(now<sampled_||now-sampled_>500||now>=deadline_)return std::nullopt;auto c=trusted(*active_);if(!c)return std::nullopt;c->now=now;return c;}catch(...){return std::nullopt;}}
 void clear_draft(std::optional<Draft>& d){if(d){wipe(d->text);d.reset();}}
public:
 DraftMailbox(std::function<uint64_t()> clock,std::function<std::optional<DictContext>(const LocalDictStamp&)> current):clock_(std::move(clock)),current_(std::move(current)){}
 ~DraftMailbox(){cancel();}
 bool begin(LocalDraftSample sample,bool verified_native_gesture){if(active_||!verified_native_gesture||!stamp_valid(sample.stamp)||!sample.serial||!clock_||!current_||!same_context(sample.stamp,sample.draft.context)||context_flags(sample.draft.context)!=15||sample.draft.text.size()>8000||sample.draft.caret>sample.draft.text.size())return false;
  const auto now=clock_();if(now<sample.sampled_at||now-sample.sampled_at>500||now>UINT64_MAX-18000||!trusted(sample.stamp))return false;
  active_=sample.stamp;serial_=sample.serial;sampled_=sample.sampled_at;deadline_=now+18000;latest_=std::move(sample.draft);original_=latest_;return true;}
 bool publish(LocalDraftSample sample){if(!active_||sample.stamp!=*active_||sample.serial<=serial_)return false;if(sample.sampled_at<sampled_||!same_context(sample.stamp,sample.draft.context)||context_flags(sample.draft.context)!=15||sample.draft.text.size()>8000||sample.draft.caret>sample.draft.text.size()||!trusted(*active_)){cancel();return false;}
  const auto now=clock_();if(sample.sampled_at>now||now-sample.sampled_at>500||now>=deadline_){cancel();return false;}
  clear_draft(latest_);latest_=std::move(sample.draft);serial_=sample.serial;sampled_=sample.sampled_at;return true;}
 std::optional<Draft> snapshot()override{auto c=fresh();if(!c)return std::nullopt;auto out=*latest_;out.context=*c;return out;}
 bool replace_exact(const Draft& old,const U16& revised,size_t caret)override{
  // Coordinator computed exact revised draft; do not write DOM here. Extract
  // only recognized insertion and stage one-shot response to ORIGINAL avatar.js
  // which retains its own original value/focus/selectionEnd check and performs
  // the single setRangeText. Avoid duplicate insertion or claiming UI success.
  auto live=snapshot();if(!live||!original_||!active_||delivery_||!draft_context_equal(old.context,live->context)||!draft_context_equal(old.context,original_->context)||old.text!=live->text||old.text!=original_->text||old.caret!=original_->caret)return false;
  const auto at=old.caret;const bool left=at&&!dotty_text_space(old.text[at-1]),right=at<old.text.size()&&!dotty_text_space(old.text[at]);const size_t spaces=(left?1u:0u)+(right?1u:0u);if(revised.size()<=old.text.size()+spaces)return false;
  const size_t n=revised.size()-old.text.size()-spaces;const size_t start=at+(left?1u:0u);if(start+n>revised.size())return false;U16 transcript(revised.begin()+static_cast<std::ptrdiff_t>(start),revised.begin()+static_cast<std::ptrdiff_t>(start+n));auto verify=insert_draft(old.text,at,transcript);
  if(!verify||verify->first!=revised||verify->second!=caret){wipe(transcript);return false;}wipe(verify->first);wipe(live->text);delivery_=DraftDelivery{*active_,std::move(transcript)};return true;
 }
 std::optional<DraftDelivery> take(const LocalDictStamp& exact){if(!delivery_||!active_||exact!=*active_||delivery_->stamp!=exact)return std::nullopt;if(!fresh()||!original_||latest_->text!=original_->text){cancel();return std::nullopt;}
  auto out=std::move(delivery_);delivery_.reset();cancel();return out;}
 bool active()const{return active_.has_value();}
 void cancel(){if(delivery_){wipe(delivery_->transcript);delivery_.reset();}clear_draft(latest_);clear_draft(original_);active_.reset();serial_=sampled_=deadline_=0;}
};
// Production protected store owns dirty epoch, caller provides exact startup
// and seal hooks. Do not mark clean during destructor or while gate/actor owns
// permission/input. Bridge actor owns no actual user profile in tests.
class StoreLifecycle {
 std::function<bool()> begin_,healthy_;std::function<bool(bool)> seal_;bool opened_=false,closed_=false,attempted_=false,seal_attempted_=false;
public:
 StoreLifecycle(std::function<bool()> begin,std::function<bool()> health,std::function<bool(bool)> seal):begin_(std::move(begin)),healthy_(std::move(health)),seal_(std::move(seal)){}
 bool open(){if(opened_||closed_||attempted_||!begin_||!healthy_)return false;attempted_=true;try{opened_=begin_()&&healthy_();return opened_;}catch(...){return false;}}
 bool ready()const{try{return opened_&&!closed_&&healthy_&&healthy_();}catch(...){return false;}}
 bool close_clean(const Coordinator& host,RecognizerActor& actor,const DraftMailbox& mailbox){if(!ready()||seal_attempted_||host.faulted()||!host.drained()||actor.owned()||mailbox.active()||!actor.shutdown()||!seal_)return false;seal_attempted_=true;try{closed_=seal_(true);return closed_;}catch(...){return false;}}
};
}
