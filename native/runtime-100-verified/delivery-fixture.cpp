#include "image-delivery.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cassert>
#include <chrono>
#include <iostream>
#include <optional>
#include <string>
#include <vector>
#include <utility>
using Scope=std::array<uint64_t,5>;using Stamp=std::array<uint32_t,3>;using Id=std::u16string;
// Exact original LocalImageDelivery host lifecycle oracle for already-valid
// synthetic host context, with independent mandatory scope and image checks.
struct Pending{uint32_t request;Scope scope;Id image;bool capture;std::optional<Stamp> stamp;};
struct Oracle{std::optional<Pending> p;uint32_t apply(uint32_t op,uint32_t req,Scope scope,Id const& image,Stamp stamp,uint32_t flags){
 if(op==0){p.reset();return 1;}if(op==1){if(p||!req||flags>3||!(flags&1)||!scope[0]||!scope[1]||scope[1]>UINT32_MAX||!scope[2]||scope[2]>UINT32_MAX||!scope[3]||scope[3]>UINT32_MAX||image.empty()||image.size()>512)return 0;p=Pending{req,scope,image,bool(flags&2),{}};return 1;}
 if(op==2){if(!p||p->request!=req||p->stamp||stamp[0]!=p->scope[2]||!stamp[1]||stamp[2]!=14)return 0;p->stamp=stamp;return 1;}
 if(op==3){if(!p||p->request!=req)return 0;auto expected=*p;p.reset();return flags==1&&expected.stamp&&*expected.stamp==stamp&&expected.scope==scope&&expected.image==image;}
 return 0;
 }};
struct Native{std::array<uint64_t,11> state{};std::array<uint16_t,512> stored{};uint32_t apply(uint32_t op,uint32_t req,Scope const& scope,Id const& image,Stamp const& stamp,uint32_t flags){return dotty_image_delivery(op,state.data(),state.size(),stored.data(),stored.size(),req,scope.data(),scope.size(),reinterpret_cast<const uint16_t*>(image.data()),image.size(),stamp.data(),stamp.size(),flags);}};
static uint64_t rng=0x9e3779b97f4a7c15ull;static uint64_t next(){rng^=rng<<13;rng^=rng>>7;rng^=rng<<17;return rng;}
struct Event{uint32_t op,req;Scope scope;Id id;Stamp stamp;uint32_t flags;};
int main(){assert(blood_thread_enter()==0);Oracle o;Native n;size_t checks=0;uint64_t checksum=0;auto run=[&](Event const& e){auto a=o.apply(e.op,e.req,e.scope,e.id,e.stamp,e.flags),b=n.apply(e.op,e.req,e.scope,e.id,e.stamp,e.flags);assert(a==b&&blood_last_trap_code()==0);checksum+=a;++checks;};
 for(uint32_t i=1;i<=20000;++i){Scope s{1+next()%100,1+next()%100,1+next()%100,next()%100+1,next()};Stamp st{uint32_t(s[2]),i,14};Id id(1+next()%512,u'A');for(auto& u:id)u=char16_t(next()&0xffff);run({0,0,s,id,st,0});run({1,i,s,id,st,1});run({1,i+1,s,id,st,1});auto bad=st;bad[2]=13;run({2,i,s,id,bad,0});run({2,i,s,id,st,0});run({2,i,s,id,st,0});run({3,i+1,s,id,st,1});switch(i%8){case 0:s[0]++;break;case 1:s[1]++;break;case 2:s[2]++;break;case 3:s[3]++;break;case 4:s[4]++;break;case 5:id[0]^=1;break;case 6:st[1]++;break;default:break;}run({3,i,s,id,st,1});run({3,i,s,id,st,1});}
 // Exact invalid scope/capture/auth and absent stamp, pending reset, max ID.
 Scope s{1,2,3,4,0};Stamp st{3,5,14};Id id(512,u'Z');run({0,0,s,id,st,0});run({1,1,s,id,st,0});run({1,1,s,id,st,2});run({1,1,s,id,st,3});run({3,1,s,id,st,1});run({1,1,s,id,st,1});run({2,1,s,id,st,0});run({3,1,s,id,st,0});run({1,1,s,id,st,1});run({0,0,s,id,st,0});run({2,1,s,id,st,0});
 // Direct malformed ABI extents must leave the entire caller state unchanged.
 {Native m;Scope k{UINT64_MAX,UINT32_MAX,UINT32_MAX,UINT32_MAX,UINT64_MAX};Stamp t{UINT32_MAX,UINT32_MAX,14};Id z(512,u'\uffff');assert(m.apply(1,UINT32_MAX,k,z,t,3)==1);assert(m.state[10]==1&&m.state[6]==512);auto saved=m.state;auto stored=m.stored;
  auto raw=[&](uint32_t op,size_t ns,size_t ni,size_t nk,size_t nx,size_t nt,uint32_t flags){return dotty_image_delivery(op,m.state.data(),ns,m.stored.data(),ni,UINT32_MAX,k.data(),nk,reinterpret_cast<const uint16_t*>(z.data()),nx,t.data(),nt,flags);};
  assert(raw(0,10,512,5,512,3,0)==0&&m.state==saved&&m.stored==stored);assert(raw(0,11,511,5,512,3,0)==0&&m.state==saved&&m.stored==stored);assert(raw(4,11,512,5,512,3,0)==0&&m.state==saved&&m.stored==stored);assert(raw(2,11,512,5,512,2,0)==0&&m.state==saved&&m.stored==stored);assert(m.apply(2,UINT32_MAX,k,z,t,0)==1);assert(raw(3,11,512,4,512,3,1)==0);assert(std::all_of(m.state.begin(),m.state.end(),[](auto v){return !v;})&&std::all_of(m.stored.begin(),m.stored.end(),[](auto v){return !v;}));
  assert(m.apply(1,1,k,z,t,4)==0);auto long_id=z;long_id.push_back(u'X');assert(m.apply(1,1,k,long_id,t,1)==0);assert(m.apply(1,1,k,z,t,1)==1);assert(m.apply(2,1,k,z,t,0)==1);assert(m.apply(3,1,k,z,t,1)==1);assert(m.apply(3,1,k,z,t,1)==0);checks+=15;}
 // Bounded pre-generated realistic ID events. Compare full lifecycle incl
 // original optional/string allocation; no cross-process IPC, no file reads.
 std::vector<Event> events;events.reserve(300000);for(uint32_t i=1;i<=100000;++i){Scope k{77,8,9,i,i+4};Stamp t{9,i,14};Id a(36,u'A');a[0]=char16_t(i&0xffff);events.push_back({1,i,k,a,t,1});events.push_back({2,i,k,a,t,0});events.push_back({3,i,k,a,t,1});}
 auto bench=[&](auto& engine){uint64_t total=0;auto start=std::chrono::steady_clock::now();for(auto const& e:events)total+=engine.apply(e.op,e.req,e.scope,e.id,e.stamp,e.flags);auto ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count();return std::pair{total,ns/events.size()};};Oracle o2;Native n2;auto warmA=bench(o2),warmB=bench(n2);assert(warmA.first==warmB.first&&warmA.first==events.size());std::array<double,5> cpp{},blood{};for(size_t i=0;i<5;++i){std::pair<uint64_t,double> a,b;if(i%2){b=bench(n2);a=bench(o2);}else{a=bench(o2);b=bench(n2);}assert(a.first==b.first&&a.first==events.size());cpp[i]=a.second;blood[i]=b.second;}std::sort(cpp.begin(),cpp.end());std::sort(blood.begin(),blood.end());std::cout<<"PASS "<<checks<<" exact image delivery lifecycle transitions; checksum "<<checksum<<"; C++ median "<<cpp[2]<<" ns/op ["<<cpp[0]<<","<<cpp[4]<<"] Blood median "<<blood[2]<<" ns/op ["<<blood[0]<<","<<blood[4]<<"] (5 alternating warm rounds, owner lifecycle only)\n";blood_thread_leave();}
