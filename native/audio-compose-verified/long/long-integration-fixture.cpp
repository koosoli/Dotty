#include "long-windows-adapter.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_sapi_long;
static uint64_t le64(Bytes b,size_t at){return static_cast<uint64_t>(le32(b,at))|(static_cast<uint64_t>(le32(b,at+4))<<32);}
static void append(Vec& a,Vec const& b){a.insert(a.end(),b.begin(),b.end());}
static Vec make_stream(uint64_t owner,unsigned bytes){Vec h(32);h[0]=68;h[1]=83;h[2]=87;h[3]=50;put64(h,8,owner);put32(h,16,bytes);put32(h,20,22050);put16(h,24,1);put16(h,26,16);Vec out=h;
 for(unsigned at=0;at<bytes;){const auto n=std::min<unsigned>(Packet,bytes-at);Vec p(20+n);p[0]=80;p[1]=67;p[2]=77;p[3]=50;put32(p,4,at);put32(p,8,n);put64(p,12,owner);for(unsigned i=0;i<n;++i)p[20+i]=static_cast<uint8_t>((at+i)&255);append(out,p);at+=n;}
 Vec end(20);end[0]=69;end[1]=78;end[2]=68;end[3]=50;put32(end,4,bytes);put64(end,12,owner);append(out,end);return out;}
struct FakePipe:Pipe{uint64_t id{};Vec data;size_t pos{};unsigned starts{},cancels{};bool closeFault{};
 int start(Bytes f,uint32_t timeout)override{assert(!id&&timeout&&le16(f,8)==1000);id=le64(f,24);assert(id>0x200000000ULL);data=make_stream(id,70000);pos=0;++starts;return 1;}
 int read(uint64_t owner,std::span<uint8_t> b)override{assert(id==owner);if(pos==data.size()){id=0;return -5;}auto n=std::min({size_t(1231),b.size(),data.size()-pos});std::copy_n(data.data()+pos,n,b.data());pos+=n;return static_cast<int>(n);}
 int cancel(uint64_t owner)override{assert(id==owner);++cancels;if(closeFault)return -4;id=0;return -2;}uint64_t owned()const override{return id;}};
struct FakeSink:AudioSink{uint64_t id{},frames{},all{};unsigned opens{};bool ended{},closeFault{};
 int open(uint64_t o,unsigned rate)override{assert(!id&&o&&rate==22050);id=o;frames=0;ended=false;++opens;return 1;}
 int write(uint64_t o,uint64_t at,Bytes pcm)override{assert(id==o&&at==frames&&!ended&&pcm.size()%2==0);auto n=std::min<size_t>(137,pcm.size()/2);for(size_t i=0;i<n*2;++i)assert(pcm[i]==static_cast<uint8_t>((at*2+i)&255));frames+=n;all+=n;return static_cast<int>(n);}
 int end(uint64_t o)override{assert(id==o&&!ended);ended=true;return 0;}int poll(uint64_t o)override{assert(id==o&&ended);id=0;return 2;}int cancel(uint64_t o)override{assert(id==o);if(closeFault)return -4;id=0;return 0;}uint64_t owned()const override{return id;}};
static Vec short_wave(){Vec b(54);auto tag=[&](size_t i,std::string_view s){for(auto c:s)b[i++]=static_cast<uint8_t>(c);};tag(0,"RIFF");put32(b,4,46);tag(8,"WAVEfmt ");put32(b,16,18);put16(b,20,1);put16(b,22,1);put32(b,24,22050);put32(b,28,44100);put16(b,32,2);put16(b,34,16);put16(b,36,0);tag(38,"data");put32(b,42,8);for(unsigned i=0;i<8;++i)b[46+i]=static_cast<uint8_t>(i);return b;}
struct Windows:WindowsWorker{bool active{};unsigned starts{};bool start(const Voice&,std::span<const uint16_t> t,RenderLimits)override{assert(!active&&t.size()<=512);active=true;++starts;return true;}RenderResult poll()override{assert(active);active=false;return {RenderStatus::success,short_wave()};}void cancel()override{active=false;}bool owned()const override{return active;}};
struct Nano:NanoWorker{bool start(const NanoRender&)override{assert(false);return false;}RenderResult poll()override{assert(false);return {RenderStatus::failure,{}};}void cancel()override{}bool owned()const override{return false;}};
int main(){const Voice v{U16{70,105,120,116,117,114,101},U16{100,101,45,68,69}};VoiceSettings prefs{2,1,true,true,v.label,1};CatalogProof catalog{{v},1,10000000};U16 longText(1000,65),shortText{65,66};
 Windows w;Nano n;FakeSink sink;FakePipe pipe;Host old(w,n,sink);assert(!old.begin(prefs,1,1,0,0,3,{longText},100));
 LongWindowsAdapter longWorker(pipe,sink);Host host(w,n,sink,nullptr,{},&longWorker);assert(host.begin(prefs,1,1,0,0,3,{shortText,longText},100));const auto ticket=host.ticket();Status state=Status::pending;for(uint64_t t=101;t<10000&&host.ticket();++t){assert(host.ticket()==ticket);state=host.step(1,true,catalog,t);}assert(state==Status::complete&&!pipe.owned()&&!sink.owned()&&!host.ticket()&&w.starts==1&&pipe.starts==1&&sink.opens==2&&sink.all==35004);
 assert(host.begin(prefs,1,2,0,0,3,{longText},10000));for(uint64_t t=10001;t<10500&&(!sink.owned()||!sink.frames);++t)host.step(1,true,catalog,t);assert(sink.owned()&&sink.frames>0);pipe.closeFault=true;sink.closeFault=true;assert(host.cancel()==Status::quarantine&&host.ticket()&&longWorker.owned());assert(!host.begin(prefs,1,3,0,0,3,{longText},11000));pipe.closeFault=false;sink.closeFault=false;assert(host.step(1,false,catalog,11000)==Status::cancelled&&!host.ticket()&&!pipe.owned()&&!sink.owned());
 std::cout<<"OK:outer generation short+long exact provider choice, 35004 fake frames, no split, cancellation quarantine\n";
}
