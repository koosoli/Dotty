#include "native-speech-port.hpp"
#include "normalize.hpp"
#include <cassert>
#include <iostream>
#include <fstream>
using namespace dotty_reply_audio;
struct FakeSink:AudioSink {uint64_t id{},offset{},written{};unsigned opens{},cancels{},drains{};bool ended{},fault{};
 int open(uint64_t owner,unsigned rate)override{assert(rate==24000);if(id||!owner)return -1;id=owner;offset=0;ended=false;++opens;return 1;}
 int write(uint64_t owner,uint64_t at,Bytes pcm)override{assert(owner==id&&at==offset&&!ended&&pcm.size()%2==0);auto n=std::min<size_t>(200,pcm.size()/2);offset+=n;written+=n;return static_cast<int>(n);}
 int end(uint64_t owner)override{assert(owner==id&&!ended);ended=true;return 0;}
 int poll(uint64_t owner)override{assert(owner==id&&ended);id=0;++drains;return 2;}
 int cancel(uint64_t owner)override{assert(owner==id);++cancels;if(fault)return -1;id=0;return 0;}
 uint64_t owned()const override{return id;}};
struct FakeSpeech:SpeechPort{bool running{};unsigned count{},stops{};uint32_t mode{},seq{};std::wstring text;
 bool active()const override{return running;}
 bool begin(const SpeechIntent& i,uint64_t)override{assert(!running&&i.route&&i.sequence&&!i.text.empty()&&(i.mode==0?i.flags==3&&i.gesture==0:i.flags==5&&i.gesture));running=true;++count;seq=i.sequence;mode=i.mode;text=i.text;return true;}
 void stop()override{if(running){running=false;++stops;text.clear();}}};
static Preferences prefs(uint64_t rev,bool enabled=true,bool automatic=true){Preferences p;p.revision=rev;p.sound=enabled;p.voice.revision=rev;p.voice.automatic=automatic;p.voice.read_button=true;p.volume=30;return p;}
static dotty_reply::Observation obs(uint32_t gen,std::wstring_view id,std::wstring_view text,bool busy=false,bool trusted=true){dotty_reply::Observation o;o.generation=gen;o.trusted=trusted;o.latest=true;o.busy=busy;o.id=id;o.text=text;return o;}
static uint32_t read32(std::ifstream& f){unsigned char b[4]{};f.read(reinterpret_cast<char*>(b),4);assert(f);return uint32_t(b[0])|(uint32_t(b[1])<<8)|(uint32_t(b[2])<<16)|(uint32_t(b[3])<<24);}
static U16 read16(std::ifstream& f,size_t n){assert(n<=36000);U16 b(n);f.read(reinterpret_cast<char*>(b.data()),static_cast<std::streamsize>(n*2));assert(f);return b;}
static void check_normalization(const char* path){std::ifstream f(path,std::ios::binary);assert(f);auto total=read32(f);assert(total>65000&&total<100000);for(uint32_t i=0;i<total;++i){auto raw=read16(f,read32(f)),expected=read16(f,read32(f));if(normalized(raw)!=expected){std::cerr<<"normalization mismatch at "<<i<<"\n";std::abort();}}assert(f.peek()==EOF);std::cout<<"exact normalization cases "<<total<<"\n";}
int main(int argc,char** argv){assert(argc==3);check_normalization(argv[2]);std::ofstream f(argv[1],std::ios::binary);assert(f);for(unsigned i=0;i<3;++i)for(unsigned volume:{1u,30u,100u}){const auto b=pcm(static_cast<Preset>(i),volume);assert(!b.empty()&&b.size()<=7200);f.write(reinterpret_cast<const char*>(b.data()),static_cast<std::streamsize>(b.size()));}f.close();assert(pcm(Preset::pop,0).empty()&&pcm(Preset::pop,101).empty());
 FakeSink sink;FakeSpeech speech;Bridge audio(speech,sink);assert(audio.settings(prefs(1)));ReplyLifecycle life;dotty_reply::Preferences rp;dotty_reply::OwnerFacts facts;Owner current;current.exact_remote=true;uint64_t now=100;auto accept=[&](auto o){auto result=life.observe(o,rp,facts,now);audio.observe(life,result,current,now);return result;};
 assert(accept(obs(1,L"old",L"previous reply")).change==Change::baseline);assert(!sink.opens&&!speech.count);
 now=200;current.busy=true;assert(accept(obs(1,L"new",L"partial",true)).change==Change::arrival);assert(sink.opens==1&&sink.id);auto seq=life.sequence();
 now=500;assert(accept(obs(1,L"new",L"streaming",true)).change==Change::stream);assert(life.sequence()==seq&&sink.opens==1);
 now=1000;current.busy=false;assert(accept(obs(1,L"new",L"final complete")).change==Change::stream);for(unsigned i=0;i<20;++i)audio.tick(life,current,now);assert(sink.drains==1&&!sink.id&&!speech.count);
 now=1849;audio.tick(life,current,now);assert(!speech.count);now=1850;audio.tick(life,current,now);assert(speech.count==1&&speech.mode==0&&speech.text==L"final complete"&&speech.seq==seq);audio.tick(life,current,now);assert(speech.count==1);
 current.foreground_local=true;current.trusted_gesture=true;current.reply_panel=true;current.gesture=1;assert(audio.manual(life,current,now)&&!speech.active()&&speech.stops==1);assert(!audio.manual(life,current,now));current.gesture=2;assert(audio.manual(life,current,now)&&speech.mode==1&&speech.count==2);current.gesture=3;assert(audio.user_stop(current));assert(!speech.active());assert(!audio.user_stop(current));
 now=1900;auto m=obs(1,L"new",L"final complete");m.imageId=L"new";assert(accept(m).change==Change::media);assert(sink.opens==1);auto prior=obs(1,L"new",L"final complete");assert(life.request_reply(prior));now=2000;assert(accept(obs(1,L"new",L"requested same ID answer")).change==Change::arrival);assert(sink.opens==2);current.calling=true;audio.tick(life,current,now);assert(!sink.id&&!speech.active());current.calling=false;now=3000;audio.tick(life,current,now);assert(speech.count==2);
 now=3100;assert(accept(obs(1,L"other",L"notify after call")).change==Change::arrival);assert(sink.opens==3);sink.fault=true;current.calling=true;audio.tick(life,current,now);assert(sink.id&&audio.sound_active());current.calling=false;sink.fault=false;audio.tick(life,current,now);assert(!sink.id&&!audio.sound_active());
 now=3200;current.exact_remote=false;accept(obs(1,L"other",L"notify after call",false,false));now=3300;current.exact_remote=true;accept(obs(1,L"other",L"notify after call"));assert(sink.opens==3&&!speech.active());
 now=3400;accept(obs(2,L"other scope",L"old history"));assert(sink.opens==3);now=3500;accept(obs(2,L"fresh",L"new scope arrival"));assert(sink.opens==4);audio.stop();
 // Clippy independent preference override: disabled normal sound, enabled Clippy
 // sound. Then toggle automatic off before quiet boundary, so no speech replay.
 auto p=prefs(2,false,true);p.clippy=true;p.clippySound=true;assert(audio.settings(p));now=3600;accept(obs(2,L"clippy",L"Clippy reply"));assert(sink.opens==5);p.revision=3;p.voice.revision=3;p.voice.automatic=false;assert(audio.settings(p));now=5000;for(unsigned i=0;i<30;++i)audio.tick(life,current,now);assert(speech.count==2);audio.stop();
 // Disconnected settings preview exact one-use gesture only, no remote trust.
 current.exact_remote=false;current.settings_panel=true;current.reply_panel=false;current.gesture=4;assert(audio.preview_sound(current,Preset::tap,30));assert(!audio.preview_sound(current,Preset::tap,30));for(unsigned i=0;i<20;++i)audio.tick(life,current,now);assert(!sink.id&&sink.opens==6);current.gesture=5;assert(audio.preview_sound(current,Preset::bubble,30));current.foreground_local=false;audio.tick(life,current,now);assert(!sink.id&&sink.opens==7);
 std::cout<<"OK:reply-audio baseline stream media scope gesture opt-in cancellation fake-sink only\n";
}
