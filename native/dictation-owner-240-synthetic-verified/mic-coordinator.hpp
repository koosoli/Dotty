#pragma once
#include "permission_policy.hpp"
#include "adapters/recognizer_adapter.h"
#include "adapters/transcript_policy.h"
#include <memory>
#include <span>
#include <vector>
extern "C" {
uint32_t settings_snapshot_valid(const uint8_t*,size_t);
uint32_t mic_scope(uint64_t*,size_t,uint64_t);
uint32_t mic_armed(uint64_t*,size_t,uint64_t,uint64_t,uint64_t,uint32_t,uint32_t,uint64_t);
uint32_t mic_listening(uint64_t*,size_t,uint64_t,uint64_t,uint64_t,uint32_t,uint32_t,uint64_t);
uint32_t mic_result(uint64_t*,size_t,uint64_t,uint64_t,uint64_t,uint32_t,uint32_t,uint64_t,uint64_t);
}
namespace dotty_mic_host {
namespace official=dotty_official_permission;
using U16=std::vector<uint16_t>;using Bytes=std::span<const uint8_t>;
struct Preferences {uint64_t revision{};bool remember{},call_visible{},dict_visible{};uint32_t language{};};
// Actual normalized DPS1 snapshot validator; legacy micApproved bit is NOT a
// consent credential. New store must independently attest purpose/scope.
inline std::optional<Preferences> settings(Bytes b,uint64_t revision){if(!revision||revision>9007199254740991ULL||!settings_snapshot_valid(b.data(),b.size()))return std::nullopt;return Preferences{revision,b[26]==1,b[19]==1,b[20]==1,b[43]};}
struct ConsentKey {uint32_t purpose{};std::wstring principal,profile,selected_id;friend bool operator==(const ConsentKey&,const ConsentKey&)=default;};
struct Consent {uint32_t schema=1;ConsentKey key;bool approved=false;};
struct ReadConsent {bool ok=false;std::optional<Consent> value;};
// Privileged per-app private store. Production must implement authenticated
// atomic save/delete with durable revocation and no renderer access; fake only.
struct Store {virtual ~Store()=default;virtual ReadConsent load(const ConsentKey&)=0;virtual bool save(const Consent&)=0;virtual bool erase(const ConsentKey&)=0;};
struct DictContext {
 uint64_t scope{},settings_revision{},focus{},composer{},composer_revision{},now{};
 uint32_t os=5;bool exact_local_input=false,visible=false,focused=false,not_busy=false,not_calling=false,not_quitting=false,recognizer_vetted=false;
};
struct Draft {DictContext context;U16 text;size_t caret{};};
// Actual app owner checks current local composer, not remote page. No send API.
struct DraftEditor {virtual ~DraftEditor()=default;virtual std::optional<Draft> snapshot()=0;virtual bool replace_exact(const Draft& original,const U16& revised,size_t caret)=0;};
struct RecognizerSpec {U16 token,locale;bool locally_vetted=false;};
inline bool locale_ok(const RecognizerSpec& r){const auto& l=r.locale;if(!r.locally_vetted||r.token.empty()||r.token.size()>512||l.size()<2||l.size()>64||!((l[0]=='d'&&l[1]=='e')||(l[0]=='e'&&l[1]=='n'))||(l.size()>2&&l[2]!='-'))return false;
 for(auto c:l)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'))return false;for(auto c:r.token)if(c<32||c==0xfffe||c==0xffff)return false;return true;}
inline bool draft_context_equal(const DictContext& a,const DictContext& b){return a.scope==b.scope&&a.settings_revision==b.settings_revision&&a.focus==b.focus&&a.composer==b.composer&&a.composer_revision==b.composer_revision;}
inline uint32_t context_flags(const DictContext& c){return c.exact_local_input&&c.visible&&c.focused&&c.not_busy&&c.not_calling&&c.not_quitting&&c.recognizer_vetted&&c.scope&&c.focus&&c.composer&&c.composer_revision&&c.now<=9007199254740991ULL?15u:0u;}
inline void wipe(U16& v){volatile uint16_t* p=v.data();for(size_t i=0;i<v.size();++i)p[i]=0;v.clear();}
#ifdef DOTTY_BLOOD_DICTATION_PLAN
extern "C" uint32_t dotty_dictation_transcript_range(const uint16_t*,size_t,uint32_t*,size_t);
extern "C" uint32_t dotty_dictation_insert_plan(const uint16_t*,size_t,uint32_t,uint32_t,uint32_t*,size_t);
extern "C" int32_t blood_last_trap_code(void);
#endif
// Native host STA only: recognizer MTA still uses the existing C adapter trim.
inline size_t host_transcript_range(const uint16_t* raw,size_t n,size_t* at){
#ifdef DOTTY_BLOOD_DICTATION_PLAN
 if(at)*at=0;if(!at||!raw||!n||n>8192)return 0;std::array<uint32_t,2> result{};if(dotty_dictation_transcript_range(raw,n,result.data(),result.size())!=1||blood_last_trap_code()!=0||result[0]>n||!result[1]||result[1]>8000||result[1]>n-result[0])return 0;*at=result[0];return result[1];
#else
 return dotty_transcript_range(raw,n,at);
#endif
}
inline std::optional<std::pair<U16,size_t>> insert_draft(const U16& original,size_t at,const U16& text){
 // Exact original JS insert at initial selectionEnd, not replace selection;
 // preserve prefix/suffix, add spaces only if adjacent original non-whitespace.
 if(original.size()>8000||at>original.size()||text.empty()||text.size()>8000)return std::nullopt;
#ifdef DOTTY_BLOOD_DICTATION_PLAN
 std::array<uint32_t,4> plan{};if(dotty_dictation_insert_plan(original.data(),original.size(),static_cast<uint32_t>(at),static_cast<uint32_t>(text.size()),plan.data(),plan.size())!=1||blood_last_trap_code()!=0||plan[0]>1||plan[1]>1||plan[2]!=at+text.size()+plan[0]+plan[1]||plan[3]!=original.size()+text.size()+plan[0]+plan[1]||plan[3]>8000)return std::nullopt;const bool left=plan[0]!=0,right=plan[1]!=0;
#else
 const bool left=at&&!dotty_text_space(original[at-1]),right=at<original.size()&&!dotty_text_space(original[at]);
#endif
 if(original.size()+text.size()+(left?1u:0u)+(right?1u:0u)>8000)return std::nullopt;
 U16 out;out.reserve(original.size()+text.size()+2);out.insert(out.end(),original.begin(),original.begin()+static_cast<std::ptrdiff_t>(at));if(left)out.push_back(32);out.insert(out.end(),text.begin(),text.end());if(right)out.push_back(32);const auto caret=out.size();out.insert(out.end(),original.begin()+static_cast<std::ptrdiff_t>(at),original.end());return std::pair<U16,size_t>{std::move(out),caret};
}
enum class RecOp {prepare,start,poll,close};
struct RecEvent {RecOp op;uint64_t owner;int result;bool physical_owned;U16 text;};
// All physical operations asynchronously owned by a dedicated actor, not UI STA.
struct RecognizerPort {virtual ~RecognizerPort()=default;virtual bool prepare(uint64_t,const RecognizerSpec&)=0;virtual bool start(uint64_t,unsigned)=0;virtual bool poll(uint64_t)=0;virtual bool close(uint64_t)=0;virtual uint64_t owned()const=0;virtual std::optional<RecEvent> take()=0;};
enum class DictStatus {idle,denied,ask_application,wait_os,pending,listening,hold,draft,stopped,unavailable,quarantine};
class Coordinator {
 struct Shared {Store* store=nullptr;ConsentKey call_key;bool alive=true,dict_busy=false,call_enabled=false,call_configured=false,remember=false,fault=false;};
 std::shared_ptr<Shared> shared_;std::shared_ptr<official::Policy> call_;Store& store_;DraftEditor& editor_;RecognizerPort& rec_;std::function<void()> stop_call_adapter_;ConsentKey dict_key_;
 Preferences prefs_{};std::array<uint64_t,12> dict_{};std::optional<Draft> original_;RecognizerSpec spec_{};U16 pending_;
 uint64_t last_time_{};bool bound_=false,os_prompted_=false,hold_=false,stopping_=false,call_stop_queued_=false,prepared_=false,start_pending_=false,poll_pending_=false,close_requested_=false,close_fault_=false;DictStatus terminal_=DictStatus::stopped;
 static bool record_valid(const Consent& c,const ConsentKey& key){return c.schema==1&&c.approved&&c.key==key;}
 bool save_dict(bool approve){bool ok=false;try{ok=approve?store_.save(Consent{1,dict_key_,true}):store_.erase(dict_key_);}catch(...){}if(!ok)shared_->fault=true;return ok;}
 std::optional<bool> load(const ConsentKey& key){try{auto r=store_.load(key);if(!r.ok||(r.value&&!record_valid(*r.value,key))){shared_->fault=true;return std::nullopt;}return r.value.has_value();}catch(...){shared_->fault=true;return std::nullopt;}}
 bool context_good(const DictContext& c)const{return bound_&&!shared_->fault&&c.settings_revision==prefs_.revision&&c.scope==dict_[1]&&context_flags(c)==15&&c.os<=2&&c.now>=last_time_&&(!call_||!call_->owner())&&(!original_||draft_context_equal(c,original_->context));}
 void clear(){wipe(pending_);if(original_){wipe(original_->text);original_.reset();}wipe(spec_.token);wipe(spec_.locale);spec_.locally_vetted=false;hold_=false;os_prompted_=false;stopping_=false;prepared_=start_pending_=poll_pending_=close_requested_=close_fault_=false;shared_->dict_busy=false;}
 void queue_call_close(){if(call_&&call_->owner()&&!call_stop_queued_){call_stop_queued_=true;try{if(stop_call_adapter_)stop_call_adapter_();}catch(...){shared_->fault=true;}}}
 DictStatus stop_dict(DictStatus result){if(!dict_[7]){if(rec_.owned())return DictStatus::quarantine;clear();return result;}if(!stopping_){mic_stop(dict_.data(),dict_.size());terminal_=result;stopping_=true;wipe(pending_);hold_=false;}
  const auto owner=dict_[7];if(rec_.owned()&&rec_.owned()!=owner)return DictStatus::quarantine;
  if(rec_.owned()==owner&&!close_requested_&&!close_fault_){if(!rec_.close(owner)){close_fault_=true;return DictStatus::quarantine;}close_requested_=true;}
  if(auto e=rec_.take()){wipe(e->text);if(e->owner!=owner)return DictStatus::quarantine;if(e->op==RecOp::close){close_requested_=false;if(e->result!=DOTTY_REC_CLOSED||e->physical_owned){close_fault_=true;return DictStatus::quarantine;}}}
  if(rec_.owned())return close_fault_?DictStatus::quarantine:DictStatus::pending;
  if(mic_closed(dict_.data(),dict_.size(),dict_[1],owner,0,0,4,last_time_)!=10)return DictStatus::quarantine;const auto terminal=terminal_;clear();return terminal;
 }
 DictStatus prepare(){if(!dict_[7]||!locale_ok(spec_)||rec_.owned()||!rec_.prepare(dict_[7],spec_))return stop_dict(DictStatus::unavailable);return DictStatus::pending;}
 DictStatus close_result(){const auto owner=dict_[7];if(!owner)return stop_dict(DictStatus::unavailable);
  if(!close_requested_){if(rec_.owned()!=owner||!rec_.close(owner))return stop_dict(DictStatus::unavailable);close_requested_=true;return DictStatus::pending;}
  auto event=rec_.take();if(!event)return DictStatus::pending;wipe(event->text);
  if(event->owner!=owner||event->op!=RecOp::close||event->result!=DOTTY_REC_CLOSED||event->physical_owned||rec_.owned()){close_requested_=false;close_fault_=true;return stop_dict(DictStatus::unavailable);}
  auto live=editor_.snapshot();if(!live||!original_||!context_good(live->context)||live->text!=original_->text||live->context.os!=2)return stop_dict(DictStatus::stopped);
  const auto c=live->context;last_time_=c.now;auto updated=insert_draft(original_->text,original_->caret,pending_);const auto result=mic_closed(dict_.data(),dict_.size(),dict_[1],owner,c.focus,context_flags(c),c.os,c.now);
  bool written=false;if(result==8&&updated){try{written=editor_.replace_exact(*original_,updated->first,updated->second);}catch(...){}wipe(updated->first);}wipe(live->text);clear();return written?DictStatus::draft:DictStatus::stopped;
 }

public:
 Coordinator(Store& store,DraftEditor& editor,RecognizerPort& rec,std::function<void()> stop_call_adapter={}):shared_(std::make_shared<Shared>()),store_(store),editor_(editor),rec_(rec),stop_call_adapter_(std::move(stop_call_adapter)){shared_->store=&store;}
 ~Coordinator(){shared_->alive=false;clear();} // actual owner must be stopped/drained before destruction
 Coordinator(const Coordinator&)=delete;Coordinator& operator=(const Coordinator&)=delete;
 // Bind exact selected official route and distinct local profile identity. No
 // persistent state loaded on unverified account/route/principal.
 bool bind(const official::Binding& b,std::wstring local_profile,const Preferences& prefs,uint64_t dict_scope,bool call_adapter_enabled=true){
  if(bound_||call_||!official::valid_binding(b)||!official::safe_key(local_profile)||local_profile==b.profile||!dict_scope||dict_scope>9007199254740991ULL||!prefs.revision||prefs.revision>9007199254740991ULL||prefs.language>1||shared_->fault)return false;
  shared_->call_key={1,b.principal,b.profile,b.selected_id};dict_key_={2,b.principal,std::move(local_profile),b.selected_id};prefs_=prefs;shared_->call_configured=call_adapter_enabled;shared_->call_enabled=call_adapter_enabled;shared_->remember=prefs.remember;
  bool call_ok=false,dict_ok=false;if(prefs.remember){if(shared_->call_configured){auto a=load(shared_->call_key);if(!a)return false;call_ok=*a;}auto d=load(dict_key_);if(!d)return false;dict_ok=*d;}else{bool erased=false;try{const bool a=!shared_->call_configured||store_.erase(shared_->call_key),d=store_.erase(dict_key_);erased=a&&d;}catch(...){}if(!erased){shared_->fault=true;return false;}}
  std::optional<official::ConsentRecord> old;if(call_ok)old=official::ConsentRecord{1,1,b.principal,b.profile,true,true};
  const std::weak_ptr<Shared> weak=shared_;
  auto persist=[weak](const official::ConsentRecord& c){auto x=weak.lock();if(!x||!x->alive||!x->call_configured||c.schema!=1||c.purpose!=1||c.principal!=x->call_key.principal||c.profile!=x->call_key.profile)return false;
   bool ok=false;try{if(c.approved&&c.remember&&x->remember&&!x->fault)ok=x->store->save(Consent{1,x->call_key,true});else if(!c.approved&&!c.remember)ok=x->store->erase(x->call_key);}catch(...){}if(!ok)x->fault=true;return ok;};
  auto available=[weak]{auto x=weak.lock();return x&&x->alive&&!x->fault&&!x->dict_busy&&x->call_enabled;};auto remember=[weak]{auto x=weak.lock();return x&&x->alive&&!x->fault&&x->remember;};
  call_=std::make_shared<official::Policy>(b,old,std::move(persist),std::move(available),std::move(remember));
  if(!call_->matches_binding(b)||mic_init(dict_.data(),dict_.size(),2,dict_scope,prefs.remember?1u:0u,dict_ok?1u:0u)!=1){shared_->fault=true;return false;}
  bound_=true;return true;
 }
 std::shared_ptr<official::Policy> call_policy()const{return call_;} // identical shared object used by named-profile events
 uint64_t dict_owner()const{return dict_[7];}bool faulted()const{return shared_->fault;}bool remembered_dict()const{return dict_[3]==1&&dict_[4]==1;}
 // Called by trusted settings owner after accepted revision, no generic page grant.
 bool revise(Preferences next){if(!bound_||next.revision<=prefs_.revision||next.revision>9007199254740991ULL||next.language>1)return false;
  const bool revoke=prefs_.remember&&!next.remember;prefs_=next;shared_->call_enabled=shared_->call_configured;shared_->remember=next.remember;
  if(call_->owner()){call_->stop();queue_call_close();}if(dict_[7])stop_dict(DictStatus::stopped);
  if(revoke){const bool a=!shared_->call_configured||call_->revoke();const bool b=save_dict(false);mic_remember(dict_.data(),dict_.size(),0);return a&&b&&!shared_->fault;}
  if(next.remember){if(shared_->call_configured)call_->set_remember(true);mic_remember(dict_.data(),dict_.size(),1);}return !shared_->fault;
 }
 void poll_call(const official::Context& c){if(!call_)return;if(!call_->poll(c))queue_call_close();if(!call_->owner())call_stop_queued_=false;}
 void stop_call(){if(call_){call_->stop();queue_call_close();}}
 bool close_call(uint64_t owner,bool verified_closed,uint64_t now){if(!call_||!call_->confirm_closed(owner,verified_closed,now))return false;call_stop_queued_=false;return true;}
 // A route/account change revokes old records and invalidates prior owner.
 // Do not bind next route until old exact adapter closure; create fresh
 // coordinator after `drained`, old shared policy remains invalidated.
 bool invalidate_route(){if(!bound_)return false;shared_->call_enabled=false;shared_->remember=false;call_->invalidate();queue_call_close();const bool a=!shared_->call_configured||call_->revoke(),b=save_dict(false);mic_remember(dict_.data(),dict_.size(),0);stop_dict(DictStatus::stopped);bound_=false;return a&&b&&!shared_->fault;}
 bool drained()const{return (!call_||!call_->owner())&&!dict_[7]&&!rec_.owned();}
 DictStatus begin_dict(uint64_t gesture,const RecognizerSpec& spec){if(!bound_||shared_->fault||dict_[7]||rec_.owned()||!locale_ok(spec)||spec.locale[0]!=(prefs_.language==1?100:101))return DictStatus::denied;
  auto snapshot=editor_.snapshot();if(!snapshot||!context_good(snapshot->context)||snapshot->text.size()>8000||snapshot->caret>snapshot->text.size())return DictStatus::denied;
  const auto c=snapshot->context;auto result=mic_begin(dict_.data(),dict_.size(),dict_[1],gesture,c.focus,c.now,15,c.os);if(result!=1&&result!=3)return DictStatus::denied;
  original_=std::move(snapshot);spec_=spec;last_time_=c.now;shared_->dict_busy=true;os_prompted_=false;hold_=false;stopping_=false;
  return result==1?DictStatus::ask_application:prepare();
 }
 DictStatus resolve_dict(uint64_t ticket,bool accepted,bool remember,bool verified_prompt){if(!original_||ticket!=dict_[7]||dict_[8]!=2||!verified_prompt)return DictStatus::denied;
  auto snap=editor_.snapshot();if(!snap||!context_good(snap->context)||snap->text!=original_->text)return stop_dict(DictStatus::stopped);
  const auto c=snap->context;last_time_=c.now;remember=remember&&prefs_.remember;
  const auto r=mic_resolve(dict_.data(),dict_.size(),dict_[1],ticket,ticket,(accepted?1u:0u)|(remember?2u:0u),15,c.os,c.now,c.focus);wipe(snap->text);
  if(r!=3){clear();return DictStatus::denied;}if(remember&&!save_dict(true)){mic_remember(dict_.data(),dict_.size(),0);return stop_dict(DictStatus::unavailable);}return prepare();
 }
 DictStatus tick(){if(stopping_)return stop_dict(terminal_);if(!dict_[7])return DictStatus::idle;auto snap=editor_.snapshot();if(!snap||!original_||!context_good(snap->context)||snap->text!=original_->text)return stop_dict(DictStatus::stopped);
  const auto c=snap->context;last_time_=c.now;wipe(snap->text);const auto owner=dict_[7];if(mic_poll(dict_.data(),dict_.size(),dict_[1],owner,c.focus,15,c.os,c.now)!=10)return stop_dict(DictStatus::stopped);
  if(dict_[8]==2)return DictStatus::pending;
  if(dict_[8]==4){if(rec_.owned()!=owner)return stop_dict(DictStatus::unavailable);
   if(!prepared_){auto e=rec_.take();if(!e)return DictStatus::pending;wipe(e->text);if(e->owner!=owner||e->op!=RecOp::prepare||e->result!=DOTTY_REC_ARMED||!e->physical_owned)return stop_dict(DictStatus::unavailable);prepared_=true;}
   auto r=mic_armed(dict_.data(),dict_.size(),dict_[1],owner,c.focus,15,c.os,c.now);
   if(r==5){if(!os_prompted_){os_prompted_=true;return DictStatus::wait_os;}return DictStatus::pending;}
   if(r!=4||dict_[6]<=c.now||!rec_.start(owner,static_cast<unsigned>(dict_[6]-c.now)))return stop_dict(DictStatus::unavailable);start_pending_=true;return DictStatus::pending;
  }
  if(start_pending_){auto e=rec_.take();if(!e)return DictStatus::pending;wipe(e->text);start_pending_=false;if(e->owner!=owner||e->op!=RecOp::start||e->result!=DOTTY_REC_LISTENING||!e->physical_owned||mic_listening(dict_.data(),dict_.size(),dict_[1],owner,c.focus,15,c.os,c.now)!=6)return stop_dict(DictStatus::unavailable);return DictStatus::listening;}
  if(hold_)return close_result();
  if(dict_[8]!=6||rec_.owned()!=owner)return stop_dict(DictStatus::unavailable);
  if(!poll_pending_){if(!rec_.poll(owner))return stop_dict(DictStatus::unavailable);poll_pending_=true;return DictStatus::pending;}
  auto e=rec_.take();if(!e)return DictStatus::pending;poll_pending_=false;
  if(e->owner!=owner||e->op!=RecOp::poll||!e->physical_owned){wipe(e->text);return stop_dict(DictStatus::unavailable);}const int n=e->result;if(n==DOTTY_REC_PENDING){wipe(e->text);return DictStatus::pending;}
  if(n<=0||n>static_cast<int>(e->text.size())||static_cast<size_t>(n)!=e->text.size()){wipe(e->text);return stop_dict(n==DOTTY_REC_SILENCE||n==DOTTY_REC_TIMEOUT?DictStatus::stopped:DictStatus::unavailable);}
  size_t start=0,units=host_transcript_range(e->text.data(),e->text.size(),&start);if(!units||start||units!=static_cast<size_t>(n)||mic_result(dict_.data(),dict_.size(),dict_[1],owner,c.focus,15,c.os,c.now,units)!=7){wipe(e->text);return stop_dict(DictStatus::unavailable);}
  pending_=std::move(e->text);hold_=true;return DictStatus::hold;
 }
 DictStatus stop_dictation(){if(close_fault_){close_fault_=false;close_requested_=false;}return stop_dict(DictStatus::stopped);}

};
}
