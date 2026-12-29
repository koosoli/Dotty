#include "motion-presentation.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_preview::motion;
int main(){
 assert(blood_thread_enter()==0);
 auto arrival=[](uint32_t gen,uint32_t seq){AuthoritativeFacts f;f.generation=gen;f.replySequence=seq;f.trustedOwner=f.connected=f.newReplyPending=f.deferJoy=true;return f;};
 Presentation p;auto f=arrival(1,2);p.observe(f,100);assert(p.frame(100).hopEpoch==0);assert(!p.deliverDeferredJoy(2,2,101));assert(!p.deliverDeferredJoy(1,1,101));assert(p.deliverDeferredJoy(1,2,102));auto a=p.frame(102);assert(a.hopPending&&a.hopKind==HopKind::joy&&a.hopOrigin==HopOrigin::remoteArrival&&a.hopX==0&&a.hopY==0&&a.hopEpoch==1);assert(!p.deliverDeferredJoy(1,2,103));p.observe(f,104);assert(!p.deliverDeferredJoy(1,2,105)&&p.frame(105).hopEpoch==1);
 f=arrival(1,3);p.observe(f,110);p.discardDeferredJoy(1,3);p.observe(f,111);assert(!p.deliverDeferredJoy(1,3,112));
 f=arrival(1,4);p.observe(f,120);assert(p.layoutHop({0,0,100,100,96},{0,0,200,200,96},true,true,true,121));assert(!p.deliverDeferredJoy(1,4,122)&&p.frame(122).hopEpoch==2);
 f=arrival(1,5);p.observe(f,130);f.deferJoy=false;f.newReplyPending=false;p.observe(f,131);assert(!p.deliverDeferredJoy(1,5,132));
 f=arrival(1,6);p.observe(f,140);f.deferJoy=false;f.trustedOwner=false;p.observe(f,141);assert(!p.deliverDeferredJoy(1,6,142));
 f=arrival(2,1);p.observe(f,150);assert(!p.deliverDeferredJoy(1,6,151));assert(p.deliverDeferredJoy(2,1,152));
 f=arrival(2,2);p.observe(f,160);assert(!p.deliverDeferredJoy(2,2,2161));p.observe(f,2162);assert(!p.deliverDeferredJoy(2,2,2163));
 f=arrival(2,3);p.observe(f,2200);assert(p.deliverDeferredJoy(2,3,4200));
 std::cout<<"PASS deferred actual arrival once, wrong generation/sequence, canceled, newer layout, explicit read, trust loss, generation change, expiry and replay denied\n";
 blood_thread_leave();
}
