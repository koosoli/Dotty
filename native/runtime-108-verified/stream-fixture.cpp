#include "stream-host.hpp"
extern "C" int32_t blood_thread_enter(void);
extern "C" int32_t blood_last_trap_code(void);
extern "C" void blood_thread_leave(void);
#include <cassert>
#include <iostream>
#include <tuple>
using namespace dotty_sapi_long;
static void append(Vec& a,Vec const& b){a.insert(a.end(),b.begin(),b.end());}
static Vec make_stream(uint64_t owner,unsigned bytes){Vec h(32);h[0]=68;h[1]=83;h[2]=87;h[3]=50;put64(h,8,owner);put32(h,16,bytes);put32(h,20,22050);put16(h,24,1);put16(h,26,16);Vec out=h;
 for(unsigned at=0;at<bytes;){const auto n=std::min<unsigned>(Packet,bytes-at);Vec p(20+n);p[0]=80;p[1]=67;p[2]=77;p[3]=50;put32(p,4,at);put32(p,8,n);put64(p,12,owner);for(unsigned i=0;i<n;++i)p[20+i]=static_cast<uint8_t>((at+i)&255);append(out,p);at+=n;}
 Vec end(20);end[0]=69;end[1]=78;end[2]=68;end[3]=50;put32(end,4,bytes);put64(end,12,owner);append(out,end);return out;}
struct FakePipe:Pipe {uint64_t id{};Vec data;size_t pos{};unsigned reads{},cancels{},starts{};bool closeFault{},transportFault{};
 int start(Bytes f,uint32_t ms)override{assert(!id&&ms&&f.size()>32&&f[0]==68&&f[3]==50&&le16(f,8)==1000);id=le32(f,24);++starts;pos=0;return 1;}
 int read(uint64_t o,std::span<uint8_t> b)override{assert(o==id&&id&&!b.empty());++reads;if(transportFault&&pos>40)return -1;if(reads%7==0)return 0;if(pos==data.size()){id=0;return -5;}const auto n=std::min({size_t(4253),b.size(),data.size()-pos});std::copy_n(data.data()+pos,n,b.data());pos+=n;return static_cast<int>(n);}
 int cancel(uint64_t o)override{assert(o==id);++cancels;if(closeFault)return -4;id=0;return -2;}
 uint64_t owned()const override{return id;}};
struct FakeSink:AudioSink{uint64_t id{},frames{};unsigned opens{},writes{},drains{},cancels{};bool ended{},failure{},closeFault{};
 int open(uint64_t o,unsigned rate)override{assert(!id&&o&&rate==22050);id=o;frames=0;ended=false;++opens;return 1;}
 int write(uint64_t o,uint64_t at,Bytes pcm)override{assert(id==o&&at==frames&&!ended&&pcm.size()%2==0);if(failure&&writes>0)return -1;++writes;if(writes%5==0)return 0;auto n=std::min<size_t>(137,pcm.size()/2);for(size_t i=0;i<n*2;++i)assert(pcm[i]==static_cast<uint8_t>((2*at+i)&255));frames+=n;return static_cast<int>(n);}
 int end(uint64_t o)override{assert(id==o&&!ended);ended=true;return 0;}
 int poll(uint64_t o)override{assert(id==o&&ended);id=0;++drains;return 2;}
 int cancel(uint64_t o)override{assert(id==o);++cancels;if(closeFault)return -4;id=0;return 0;}
 uint64_t owned()const override{return id;}};
int main(){assert(blood_thread_enter()==0);const Voice voice{U16{72,101,100,100,97},U16{100,101,45,68,69}};U16 text(1000,65);
 auto run=[&](Vec data,bool sinkFail=false){FakePipe p;p.data=std::move(data);FakeSink s;s.failure=sinkFail;StreamHost h(p,s);assert(h.begin(7,voice,text,100000,1200000,1,true));Status status=Status::pending;for(uint64_t now=2;now<10000&&h.owner();++now)status=h.tick(now,true);assert(!h.owner()&&!p.owned()&&!s.owned());return std::tuple{status,s.frames,s.opens,s.drains};};
 auto [ok,n,o,d]=run(make_stream(7,70000));assert(ok==Status::complete&&n==35000&&o==1&&d==1);
 auto wrong=make_stream(7,4);wrong[8]=8;auto [bad1,n1,o1,d1]=run(wrong);assert(bad1==Status::unavailable&&!n1&&!o1&&!d1);
 wrong=make_stream(7,4);wrong[36]=2;auto [bad2,n2,o2,d2]=run(wrong);assert(bad2==Status::unavailable&&!n2&&!o2&&!d2);
 wrong=make_stream(7,4);wrong.pop_back();auto [bad3,n3,o3,d3]=run(wrong);assert(bad3==Status::partial&&n3==2&&o3==1&&!d3);
 wrong=make_stream(7,4);wrong.push_back(1);auto [bad4,n4,o4,d4]=run(wrong);assert(bad4==Status::partial&&n4==2&&o4==1);
 auto [bad5,n5,o5,d5]=run(make_stream(7,70000),true);assert(bad5==Status::partial&&n5>0&&n5<35000&&o5==1&&!d5);
 FakePipe p;p.data=make_stream(7,100);FakeSink s;StreamHost h(p,s);assert(!h.begin(7,voice,text,100000,1200000,1,false));assert(h.begin(7,voice,text,100000,1200000,1,true));p.closeFault=true;assert(h.cancel()==Status::quarantine&&h.owner()==7&&p.owned()==7);assert(!h.begin(8,voice,text,100000,1200000,1,true));p.closeFault=false;assert(h.tick(2,false)==Status::cancelled&&!h.owner());
 assert(blood_last_trap_code()==0);blood_thread_leave();std::cout<<"OK:long stream 1000 UTF16, 35000 exact fake frames, chunk splits/backpressure, malformed/trailing/partial/cancel quarantine\n";
}
