#pragma once
// Synthetic host-only service coordinator; no JS binding, file/device/provider
// operations, native dialogs, user-profile access, or remote request methods.
#include "runtime-core.h"
#include <array>
#include <optional>
#include <cstdint>
#include <limits>
#include <utility>
namespace dotty_service_dispatch {
enum class Panel:uint8_t {none,chat,reply,peek,coding,settings,brain};
enum class Intent:uint8_t {prepare_document,approve_document,begin_project,approve_project,begin_dictation,approve_dictation,begin_call,approve_call};
enum class Outcome:uint8_t {denied,policy_prepared,policy_ready_no_io,proposal_cancelled,stale,permission_prompt_fixture,prepare_adapter_fixture,wait_os_fixture,start_adapter_fixture,listening_fixture,hold_fixture,draft_ready_no_send,call_lease_fixture,stop_fixture,closed_fixture};
// All fields MUST come from owning native shell/controller, not WebMessage,
// assistant content, inferred route, remote JS or document bindings. Exact
// source verification precedes construction, including own top-level origin.
struct Context {
 uint64_t owner,thread,controller,local_generation,route_generation,route_scope,focus_epoch;
 Panel panel;bool source_exact,top_frame,busy,calling;
 bool operator==(Context const&)const=default;
};
struct Gesture {Context context;uint64_t serial;Intent intent;bool native_owner_input;};
struct MicLease {Context context;uint64_t ticket;uint64_t scope;bool call;};
struct ProjectProposal {Context context;serviceprobe_Token token;};
struct DocumentProposal {Context context;serviceprobe_Token token;};
struct Reply {Outcome outcome=Outcome::denied;uint32_t policy_code=0;uint64_t draft_units=0;};
class SyntheticDispatcher {
 Context ctx_{};bool bound_=false,closed_=false;uint64_t last_gesture_=0,local_scope_=0,now_=0;
 serviceprobe_ServiceState doc_{};
 std::array<uint64_t,12> mic_{},call_{};
 std::optional<MicLease> mic_lease_,call_lease_;
 bool current(Context const& c)const{return bound_&&!closed_&&c==ctx_&&c.source_exact&&c.top_frame;}
 bool monotonic(uint64_t ms){if(ms<now_)return false;now_=ms;return true;}
 bool gesture(Gesture const& g,Intent op,uint64_t ms){
  if(!current(g.context)||!g.native_owner_input||g.intent!=op||!g.serial||g.serial<=last_gesture_||!monotonic(ms))return false;
  last_gesture_=g.serial;return true;
 }
 bool text_panel()const{return ctx_.panel==Panel::chat||ctx_.panel==Panel::reply;}
 bool doc_panel()const{return text_panel()||ctx_.panel==Panel::peek;}
 uint32_t dict_flags()const{return text_panel()&&ctx_.focus_epoch&&!ctx_.busy&&!ctx_.calling?15:0;}
 uint32_t call_flags()const{return ctx_.source_exact&&ctx_.top_frame&&ctx_.route_scope&&!ctx_.busy?15:0;}
 static Reply mic_reply(uint32_t r,uint64_t n=0){switch(r){case 1:return{Outcome::permission_prompt_fixture,r};case 2:return{Outcome::policy_ready_no_io,r};case 3:return{Outcome::prepare_adapter_fixture,r};case 4:return{Outcome::start_adapter_fixture,r};case 5:return{Outcome::wait_os_fixture,r};case 6:return{Outcome::listening_fixture,r};case 7:return{Outcome::hold_fixture,r};case 8:return{Outcome::draft_ready_no_send,r,n};case 9:return{Outcome::stop_fixture,r};case 10:return{Outcome::closed_fixture,r};default:return{};}}
 bool lease_matches(MicLease const& l,std::optional<MicLease> const& owned)const{return owned&&l.context==owned->context&&l.ticket==owned->ticket&&l.scope==owned->scope&&l.call==owned->call;}
 public:
 SyntheticDispatcher()=default;SyntheticDispatcher(SyntheticDispatcher const&)=delete;SyntheticDispatcher& operator=(SyntheticDispatcher const&)=delete;
 bool bind(Context c,uint64_t ms,uint64_t local_scope,serviceprobe_Identity root){
  if(bound_||!c.owner||!c.thread||!c.controller||!c.local_generation||!c.route_generation||!c.route_scope||!c.source_exact||!c.top_frame||!local_scope||local_scope>9007199254740991ULL||c.route_scope>9007199254740991ULL)return false;
  if(dotty_service_init(&doc_,c.owner,c.thread,ms,0,&root)!=1||mic_init(mic_.data(),mic_.size(),2,local_scope,0,0)!=1||mic_init(call_.data(),call_.size(),1,c.route_scope,0,0)!=1)return false;
  ctx_=c;local_scope_=local_scope;now_=ms;bound_=true;return true;
 }
 // New host state invalidates proposals/pending mic work. Same exact owned
 // adapter ticket remains reserved until actual terminal close notification.
 bool update(Context next,uint64_t ms){
  if(!bound_||closed_||next.owner!=ctx_.owner||next.thread!=ctx_.thread||next.controller!=ctx_.controller||next.local_generation<ctx_.local_generation||next.route_generation<ctx_.route_generation||next.focus_epoch<ctx_.focus_epoch||!next.route_scope||next.route_scope>9007199254740991ULL||(next.route_scope!=ctx_.route_scope&&next.route_generation==ctx_.route_generation)||!monotonic(ms))return false;
  if(next==ctx_)return true;
  if(dotty_service_revise(&doc_,ctx_.owner,ctx_.thread,ms)!=1)return false;
  mic_stop(mic_.data(),mic_.size());mic_stop(call_.data(),call_.size());
  if(next.route_scope!=ctx_.route_scope){mic_scope(call_.data(),call_.size(),next.route_scope);}
  ctx_=next;return true;
 }
 std::optional<ProjectProposal> begin_project(Gesture const& g,uint64_t ms,uint64_t nonce_a,uint64_t nonce_b){
  if(!gesture(g,Intent::begin_project,ms)||ctx_.panel!=Panel::coding||ctx_.busy||ctx_.calling)return {};
  if(dotty_service_begin_picker(&doc_,ctx_.owner,ctx_.thread,ms,0,nonce_a,nonce_b)!=1)return {};
  return ProjectProposal{ctx_,doc_.picker};
 }
 Reply approve_project(Gesture const& g,uint64_t ms,ProjectProposal const& p,bool accepted,serviceprobe_Identity root){
  if(!gesture(g,Intent::approve_project,ms)||!current(p.context)||ctx_.panel!=Panel::coding||ctx_.busy||ctx_.calling)return {};
  auto n=dotty_service_finish_picker(&doc_,ctx_.owner,ctx_.thread,ms,&p.token,accepted?1:0,&root);
  return{n==1?Outcome::policy_ready_no_io:n==3?Outcome::proposal_cancelled:n==2?Outcome::stale:Outcome::denied,n};
 }
 std::optional<DocumentProposal> prepare_document(Gesture const& g,uint64_t ms,uint64_t nonce_a,uint64_t nonce_b,serviceprobe_Binding const& evidence){
  if(!gesture(g,Intent::prepare_document,ms)||!doc_panel()||ctx_.busy||ctx_.calling)return {};
  if(dotty_service_prepare(&doc_,ctx_.owner,ctx_.thread,ms,nonce_a,nonce_b,&evidence)!=1)return {};
  return DocumentProposal{ctx_,doc_.output};
 }
 Reply approve_document(Gesture const& g,uint64_t ms,DocumentProposal const& p,bool explicit_accept,serviceprobe_Binding const& current_evidence){
  if(!gesture(g,Intent::approve_document,ms)||!current(p.context)||!doc_panel()||ctx_.busy||ctx_.calling)return {};
  auto n=dotty_service_approve(&doc_,ctx_.owner,ctx_.thread,ms,&p.token,explicit_accept?1:0,&current_evidence);
  // Approval cannot be reported as saved. Synthetic dispatcher stops at policy.
  return{n==1?Outcome::policy_ready_no_io:n==3?Outcome::proposal_cancelled:n==2?Outcome::stale:Outcome::denied,n};
 }
 std::pair<Reply,std::optional<MicLease>> begin_dictation(Gesture const& g,uint64_t ms,uint32_t synthetic_os){
  if(!gesture(g,Intent::begin_dictation,ms)||!dict_flags()||mic_lease_||call_lease_)return {};
  auto n=mic_begin(mic_.data(),mic_.size(),local_scope_,g.serial,ctx_.focus_epoch,ms,dict_flags(),synthetic_os);
  if(n==1||n==3)mic_lease_=MicLease{ctx_,mic_[7],local_scope_,false};return {mic_reply(n),mic_lease_};
 }
 Reply approve_dictation(Gesture const& g,uint64_t ms,MicLease const& l,bool accept,uint32_t synthetic_os){
  if(!gesture(g,Intent::approve_dictation,ms)||!current(l.context)||!lease_matches(l,mic_lease_)||!dict_flags())return {};
  auto n=mic_resolve(mic_.data(),mic_.size(),local_scope_,l.ticket,l.ticket,accept?1:0,dict_flags(),synthetic_os,ms,ctx_.focus_epoch);
  if(!mic_[7])mic_lease_.reset();return mic_reply(n);
 }
 Reply dictation_armed(MicLease const& l,uint64_t ms,uint32_t os){if(!lease_matches(l,mic_lease_)||!current(l.context)||!monotonic(ms))return{};return mic_reply(mic_armed(mic_.data(),mic_.size(),local_scope_,l.ticket,ctx_.focus_epoch,dict_flags(),os,ms));}
 Reply dictation_listening(MicLease const& l,uint64_t ms,uint32_t os){if(!lease_matches(l,mic_lease_)||!current(l.context)||!monotonic(ms))return{};return mic_reply(mic_listening(mic_.data(),mic_.size(),local_scope_,l.ticket,ctx_.focus_epoch,dict_flags(),os,ms));}
 Reply dictation_result(MicLease const& l,uint64_t ms,uint32_t os,uint64_t synthetic_units){if(!lease_matches(l,mic_lease_)||!current(l.context)||!monotonic(ms))return{};return mic_reply(mic_result(mic_.data(),mic_.size(),local_scope_,l.ticket,ctx_.focus_epoch,dict_flags(),os,ms,synthetic_units));}
 Reply dictation_closed(MicLease const& l,uint64_t ms,uint32_t os){
  if(!lease_matches(l,mic_lease_)||!monotonic(ms))return {};
  auto units=mic_[10];auto n=mic_closed(mic_.data(),mic_.size(),local_scope_,l.ticket,ctx_.focus_epoch,current(l.context)?dict_flags():0,os,ms);
  if(!mic_[7])mic_lease_.reset();return mic_reply(n,n==8?units:0); // draft length only: no insertion or send
 }
 std::pair<Reply,std::optional<MicLease>> begin_call(Gesture const& g,uint64_t ms,uint32_t os){
  if(!gesture(g,Intent::begin_call,ms)||!call_flags()||ctx_.calling||mic_lease_||call_lease_)return {};
  auto n=mic_begin(call_.data(),call_.size(),ctx_.route_scope,g.serial,ctx_.focus_epoch,ms,call_flags(),os);
  if(n==10){call_lease_=MicLease{ctx_,call_[7],ctx_.route_scope,true};return {{Outcome::call_lease_fixture,n},call_lease_};}return {};
 }
 Reply call_permission(MicLease const& l,uint64_t ms,uint64_t request,uint32_t os){
  if(!current(l.context)||!lease_matches(l,call_lease_)||!monotonic(ms))return{};return mic_reply(mic_request(call_.data(),call_.size(),l.scope,l.ticket,request,call_flags(),os,ms));
 }
 Reply approve_call(Gesture const& g,uint64_t ms,MicLease const& l,uint64_t request,bool accept,uint32_t os){
  if(!gesture(g,Intent::approve_call,ms)||!current(l.context)||!lease_matches(l,call_lease_))return{};
  auto n=mic_resolve(call_.data(),call_.size(),l.scope,l.ticket,request,accept?1:0,call_flags(),os,ms,ctx_.focus_epoch);if(!call_[7])call_lease_.reset();return mic_reply(n);
 }
 Reply call_closed(MicLease const& l,uint64_t ms,uint32_t os){
  if(!lease_matches(l,call_lease_)||!monotonic(ms))return{};
  auto n=mic_closed(call_.data(),call_.size(),l.scope,l.ticket,ctx_.focus_epoch,current(l.context)?call_flags():0,os,ms);if(!call_[7])call_lease_.reset();return mic_reply(n);
 }
 bool close(uint64_t ms){if(!bound_||closed_||!monotonic(ms)||dotty_service_close(&doc_,ctx_.owner,ctx_.thread,ms)!=1)return false;mic_stop(mic_.data(),mic_.size());mic_stop(call_.data(),call_.size());closed_=true;return true;}
};
}
