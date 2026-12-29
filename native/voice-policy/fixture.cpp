#include "voice-host.hpp"
#include <cassert>
#include <fstream>
#include <iterator>
#include <iostream>
using namespace dotty_voice_host;
using Vec=std::vector<std::uint8_t>;
static void put16(Vec& b,std::size_t p,std::uint16_t x){b[p]=static_cast<std::uint8_t>(x);b[p+1]=static_cast<std::uint8_t>(x>>8);}
static void put32(Vec& b,std::size_t p,std::uint32_t x){put16(b,p,static_cast<std::uint16_t>(x));put16(b,p+2,static_cast<std::uint16_t>(x>>16));}
static U16 u16(std::string_view s){U16 out;for(auto c:s)out.push_back(static_cast<unsigned char>(c));return out;}
static Vec dsv(const std::vector<std::pair<std::string_view,std::string_view>>& v){Vec b{'D','S','V','1',0,0};put16(b,4,static_cast<std::uint16_t>(v.size()));for(auto [name,lang]:v){const auto p=b.size();b.resize(p+4);put16(b,p,static_cast<std::uint16_t>(name.size()));put16(b,p+2,static_cast<std::uint16_t>(lang.size()));b.insert(b.end(),name.begin(),name.end());b.insert(b.end(),lang.begin(),lang.end());}return b;}
struct FakePack: PinnedNano {PackEvidence e{};FakePack(){e.directory={{{1,2,3}}};e.entries=6;e.directory_pinned=e.exact_app_root=e.non_redirected=true;for(std::size_t i=0;i<6;++i)e.files[i]={names[i],hashes[i],{{{1,2,i+4}}},1024,true,true,true};}PackEvidence revalidate() const override{return e;}};
static Vec wave(){Vec b(44+2400);for(auto [at,s]:std::array<std::pair<std::size_t,std::string_view>,4>{{{0,"RIFF"},{8,"WAVEfmt "},{36,"data"},{0,"RIFF"}}})for(std::size_t j=0;j<s.size();++j)b[at+j]=static_cast<std::uint8_t>(s[j]);put32(b,4,static_cast<std::uint32_t>(b.size()-8));put32(b,16,16);put16(b,20,1);put16(b,22,1);put32(b,24,24000);put32(b,28,48000);put16(b,32,2);put16(b,34,16);put32(b,40,static_cast<std::uint32_t>(b.size()-44));return b;}
int main(int argc,char** argv){assert(argc==2);std::ifstream in(argv[1],std::ios::binary);assert(in);const Vec all{std::istreambuf_iterator<char>(in),{}};std::size_t at=0;unsigned count=0;
for(unsigned e=0;e<4;++e)for(unsigned l=0;l<2;++l)for(unsigned a=0;a<2;++a)for(unsigned r=0;r<2;++r){const auto len=le32(all,at);at+=4;assert(at+len<=all.size());const auto b=Bytes(all).subspan(at,len);at+=len;const auto s=settings(b,9);assert(s&&s->engine==e&&s->language==l&&s->automatic==(a==1)&&s->read_button==(r==1)&&s->preferred==U16({65,0xd800,32,72,68}));assert(!settings(b,0));++count;}assert(count==32&&at==all.size());
const auto native=dsv({{"English desktop","en-US"},{"German desktop","de-DE"},{"German HD","DE-at"},{"English natural","en-GB"}});const auto proof=compare_catalog(native,native,9,100);assert(proof&&proof->voices.size()==4);assert(!compare_catalog(native,dsv({{"Different","en"}}),9,100));assert(!compare_catalog(native,native,0,100));assert(!compare_catalog(native,native,9,UINT64_MAX));
VoiceSettings s{0,1,true,true,{},9};assert(select(s,*proof,101)->label==u16("German HD"));s.preferred=u16("English desktop");assert(select(s,*proof,101)->label==s.preferred);s.preferred={};assert(!select(s,*proof,300100));auto wrong=s;wrong.revision=10;assert(!select(wrong,*proof,101));
const auto dupe=dsv({{"German HD","de"},{"German HD","de"}});assert(!select(s,*compare_catalog(dupe,dupe,9,100),101));
assert(catalog(dsv({{"\xef\xbb\xbf\xf0\x9f\x98\x80 HD","de"}}))->front().label==U16({0xfeff,0xd83d,0xde00,32,72,68}));
for(const auto& b:{dsv({{"\xc0\x80","de"}}),dsv({{"\xed\xa0\x80","de"}}),dsv({{"\xf4\x90\x80\x80","de"}}),dsv({{"A\x01","de"}}),dsv({{"A","de_DE"}}),Vec{'D','S','V','1',0,0,1}})assert(!catalog(b));
FakePack p;assert(pack_valid(p.e));for(std::size_t i=0;i<6;++i){auto bad=p.e;bad.files[i].sha256="wrong";assert(!pack_valid(bad));bad=p.e;bad.files[i].non_redirected=false;assert(!pack_valid(bad));bad=p.e;bad.files[i].bytes=64000001;assert(!pack_valid(bad));}auto bad=p.e;bad.files[5].id=bad.files[0].id;assert(!pack_valid(bad));bad=p.e;bad.entries=7;assert(!pack_valid(bad));
const auto text=u16("Hallo!");const auto w=wave();assert(nano_wave(w));auto corrupt=w;corrupt[24]=1;assert(!nano_wave(corrupt));assert(!nano_wave(Bytes(w).first(w.size()-2)));
Session j;assert(j.start(s,1,1,1,1,5,text));auto t=j.ticket();assert(!j.windows(t,9,true,*proof,101));auto prep=j.prepare_nano(t,9,true,std::make_unique<FakePack>());assert(prep&&prep->fixed_argument=="--render"&&prep->text==text);assert(!j.claim_launch(*prep,10,true));assert(j.claim_launch(*prep,9,true));assert(!j.claim_launch(*prep,9,true));assert(!j.nano_complete(t,9,true,false,0,w));assert(j.nano_complete(t,9,true,true,0,w));assert(!j.nano_complete(t,9,true,true,0,w));assert(!j.windows(t,9,true,*proof,101));assert(!j.finish(t,false));assert(j.finish(t,true));assert(!j.start(s,1,1,1,1,5,text));
assert(j.start(s,1,2,2,1,5,text));t=j.ticket();assert(!j.prepare_nano(t,9,true,nullptr));assert(j.windows(t,9,true,*proof,101));assert(!j.windows(t,9,true,*proof,101));assert(j.finish(t,true));
assert(j.start(s,1,3,3,1,5,text));t=j.ticket();prep=j.prepare_nano(t,9,true,std::make_unique<FakePack>());assert(prep&&j.claim_launch(*prep,9,true));assert(!j.nano_complete(t,9,true,true,5,{}));assert(j.windows(t,9,true,*proof,101));assert(!j.nano_complete(t,9,true,true,0,w));assert(j.finish(t,true));
assert(j.start(s,1,4,4,1,5,text));t=j.ticket();prep=j.prepare_nano(t,9,true,std::make_unique<FakePack>());assert(prep&&j.claim_launch(*prep,9,true));assert(!j.nano_complete(t,9,true,true,6,{}));assert(!j.windows(t,9,true,*proof,101));assert(j.finish(t,true));
assert(j.start(s,1,5,5,1,5,text));t=j.ticket();prep=j.prepare_nano(t,9,true,std::make_unique<FakePack>());assert(prep);static_cast<FakePack*>(prep->pinned.get())->e.entries=7;assert(!j.claim_launch(*prep,9,true));assert(!j.windows(t,9,true,*proof,101));j.cancel();assert(!j.finish(t,false));assert(!j.start(s,1,6,6,1,5,text));assert(j.finish(t,true));
s.engine=1;assert(j.start(s,1,6,6,1,5,text));t=j.ticket();assert(!j.prepare_nano(t,9,true,nullptr));assert(!j.windows(t,9,true,*proof,101));assert(j.finish(t,true));
s.engine=3;assert(j.start(s,1,7,7,1,5,text));t=j.ticket();assert(j.official(t,9,true));assert(!j.official(t,9,true));assert(!j.windows(t,9,true,*proof,101));assert(j.finish(t,true));
s.engine=2;assert(j.start(s,1,8,8,1,5,text));t=j.ticket();assert(j.windows(t,9,true,*proof,101));j.cancel();assert(!j.current(t,9,true));assert(j.finish(t,true));
std::cout<<"OK: voice-host settings=32, strict catalogs, pinned pack, one-use native generation, known-empty fallback, synthetic null PCM only\n";
}
