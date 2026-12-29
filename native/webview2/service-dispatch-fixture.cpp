#include "service-dispatch.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_service_dispatch;
int main(){
 Context c{11,22,33,1,1,44,5,Panel::chat,true,true,false,false};serviceprobe_Identity root{1,2,3};
 serviceprobe_Binding evidence{root,1,root,0,{0,0,0},0,100,{1,2,3,4},{5,6,7,8}};
 SyntheticDispatcher d;assert(d.bind(c,100,55,root));assert(!d.bind(c,101,55,root));
 uint64_t serial=0,now=100;auto gesture=[&](Intent i){return Gesture{c,++serial,i,true};};auto tick=[&](){return ++now;};
 auto wrong_route=c;wrong_route.route_scope++;assert(!d.update(wrong_route,tick()));
 auto forged=gesture(Intent::prepare_document);forged.context.owner++;assert(!d.prepare_document(forged,tick(),1,2,evidence));
 auto untrusted=gesture(Intent::prepare_document);untrusted.native_owner_input=false;assert(!d.prepare_document(untrusted,tick(),1,2,evidence));
 auto proposal=d.prepare_document(gesture(Intent::prepare_document),tick(),7,8,evidence);assert(proposal);
 auto altered=evidence;altered.bytes_hash.d++;
 assert(d.approve_document(gesture(Intent::approve_document),tick(),*proposal,true,altered).policy_code==4);
 assert(d.approve_document(gesture(Intent::approve_document),tick(),*proposal,true,evidence).outcome==Outcome::stale);
 proposal=d.prepare_document(gesture(Intent::prepare_document),tick(),9,10,evidence);assert(proposal);
 auto consent=gesture(Intent::approve_document);assert(d.approve_document(consent,tick(),*proposal,true,evidence).outcome==Outcome::policy_ready_no_io);
 assert(d.approve_document(consent,tick(),*proposal,true,evidence).outcome==Outcome::denied);
 proposal=d.prepare_document(gesture(Intent::prepare_document),tick(),11,12,evidence);assert(proposal);c.local_generation++;assert(d.update(c,tick()));
 assert(d.approve_document(gesture(Intent::approve_document),tick(),*proposal,true,evidence).outcome==Outcome::denied);
 c.panel=Panel::coding;assert(d.update(c,tick()));auto pick=d.begin_project(gesture(Intent::begin_project),tick(),21,22);assert(pick);
 assert(d.approve_project(gesture(Intent::approve_project),tick(),*pick,false,root).outcome==Outcome::proposal_cancelled);
 assert(d.approve_project(gesture(Intent::approve_project),tick(),*pick,true,root).outcome==Outcome::stale);
 pick=d.begin_project(gesture(Intent::begin_project),tick(),23,24);assert(pick);
 assert(d.approve_project(gesture(Intent::approve_project),tick(),*pick,true,root).outcome==Outcome::policy_ready_no_io);
 c.panel=Panel::chat;assert(d.update(c,tick()));
 auto m=d.begin_dictation(gesture(Intent::begin_dictation),tick(),0);assert(m.first.outcome==Outcome::permission_prompt_fixture&&m.second);auto l=*m.second;
 assert(d.approve_dictation(gesture(Intent::approve_dictation),tick(),l,true,0).outcome==Outcome::prepare_adapter_fixture);
 assert(d.dictation_armed(l,tick(),1).outcome==Outcome::wait_os_fixture);
 assert(d.dictation_armed(l,tick(),2).outcome==Outcome::start_adapter_fixture);
 assert(d.dictation_listening(l,tick(),2).outcome==Outcome::listening_fixture);
 assert(d.dictation_result(l,tick(),2,12).outcome==Outcome::hold_fixture);
 auto wrong=l;wrong.ticket++;assert(d.dictation_closed(wrong,tick(),2).outcome==Outcome::denied);
 auto held=d.dictation_closed(l,tick(),2);assert(held.outcome==Outcome::draft_ready_no_send&&held.draft_units==12);
 assert(d.dictation_closed(l,tick(),2).outcome==Outcome::denied);
 m=d.begin_dictation(gesture(Intent::begin_dictation),tick(),2);assert(m.second);l=*m.second;
 assert(d.approve_dictation(gesture(Intent::approve_dictation),tick(),l,true,2).outcome==Outcome::prepare_adapter_fixture);
 assert(d.dictation_armed(l,tick(),2).outcome==Outcome::start_adapter_fixture);
 assert(d.dictation_listening(l,tick(),2).outcome==Outcome::listening_fixture);assert(d.dictation_result(l,tick(),2,17).outcome==Outcome::hold_fixture);
 c.focus_epoch++;assert(d.update(c,tick()));assert(d.begin_dictation(gesture(Intent::begin_dictation),tick(),2).first.outcome==Outcome::denied);
 assert(d.dictation_closed(l,tick(),2).outcome==Outcome::closed_fixture);
 auto call=d.begin_call(gesture(Intent::begin_call),tick(),0);assert(call.first.outcome==Outcome::call_lease_fixture&&call.second);
 auto cl=*call.second;assert(d.call_permission(cl,tick(),77,1).outcome==Outcome::permission_prompt_fixture);
 assert(d.approve_call(gesture(Intent::approve_call),tick(),cl,77,true,2).outcome==Outcome::policy_ready_no_io);
 assert(d.begin_dictation(gesture(Intent::begin_dictation),tick(),2).first.outcome==Outcome::denied);
 c.route_generation++;c.route_scope++;assert(d.update(c,tick()));assert(d.call_closed(cl,tick(),2).outcome==Outcome::closed_fixture);
 assert(d.close(tick()));assert(!d.prepare_document(gesture(Intent::prepare_document),tick(),13,14,evidence));
 std::cout<<"Synthetic host dispatcher: real Blood document/mic gate ABI; bound owner/context/gesture, evidence/ticket, focus and close invalidation; no IO or device/send.\n";
}
