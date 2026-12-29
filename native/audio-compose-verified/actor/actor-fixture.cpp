#include "native-audio-backend.hpp"
#include "audio-settings.hpp"
#include <cassert>
#include <atomic>
#include <iostream>
#include <fstream>
using namespace dotty_reply_audio;
struct Shared{std::thread::id host=std::this_thread::get_id();std::atomic<unsigned> applies{},manuals{},previews{},stops{},settles{},destroyed{};std::atomic<bool> official{};std::atomic<uint64_t> clock{1000};};
struct FakeBackend:AudioActorBackend{Shared& s;std::thread::id owner=std::this_thread::get_id();bool active{},pending{};std::optional<SpeechReadStamp> lease,offer;
 explicit FakeBackend(Shared& x):s(x){assert(owner!=s.host);}
 ~FakeBackend(){check();assert(!active&&!pending&&!lease);++s.destroyed;}
 void check()const{assert(std::this_thread::get_id()==owner&&owner!=s.host);}
 bool apply(const AudioSnapshot& x,uint64_t)override{check();++s.applies;if(x.outcome.change==Change::arrival)pending=true;return true;}
 bool manual(const AudioSnapshot& x,Owner o,uint64_t)override{check();assert(o.gesture&&o.trusted_gesture&&o.reply_panel&&o.foreground_local);++s.manuals;active=true;pending=false;if(s.official){lease=SpeechReadStamp{77,x.prefs.revision,x.life.generation(),x.life.sequence(),std::wstring(x.life.id())};offer=lease;}return true;}
 bool preview(Owner o,Preset,unsigned v)override{check();assert(o.gesture&&o.settings_panel&&v<=100);++s.previews;active=true;return true;}
 void stop()override{check();if(active||pending)++s.stops;pending=false;if(!lease)active=false;}
 void tick(const AudioSnapshot*,uint64_t)override{check();}
 bool drained()const override{check();return !active&&!pending&&!lease;}
 bool needs_tick()const override{check();return !drained();}
 AudioStatus status()const override{check();return {0,active,false,pending,false,false,active?Status::pending:Status::idle};}
 std::optional<SpeechReadStamp> take_official()override{check();auto a=std::move(offer);offer.reset();return a;}
 void settled(const SpeechReadStamp& x,bool yes)override{check();if(yes&&lease&&*lease==x){lease.reset();active=false;++s.settles;}}};
static bool wait(std::function<bool()> done){for(unsigned i=0;i<200;++i){if(done())return true;std::this_thread::sleep_for(std::chrono::milliseconds(2));}return false;}
static dotty_reply::Observation observation(uint32_t gen,std::wstring_view id,std::wstring_view text){dotty_reply::Observation o;o.generation=gen;o.trusted=o.latest=true;o.id=id;o.text=text;return o;}
static uint32_t read32(std::ifstream& f){unsigned char b[4]{};f.read(reinterpret_cast<char*>(b),4);assert(f);return uint32_t(b[0])|(uint32_t(b[1])<<8)|(uint32_t(b[2])<<16)|(uint32_t(b[3])<<24);}
static void check_settings(const char* path){std::ifstream f(path,std::ios::binary);assert(f);const auto n=read32(f);assert(n==2304);for(uint32_t i=0;i<n;++i){auto len=read32(f);assert(len>=119&&len<=90000);std::vector<uint8_t> b(len);f.read(reinterpret_cast<char*>(b.data()),len);std::array<uint8_t,9> expected{};f.read(reinterpret_cast<char*>(expected.data()),expected.size());assert(f);auto p=audio_settings(b,1);assert(p&&p->sound==bool(expected[0])&&p->clippy==bool(expected[1])&&p->clippySound==bool(expected[2])&&static_cast<unsigned>(p->preset)==expected[3]&&p->volume==expected[4]&&p->voice.automatic==bool(expected[5])&&p->voice.read_button==bool(expected[6])&&p->voice.engine==expected[7]&&p->voice.language==expected[8]);assert(!audio_settings(b,0));}assert(f.peek()==EOF);std::cout<<"exact typed audio settings "<<n<<"\n";}
int main(int argc,char** argv){assert(argc==2);check_settings(argv[1]);Shared s;AudioActor a([&]{return std::make_unique<FakeBackend>(s);},[&]{return s.clock.load();});ReplyLifecycle life;dotty_reply::Preferences rp;dotty_reply::OwnerFacts facts;Owner current;current.foreground_local=current.reply_panel=current.exact_remote=true;
 Preferences prefs;prefs.revision=1;prefs.voice.revision=1;prefs.voice.automatic=true;prefs.voice.read_button=true;
 auto obs=life.observe(observation(1,L"old",L"previous"),rp,facts,1000);assert(obs.change==Change::baseline);assert(a.snapshot({1,1000,11,1,life,obs,current,prefs}));assert(wait([&]{return s.applies==1;}));
 obs=life.observe(observation(1,L"fresh",L"new synthetic"),rp,facts,1001);assert(obs.change==Change::arrival);s.clock=1001;assert(a.snapshot({2,1001,11,1,life,obs,current,prefs}));assert(wait([&]{return s.applies==2&&a.status().pending;}));
 Owner gesture=current;gesture.gesture=1;gesture.trusted_gesture=true;GestureBinding exact{11,1,1,life.generation(),life.sequence()};assert(a.manual(gesture,exact));assert(wait([&]{return s.manuals==1;}));assert(!a.manual(gesture,exact));
 // A mismatched local generation or reply sequence is always dropped on actor.
 gesture.gesture=2;auto wrong=exact;++wrong.local_generation;assert(a.manual(gesture,wrong));std::this_thread::sleep_for(std::chrono::milliseconds(25));assert(s.manuals==1);gesture.gesture=3;assert(a.stop(gesture));assert(wait([&]{return s.stops>0&&!a.status().local_speaking;}));
 // Exact official stamp must settle before shutdown, even after cancellation.
 s.official=true;gesture.gesture=4;assert(a.manual(gesture,exact));std::optional<SpeechReadStamp> lease;assert(wait([&]{lease=a.take_official();return lease.has_value();}));assert(lease->message==L"fresh"&&lease->ticket==77);a.invalidate();std::this_thread::sleep_for(std::chrono::milliseconds(30));assert(a.status().local_speaking);auto stale=*lease;++stale.ticket;assert(a.settled(stale,true));std::this_thread::sleep_for(std::chrono::milliseconds(20));assert(!s.settles);assert(a.settled(*lease,true));assert(wait([&]{return s.settles==1&&!a.status().local_speaking;}));
 // Disconnected settings preview with exact local context, not remote route.
 ReplyLifecycle disconnected;Owner settings;settings.foreground_local=settings.settings_panel=true;s.clock=2000;assert(a.snapshot({3,2000,11,2,disconnected,{},settings,prefs}));assert(wait([&]{return s.applies==3;}));settings.gesture=5;settings.trusted_gesture=true;assert(a.preview(settings,{11,2,1,0,disconnected.sequence()},Preset::tap,30));assert(wait([&]{return s.previews==1;}));s.clock=8001;assert(wait([&]{return !a.status().local_speaking;}));a.shutdown();assert(wait([&]{return a.join_if_drained();}));assert(s.destroyed==1);std::cout<<"OK:audio actor fake-only dedicated owner, exact gestures, stale snapshot, official settlement, drained shutdown\n";
}
