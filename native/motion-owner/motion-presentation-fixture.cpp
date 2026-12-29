#define _WIN32_WINNT 0x0A00
#include "reply-lifecycle.hpp"
#include "motion-presentation.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_preview::motion;
using namespace dotty_reply;
int main(){
 assert(blood_thread_enter()==0);Presentation m;ReplyLifecycle replies;Preferences prefs;OwnerFacts owner;owner.localVisible=true;
 Observation o{1,true,true,false,false,false,L"old",L"historical",L"",L"",L"user"};
 uint64_t t=1000;
 auto publish=[&](Outcome out,bool calling=false,bool connected=true){
  return m.observe({replies.generation(),replies.sequence(),replies.unread(),o.trusted,connected,o.busy||replies.waiting(),replies.working(),calling,replies.new_pending(),out.change==Change::arrival&&out.joy},t++);
 };
 auto out=replies.observe(o,prefs,owner,t);assert(out.change==Change::baseline);publish(out);auto f=m.frame(t);
 assert(f.connected&&f.state==2&&f.pose==4&&!f.unread&&!f.hopPending);assert(m.route(t,true,true,true)==2);
 o.busy=true;publish(replies.observe(o,prefs,owner,t));f=m.frame(t);assert(f.busy&&f.working&&f.pose==3&&f.activity()==L"working");auto epoch=f.epoch,start=f.start;
 publish(replies.observe(o,prefs,owner,t));f=m.frame(t);assert(f.epoch==epoch&&f.start==start);
 publish(replies.observe(o,prefs,owner,t),true);assert(m.frame(t).calling&&m.frame(t).activity()==L"idle");
 o.busy=false;o.working=true;publish(replies.observe(o,prefs,owner,t));assert(m.frame(t).working&&!m.frame(t).busy);
 o.working=false;publish(replies.observe(o,prefs,owner,t));assert(replies.request_reply(o));
 publish({});assert(m.frame(t).busy&&m.frame(t).working);
 o.text=L"same-id requested first response";out=replies.observe(o,prefs,owner,t);assert(out.change==Change::arrival);publish(out);f=m.frame(t);
 assert(f.unread==1&&f.newReplyPending&&f.hopPending&&f.pose==2);auto hop=f.hopEpoch;
 publish(out);assert(m.frame(t).hopEpoch==hop); // duplicate publication cannot replay
 o.text=L"same-id streamed more";out=replies.observe(o,prefs,owner,t);assert(out.change==Change::stream);publish(out);assert(m.frame(t).hopEpoch==hop&&m.frame(t).unread==1);
 assert(m.frame(t+10000).hopPending);assert(!m.sourceHopFinished(1,hop,false,true,false,t++));assert(!m.sourceHopFinished(1,hop,true,true,true,t++));assert(m.sourceHopFinished(1,hop,true,true,false,t++));
 auto move=hopOffset({10,10,204,271,96},{0,0,385,505,96});assert(move&&move->x==-181&&move->y==-234);
 auto same=hopOffset({191,234,385,505,96},{0,0,385,505,96});assert(!same);
 auto scale=hopOffset({15,15,306,407,144},{0,0,577,757,144});assert(scale&&scale->x< -180&&scale->x> -181&&scale->y< -233&&scale->y> -234);
 assert(!hopOffset({10,10,204,271,96},{0,0,577,757,144}));
 assert(m.layoutHop({10,10,204,271,96},{0,0,385,505,96},false,true,true,t++));auto moved=m.frame(t);assert(moved.hopKind==HopKind::move&&moved.hopX==-181&&moved.hopY==-234&&moved.hopEpoch>hop);
 assert(m.sourceHopFinished(1,moved.hopEpoch,true,true,false,t++));
 assert(m.layoutHop({191,234,385,505,96},{0,0,385,505,96},true,true,true,t++));auto joyful=m.frame(t);assert(joyful.hopKind==HopKind::joy&&joyful.hopX==0&&joyful.hopY==0&&joyful.hopEpoch>moved.hopEpoch);
 assert(m.sourceHopFinished(1,joyful.hopEpoch,true,true,false,t++));
 replies.read(Panel::reply,true);publish({});assert(!m.frame(t).newReplyPending&&!m.frame(t).unread&&!m.frame(t).hopPending);
 o.generation=2;o.id=L"new scope baseline";publish(replies.observe(o,prefs,owner,t));assert(!m.frame(t).unread&&!m.frame(t).hopPending);assert(!m.observe({1,1,1,true,true,true,true,true,true,true},t++));
 o.trusted=false;publish(replies.observe(o,prefs,owner,t),false,false);assert(!m.frame(t).connected&&!m.frame(t).busy&&!m.frame(t).hopPending);
 assert(m.route(t,true,true,true)==1);assert(m.route(t,true,false,true)==2);assert(m.route(t,true,true,true,Hover)==2);
 assert(blood_last_trap_code()==0);blood_thread_leave();std::cout<<"PASS single authoritative reply lifecycle + owner motion presentation, connected/working/calling/unread/joy/stale generation, no duplicate reply counters.\n";
}
