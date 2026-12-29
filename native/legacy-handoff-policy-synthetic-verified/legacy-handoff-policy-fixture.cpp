// Pure source-only fixture: no actual owner/process, package, account, launch or IPC.
#include "legacy-handoff-policy.hpp"
#include <iostream>
#include <cstdlib>
using namespace dotty_legacy_handoff;
static unsigned count=0;
static void check(bool b){++count;if(!b){std::cerr<<"FAIL legacy handoff check "<<count<<'\n';std::exit(1);}}
static Facts clean(){return {{1,2,3,4,5,6},{true,true,true},true,true,true,true,true,true,true,true};}
static ExitFacts exiting(){return {{1,2,3,4,5,6},{true,true,true},true,true,true,true,true,true,ProcessExit::alive};}
constexpr Nonce key{17,19},other{17,20};
static void awaiting(Gate& g){auto f=clean();check(g.arm(f,key,100));check(g.request_quit(f,key,101)==Decision::askGracefulQuit);check(g.graceful_result(f,key,102,true)==Decision::wait);}
int main(){
 auto f=clean();auto x=exiting();
 // The unmodified old app cannot share an independently proven lease: DEFAULT DISABLED.
 {Gate g;auto disabled=f;disabled.capability={};check(!g.arm(disabled,key,100));check(!g.arm(Facts{},key,100));}
 // Every required fact independent; no alternate source can make this an owner gesture.
 for(unsigned mask=0;mask<2048;++mask){auto a=f;a.ownerFactsKnown=mask&1;a.sameUser=mask&2;a.leaseHeldExclusive=mask&4;a.packageStillExact=mask&8;a.nativeOwnerCurrent=mask&16;a.legacyAbsent=mask&32;a.protectedWorkClear=mask&64;a.explicitUserGesture=mask&128;a.capability.launcherReviewed=mask&256;a.capability.fixedPackageVerified=mask&512;a.capability.sharedOwnerGateVerified=mask&1024;Gate g;check(g.arm(a,key,100)==(mask==2047));}
 for(unsigned i=0;i<6;++i){auto a=f;switch(i){case 0:a.scope.owner=0;break;case 1:a.scope.generation=0;break;case 2:a.scope.epoch=0;break;case 3:a.scope.nativeProcessBirth=0;break;case 4:a.scope.packageSeal=0;break;case 5:a.scope.sharedLease=0;break;}Gate g;check(!g.arm(a,key,100));}
 {Gate g;check(!g.arm(f,{},100));check(!g.arm(f,key,0));check(!g.arm(f,key,UINT64_MAX));}
 {Gate g;check(g.arm(f,key,100));check(!g.arm(f,other,101));check(g.request_quit(f,other,101)==Decision::deny);check(g.state()==Stage::canceled);}
 {Gate g;check(g.arm(f,key,100));check(g.request_quit(f,key,15100)==Decision::deny);check(g.state()==Stage::canceled);}
 {Gate g;check(g.arm(f,key,100));auto a=f;++a.scope.generation;check(g.request_quit(a,key,101)==Decision::deny);}
 {Gate g;check(g.arm(f,key,100));auto a=f;a.protectedWorkClear=false;check(g.request_quit(a,key,101)==Decision::deny);}
 {Gate g;check(g.arm(f,key,100));check(g.request_quit(f,key,101)==Decision::askGracefulQuit);check(g.request_quit(f,key,102)==Decision::deny);check(g.graceful_result(f,key,103,false)==Decision::deny);check(g.poll(x,key,104)==Decision::deny);}
 {Gate g;check(g.arm(f,key,100));check(g.request_quit(f,key,101)==Decision::askGracefulQuit);auto a=f;a.protectedWorkClear=false;check(g.graceful_result(a,key,102,true)==Decision::deny);}
 {Gate g;check(g.arm(f,key,100));g.abort();check(g.request_quit(f,key,101)==Decision::deny);}
 {Gate g;awaiting(g);check(g.poll(x,key,103)==Decision::wait);check(g.poll(x,key,104)==Decision::wait);x.exactNative=ProcessExit::signaledExact;check(g.poll(x,key,105)==Decision::launchFixedLegacyOnce);check(g.state()==Stage::consumed);check(g.poll(x,key,106)==Decision::deny);check(!g.arm(f,key,107));g.abort();check(g.state()==Stage::consumed);}
 x=exiting();
 {Gate g;awaiting(g);x.exactNative=ProcessExit::unknown;check(g.poll(x,key,103)==Decision::deny);}
 {Gate g;awaiting(g);x=exiting();x.exactNative=ProcessExit::signaledExact;check(g.poll(x,key,30102)==Decision::deny);}
 {Gate g;awaiting(g);x=exiting();x.exactNative=ProcessExit::signaledExact;check(g.poll(x,other,103)==Decision::deny);}
 {Gate g;awaiting(g);x=exiting();x.exactNative=ProcessExit::signaledExact;++x.scope.nativeProcessBirth;check(g.poll(x,key,103)==Decision::deny);}
 {Gate g;awaiting(g);g.abort();x=exiting();x.exactNative=ProcessExit::signaledExact;check(g.poll(x,key,103)==Decision::deny);}
 // Signal alone does not authorise a launch. All exit facts must hold.
 for(unsigned mask=0;mask<512;++mask){Gate g;awaiting(g);auto e=exiting();e.exactNative=ProcessExit::signaledExact;e.ownerFactsKnown=mask&1;e.sameUser=mask&2;e.leaseHeldExclusive=mask&4;e.packageStillExact=mask&8;e.legacyAbsent=mask&16;e.otherNativeAbsent=mask&32;e.capability.launcherReviewed=mask&64;e.capability.fixedPackageVerified=mask&128;e.capability.sharedOwnerGateVerified=mask&256;check(g.poll(e,key,103)==(mask==511?Decision::launchFixedLegacyOnce:Decision::deny));check(g.poll(e,key,104)==Decision::deny);}
 std::cout<<"PASS "<<count<<" synthetic legacy handoff policy checks; no process/profile/account/launch, default disabled\n";
}