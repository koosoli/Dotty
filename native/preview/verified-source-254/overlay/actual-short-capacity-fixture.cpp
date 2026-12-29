#define DOTTY_FIXTURE_CAPACITY 1
#include "tts-session-capacity-fixture.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_tts;
struct FakeSink:AudioSink{uint64_t id{},frames{},all{},exact{};unsigned opens{},stream_opens{};bool ended{},closeFault{};
 int open(uint64_t o,unsigned rate)override{assert(!id&&o&&rate==22050);id=o;frames=0;exact=0;ended=false;++opens;return 1;}
 
 int write(uint64_t o,uint64_t at,Bytes pcm)override{assert(id==o&&at==frames&&!ended&&pcm.size()%2==0&&(!exact||(pcm.size()<=65536&&at+pcm.size()/2<=exact)));auto n=std::min<size_t>(8192,pcm.size()/2);for(size_t i=0;i<n*2;++i)assert(pcm[i]==static_cast<uint8_t>((at*2+i)&255));frames+=n;all+=n;return static_cast<int>(n);}
 int end(uint64_t o)override{assert(id==o&&!ended&&(!exact||frames==exact));ended=true;return 0;}int poll(uint64_t o)override{assert(id==o&&ended);id=0;return 2;}int cancel(uint64_t o)override{assert(id==o);if(closeFault)return -4;id=0;return 0;}uint64_t owned()const override{return id;}};
static Vec short_wave(){constexpr unsigned cap=2097152;Vec b(cap+46);auto tag=[&](size_t i,std::string_view s){for(auto c:s)b[i++]=static_cast<uint8_t>(c);};tag(0,"RIFF");put32(b,4,cap+38);tag(8,"WAVEfmt ");put32(b,16,18);put16(b,20,1);put16(b,22,1);put32(b,24,22050);put32(b,28,44100);put16(b,32,2);put16(b,34,16);put16(b,36,0);tag(38,"data");put32(b,42,cap);for(unsigned i=0;i<cap;++i)b[46+i]=static_cast<uint8_t>(i&255);return b;}
struct Windows:WindowsWorker{bool active{};unsigned starts{};bool start(const Voice&,std::span<const uint16_t> t,RenderLimits)override{assert(!active&&t.size()<=512);active=true;++starts;return true;}RenderResult poll()override{assert(active);active=false;return {RenderStatus::success,short_wave()};}void cancel()override{active=false;}bool owned()const override{return active;}};
struct Nano:NanoWorker{bool start(const NanoRender&)override{assert(false);return false;}RenderResult poll()override{assert(false);return {RenderStatus::failure,{}};}void cancel()override{}bool owned()const override{return false;}};
static U16 u16(std::string_view s){return U16(s.begin(),s.end());}
static size_t sum(std::array<size_t,4> const& a){return a[0]+a[1]+a[2]+a[3];}
static void terminal(std::string_view name,size_t live,size_t idle){assert(live>0);
#if DOTTY_EXPECT_RELEASE
 assert(idle==0);
#else
 assert(idle>0);
#endif
 std::cout<<name<<" "<<live<<" "<<idle<<"\n";
}
int main(){const Voice v{u16("Microsoft Hedda Desktop"),u16("de-DE")};VoiceSettings prefs{2,1,true,true,v.label,1};CatalogProof catalog{{v},1,10000000};U16 text(512,65);
 Windows w;Nano n;FakeSink sink;Host host(w,n,sink);assert(host.begin(prefs,1,1,0,0,3,{text},100));auto ticket=host.ticket();
 Status state=Status::pending;size_t live=0;for(uint64_t t=101;t<2000&&host.ticket();++t){assert(host.ticket()==ticket);state=host.step(1,true,catalog,t);live=std::max(live,sum(host.fixture_capacity()));}
 assert(state==Status::complete&&!host.ticket()&&!sink.owned()&&sink.all==1048576&&w.starts==1);terminal("host_complete",live,sum(host.fixture_capacity()));assert(!host.begin(prefs,1,1,0,0,3,{text},3000));
 assert(host.begin(prefs,1,2,0,0,3,{text},3000));for(uint64_t t=3001;t<3500&&(!sink.owned()||!sink.frames);++t)host.step(1,true,catalog,t);assert(sink.owned()&&sink.frames>0);ticket=host.ticket();live=sum(host.fixture_capacity());sink.closeFault=true;assert(host.cancel()==Status::quarantine&&host.ticket()==ticket&&sink.owned());assert(sum(host.fixture_capacity())==live);assert(!host.begin(prefs,1,3,0,0,3,{text},3600));sink.closeFault=false;assert(host.step(1,false,catalog,3601)==Status::cancelled&&!host.ticket()&&!sink.owned());terminal("host_cancel",live,sum(host.fixture_capacity()));
 std::cout<<"OK: exact short Host synthetic owner/cancel/terminal capacity\n";
}
