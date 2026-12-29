#include "stream-host.hpp"
extern "C" int32_t blood_thread_enter(void);
extern "C" int32_t blood_last_trap_code(void);
extern "C" void blood_thread_leave(void);
#include <cassert>
#include <iostream>
#include <chrono>
#include <thread>
using namespace dotty_sapi_long;
struct NullSink:AudioSink{uint64_t id{},frames{};unsigned opens{};bool ended{};int peak{};
 int open(uint64_t o,unsigned rate)override{assert(!id&&o&&rate==22050);id=o;frames=0;peak=0;ended=false;++opens;return 1;}
 int write(uint64_t o,uint64_t at,Bytes pcm)override{assert(o==id&&at==frames&&!ended&&pcm.size()%2==0);auto n=std::min<size_t>(4096,pcm.size()/2);for(size_t i=0;i<n;++i){auto s=static_cast<int16_t>(le16(pcm,2*i));peak=std::max(peak,std::abs(static_cast<int>(s)));}frames+=n;return static_cast<int>(n);}
 int end(uint64_t o)override{assert(o==id&&!ended);ended=true;return 0;}int poll(uint64_t o)override{assert(o==id&&ended);id=0;return 2;}int cancel(uint64_t o)override{assert(o==id);id=0;return 0;}uint64_t owned()const override{return id;}};
static U16 u16(std::string_view x){U16 v;for(auto c:x)v.push_back(static_cast<unsigned char>(c));return v;}
static uint64_t now(){return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());}
int main(){assert(blood_thread_enter()==0);NativePipe p;NullSink s;StreamHost h(p,s);Voice v{u16("Microsoft Hedda Desktop"),u16("de-DE")};auto text=u16("Guten Morgen, dies ist ein kurzer Test.");const auto start=now();assert(h.begin(1,v,text,5000000,30000,start,true));Status status=Status::pending;while(h.owner()&&now()-start<30000){status=h.tick(now(),true);std::this_thread::sleep_for(std::chrono::milliseconds(1));}assert(status==Status::complete&&!p.owned()&&!s.owned()&&s.frames==82878&&s.peak==20417);std::cout<<"short frames "<<s.frames<<" peak "<<s.peak<<" ms "<<now()-start<<"\n";
 U16 longText;for(unsigned i=0;i<16;++i){longText.insert(longText.end(),text.begin(),text.end());longText.push_back(32);}assert(longText.size()>512);const auto a=now();assert(h.begin(2,v,longText,5000000,30000,a,true));status=Status::pending;while(h.owner()&&now()-a<30000){status=h.tick(now(),true);std::this_thread::sleep_for(std::chrono::milliseconds(1));}assert(status==Status::complete&&!p.owned()&&!s.owned()&&s.frames==1326228&&s.peak==20417);std::cout<<"long units "<<longText.size()<<" frames "<<s.frames<<" peak "<<s.peak<<" ms "<<now()-a<<"\n";
 assert(h.begin(3,v,longText,5000000,30000,now(),true));assert(h.cancel()==Status::cancelled&&!p.owned()&&!s.owned());assert(h.begin(4,v,longText,5000000,1,now(),true));std::this_thread::sleep_for(std::chrono::milliseconds(5));assert(h.tick(now(),true)==Status::cancelled&&!p.owned()&&!s.owned());assert(blood_last_trap_code()==0);blood_thread_leave();std::cout<<"OK:actual memory worker, null sink only, cancel and timeout reaped\n";}
