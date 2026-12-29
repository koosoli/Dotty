#pragma once
// Optional native PreviewHost STA dictation owner. No actual backend or Store
// factory here; production owns no instance. Only exact native local source
// and trusted gesture may be passed. Fake fixture supplies a synthetic backend.
#include "mic-bridge.hpp"
namespace dotty_preview_dictation {
using namespace dotty_mic_host;
struct NativeGesture{LocalDictStamp stamp;uint64_t serial{};};
struct Outcome{DictStatus status{DictStatus::idle};std::optional<DraftDelivery> delivery;};
class Binding {
 RecognizerActor actor_;DraftMailbox mailbox_;Coordinator coordinator_;std::optional<LocalDictStamp> active_;
 uint64_t gesture_high_{};bool bound_{},closing_{};
 static bool terminal(DictStatus s){return s==DictStatus::denied||s==DictStatus::stopped||s==DictStatus::unavailable||s==DictStatus::idle;}
 Outcome finish(DictStatus s){Outcome out{s,{}};if(s==DictStatus::draft){if(active_&&coordinator_.drained()&&!actor_.owned())out.delivery=mailbox_.take(*active_);if(!out.delivery)out.status=DictStatus::stopped;mailbox_.cancel();active_.reset();}else if(terminal(s)&&coordinator_.drained()){mailbox_.cancel();active_.reset();}return out;}
public:
 Binding(Store& store,RecognizerBackend& backend,std::function<uint64_t()> clock,std::function<std::optional<DictContext>(const LocalDictStamp&)> current,NativeStartHooks hooks={}):actor_(backend,std::move(hooks)),mailbox_(std::move(clock),std::move(current)),coordinator_(store,mailbox_,actor_){}
 Binding(Binding const&)=delete;Binding& operator=(Binding const&)=delete;
 // Dictation-only. Never expose shared official call policy or load/modify
 // call records, even if an old remembered call exists. Actual route/profile
 // proof and protected local consent remain separate required future gates.
 bool bind(official::Binding const& route,std::wstring local_profile,Preferences prefs,uint64_t scope){if(bound_||closing_)return false;prefs.call_visible=false;bound_=coordinator_.bind(route,std::move(local_profile),prefs,scope,false);return bound_;}
 bool active()const{return active_.has_value()||mailbox_.active()||coordinator_.dict_owner()!=0||actor_.owned()!=0;}
 bool drained()const{return !active()&&coordinator_.drained();}
 uint64_t owner()const{return coordinator_.dict_owner();}bool faulted()const{return coordinator_.faulted();}
 Outcome begin(LocalDraftSample sample,NativeGesture proof,RecognizerSpec const& spec){if(!bound_||closing_||active()||!proof.serial||proof.serial<=gesture_high_||proof.serial>9007199254740991ULL||proof.stamp!=sample.stamp||!stamp_valid(proof.stamp))return {DictStatus::denied,{}};gesture_high_=proof.serial;if(!mailbox_.begin(std::move(sample),true))return {DictStatus::denied,{}};active_=proof.stamp;return finish(coordinator_.begin_dict(proof.serial,spec));}
 Outcome resolve(LocalDictStamp const& stamp,uint64_t exact_ticket,bool accepted,bool remember,bool native_prompt_result){if(closing_||!active_||stamp!=*active_||!exact_ticket||exact_ticket!=owner()||!native_prompt_result)return {DictStatus::denied,{}};return finish(coordinator_.resolve_dict(exact_ticket,accepted,remember,native_prompt_result));}
 bool publish(LocalDraftSample sample){if(closing_||!active_||sample.stamp!=*active_)return false;return mailbox_.publish(std::move(sample));}
 // Terminal DRAFT outcome consumes exact one-use mailbox delivery immediately
 // on same STA. Caller must respond to matching original LocalRequest only;
 // no retry, no remote send or DOM write in host. UI performs one setRangeText.
 Outcome tick(){return finish(coordinator_.tick());}
 Outcome stop(){mailbox_.cancel();return finish(coordinator_.stop_dictation());}
 void invalidate_route(){mailbox_.cancel();if(bound_)coordinator_.invalidate_route();bound_=false;if(coordinator_.drained())active_.reset();}
 bool shutdown(){closing_=true;auto s=stop();(void)s;if(!drained())return false;return actor_.shutdown();}
};
}

