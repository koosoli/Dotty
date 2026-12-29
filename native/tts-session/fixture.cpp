#define NOMINMAX
#include <windows.h>
#include <cassert>
#include <iostream>
#include "memory-adapters.hpp"
extern "C" unsigned dotty_fake_tick(std::uint64_t,unsigned);
extern "C" int dotty_fake_fault(unsigned,unsigned);
extern "C" std::uint64_t dotty_fake_stat(unsigned);
extern "C" int dotty_fake_clear(void);
using namespace dotty_tts;
static U16 u16(std::string_view s){U16 out;for(auto c:s)out.push_back(static_cast<unsigned char>(c));return out;}
static Vec dsv(const std::vector<std::pair<std::string_view,std::string_view>>& v){Vec b{'D','S','V','1',0,0};put16(b,4,static_cast<std::uint16_t>(v.size()));for(auto [name,lang]:v){const auto p=b.size();b.resize(p+4);put16(b,p,static_cast<std::uint16_t>(name.size()));put16(b,p+2,static_cast<std::uint16_t>(lang.size()));b.insert(b.end(),name.begin(),name.end());b.insert(b.end(),lang.begin(),lang.end());}return b;}
struct FakePack: PinnedNano {PackEvidence e{};FakePack(){e.directory={{{1,2,3}}};e.entries=6;e.directory_pinned=e.exact_app_root=e.non_redirected=true;for(std::size_t i=0;i<6;++i)e.files[i]={names[i],hashes[i],{{{1,2,i+4}}},1024,true,true,true};}PackEvidence revalidate() const override{return e;}};
static std::unique_ptr<PinnedNano> fake_pin(){return std::make_unique<FakePack>();}
static Vec wave(){Vec b(44+2400);for(auto [at,s]:std::array<std::pair<std::size_t,std::string_view>,3>{{{0,"RIFF"},{8,"WAVEfmt "},{36,"data"}}})for(std::size_t j=0;j<s.size();++j)b[at+j]=static_cast<std::uint8_t>(s[j]);put32(b,4,static_cast<std::uint32_t>(b.size()-8));put32(b,16,16);put16(b,20,1);put16(b,22,1);put32(b,24,24000);put32(b,28,48000);put16(b,32,2);put16(b,34,16);put32(b,40,static_cast<std::uint32_t>(b.size()-44));return b;}
struct FakeNano: NanoWorker {unsigned starts{},mode{};bool active{},resist{};bool start(const NanoRender& n) override{if(active||!n.generation||!n.settings_revision||n.fixed_argument!="--render"||!n.pinned||!pack_valid(n.pinned->revalidate()))return false;active=true;++starts;return true;}
    RenderResult poll() override{if(!active)return {RenderStatus::failure,{}};active=false;if(mode==1||(mode==3&&starts%2==0))return {RenderStatus::known_empty,{}};if(mode==2)return {RenderStatus::failure,Vec{1}};return {RenderStatus::success,wave()};}
    void cancel() override{if(!resist)active=false;}bool owned() const override{return active;}};
struct CountSink:SinkAdapter {std::uint64_t count{},drains{};unsigned last_rate{};int open(std::uint64_t t,unsigned rate) override{last_rate=rate;return SinkAdapter::open(t,rate);}int write(std::uint64_t t,std::uint64_t off,Bytes b) override{const auto n=SinkAdapter::write(t,off,b);if(n>0)count+=static_cast<unsigned>(n);return n;}int poll(std::uint64_t t) override{const auto r=SinkAdapter::poll(t);if(r==2)++drains;return r;}};
static CatalogProof proof(){Vec raw(32768);const int n=dotty_sapi_list(raw.data(),raw.size());assert(n>0);raw.resize(static_cast<std::size_t>(n));const auto expected=dsv({{"Microsoft Hedda Desktop","de-DE"},{"Microsoft David Desktop","en-US"},{"Microsoft Zira Desktop","en-US"}});auto p=compare_catalog(raw,expected,9,GetTickCount64());if(!p){std::cout<<"Voice list differs from prior vetted same-account labels/order; fixture unavailable\n";std::exit(2);}return *p;}
static Status pump(Host& h,const CatalogProof& p){for(unsigned i=0;i<200000;++i){const auto t=h.ticket();if(dotty_sink_owned()==t&&t)dotty_fake_tick(t,16);const auto result=h.step(9,true,p,GetTickCount64());if(result!=Status::pending)return result;}return Status::quarantine;}
int main(){const auto p=proof();MemorySapi w;FakeNano n;CountSink sink;const auto de=u16("Guten Morgen, dies ist ein kurzer Test."),en=u16("Good morning, this is a short test.");VoiceSettings s{2,1,true,true,{},9};
    // Real bounded SAPI memory renderer and fake sink; actual selected locale.
    Host h(w,n,sink);assert(h.begin(s,1,1,1,1,5,{de,de},GetTickCount64()));assert(pump(h,p)==Status::complete);assert(h.completed()==2&&sink.count==2*82878&&sink.drains==2&&!w.owned()&&!sink.owned());assert(!h.begin(s,1,1,1,1,5,{de},GetTickCount64()));
    s.language=0;assert(h.begin(s,1,2,2,1,5,{en},GetTickCount64()));assert(pump(h,p)==Status::complete);assert(sink.count==2*82878+69768&&sink.drains==3);
    // Exact worker cancel before any sink, no replay after generation change.
    assert(h.begin(s,1,3,3,1,5,{en},GetTickCount64()));assert(h.step(9,true,p,GetTickCount64())==Status::pending&&w.owned());assert(h.cancel()==Status::cancelled&&!w.owned()&&!sink.owned());assert(sink.drains==3);
    // Synthetic timeout and bounded cap: actual memory worker, never sink.
    Host timeout(w,n,sink,nullptr,{2097152,1});assert(timeout.begin(s,1,1,1,1,5,{en},GetTickCount64()));assert(pump(timeout,p)==Status::unavailable&&!w.owned());Host tiny(w,n,sink,nullptr,{2,5000});assert(tiny.begin(s,1,1,1,1,5,{en},GetTickCount64()));assert(pump(tiny,p)==Status::unavailable&&!w.owned());assert(sink.drains==3);
    // Fake Nano success with fixed pack proof and 24k null sink, then exact
    // known-empty fallback to real memory SAPI on next segment, one owner.
    s.engine=0;s.language=1;n.mode=3;Host mixed(w,n,sink,fake_pin);assert(mixed.begin(s,1,1,1,1,5,{de,de},GetTickCount64()));const auto before=sink.count;assert(pump(mixed,p)==Status::complete&&mixed.completed()==2&&n.starts==2);assert(sink.count-before==1200+82878&&sink.drains==5);
    // Unknown/partial Nano result must not trigger SAPI. Explicit Nano no
    // fallback if package unavailable. Auto known missing can fallback.
    n.mode=2;assert(mixed.begin(s,1,2,2,1,5,{de},GetTickCount64()));assert(pump(mixed,p)==Status::unavailable&&!w.owned()&&sink.drains==5);
    s.engine=1;Host missing(w,n,sink);assert(missing.begin(s,1,1,1,1,5,{de},GetTickCount64()));assert(pump(missing,p)==Status::unavailable&&!w.owned());s.engine=0;assert(missing.begin(s,1,2,2,1,5,{de},GetTickCount64()));assert(pump(missing,p)==Status::complete&&sink.drains==6);
    // Cancel with fake sink in-flight; exact ownership quarantine on Stop fault.
    n.mode=0;assert(mixed.begin(s,1,3,3,1,5,{de},GetTickCount64()));assert(mixed.step(9,true,p,GetTickCount64())==Status::pending);assert(mixed.step(9,true,p,GetTickCount64())==Status::pending);assert(mixed.step(9,true,p,GetTickCount64())==Status::pending&&sink.owned());assert(dotty_fake_fault(1,0)==0);assert(mixed.cancel()==Status::quarantine&&sink.owned());assert(!mixed.begin(s,1,4,4,1,5,{de},GetTickCount64()));assert(dotty_fake_fault(0,0)==0);assert(mixed.cancel()==Status::cancelled&&!sink.owned()&&dotty_fake_stat(2)==16);
    // Stale route/settings during Nano render; uncooperative fake child
    // blocks successor until actual exact fake drain.
    n.resist=true;assert(mixed.begin(s,1,4,4,1,5,{de},GetTickCount64()));assert(mixed.step(9,true,p,GetTickCount64())==Status::pending&&n.owned());assert(mixed.step(10,true,p,GetTickCount64())==Status::quarantine&&n.owned());n.resist=false;assert(mixed.cancel()==Status::cancelled&&!n.owned());
    // Official route remains one-use handoff, not local or audible success.
    s.engine=3;assert(mixed.begin(s,1,5,5,1,5,{de},GetTickCount64()));assert(mixed.step(9,true,p,GetTickCount64())==Status::official_delegate);const auto t=mixed.ticket();assert(mixed.claim_official(9,true)&&!mixed.claim_official(9,true));assert(mixed.cancel()==Status::quarantine);assert(mixed.official_settled(t+1,9,true,true)==Status::pending);assert(mixed.official_settled(t,9,true,true)==Status::cancelled&&!mixed.ticket());
    // Normal official settlement is distinct from locally drained speech.
    assert(mixed.begin(s,1,6,6,1,5,{de},GetTickCount64()));assert(mixed.step(9,true,p,GetTickCount64())==Status::official_delegate);const auto official=mixed.ticket();assert(mixed.claim_official(9,true));assert(mixed.official_settled(official,9,true,true)==Status::official_closed&&!mixed.ticket());
    // First-segment known-empty Nano transition (Blood phase 2) can safely
    // dispatch verified Windows once, not just later phase-3 segments.
    s.engine=0;n.mode=1;const auto before_first=sink.count;assert(mixed.begin(s,1,7,7,1,5,{de},GetTickCount64()));assert(pump(mixed,p)==Status::complete);assert(sink.count-before_first==82878);
    // A prior completed segment means unknown failure later is PARTIAL, not
    // unavailable, and no retry of prior audio or Windows fallback.
    n.mode=0;assert(mixed.begin(s,1,8,8,1,5,{de,de},GetTickCount64()));for(unsigned i=0;i<1000&&mixed.completed()==0;++i){const auto owner=mixed.ticket();if(dotty_sink_owned()==owner&&owner)dotty_fake_tick(owner,16);assert(mixed.step(9,true,p,GetTickCount64())==Status::pending);}assert(mixed.completed()==1);n.mode=2;const auto before_partial=sink.count;assert(pump(mixed,p)==Status::partial&&!w.owned()&&sink.count==before_partial);
    // Fake sink accepts exact alternate 24k profile only; no physical API.
    assert(dotty_sink_open(99,1,44100,1,16)==-1);assert(dotty_sink_open(99,0,24000,1,16)==-1);assert(dotty_fake_clear()==0);
    std::cout<<"OK:tts-host actual SAPI memory DE/EN, multisegment, fake Nano24k, unknown failure, bounded cancel/drain, official delegation\n";
}
