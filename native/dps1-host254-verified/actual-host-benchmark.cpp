#include "native-settings.hpp"
#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>
using namespace dotty_settings;
inline size_t code_units(Snapshot const& s){
 size_t total=0;for(size_t i=0;i<7;++i){if(s.text[i].size()>text_max[i])throw std::runtime_error("text size");total+=s.text[i].size();}return total;
}
// Fair alternative: reserve exact total once, otherwise identical C++ encoding.
inline Bytes frame_reserved(Snapshot const& s){
 Bytes b;b.reserve(119+code_units(s)*2);b.insert(b.end(),{'D','P','S','1'});for(auto v:s.boolean)b.push_back(uint8_t(v));for(auto v:s.number)put16(b,v);for(auto v:s.enums)b.push_back(v);
 for(auto const& p:s.panels){b.push_back(p?1:0);put16(b,p?p->first:0);put16(b,p?p->second:0);}
 for(auto const& p:s.coordinates){b.push_back(p?1:0);uint64_t bits=0;if(p){double n=*p;std::memcpy(&bits,&n,8);}for(unsigned i=0;i<8;i++)b.push_back(uint8_t(bits>>(8*i)));}
 for(size_t i=0;i<7;i++){auto const& text=s.text[i];put16(b,uint16_t(text.size()));for(auto c:text)put16(b,uint16_t(c));}
 if(settings_snapshot_valid(b.data(),b.size())!=1||blood_last_trap_code()!=0)throw std::runtime_error("typed settings invalid");return b;
}
static Snapshot decode(Bytes const& b){
 assert(settings_snapshot_valid(b.data(),b.size())==1&&blood_last_trap_code()==0);
 size_t at=4;
 auto byte=[&](){assert(at<b.size());return b[at++];};
 auto u16=[&](){uint16_t v=byte();return uint16_t(v|(uint16_t(byte())<<8));};
 auto u64=[&](){uint64_t v=0;for(unsigned i=0;i<8;i++)v|=uint64_t(byte())<<(i*8);return v;};
 Snapshot s;
 for(auto& v:s.boolean)v=byte()!=0;for(auto& v:s.number)v=u16();for(auto& v:s.enums)v=byte();
 for(auto& p:s.panels){auto tag=byte();auto w=u16(),h=u16();if(tag)p=std::pair{w,h};else p.reset();}
 for(auto& p:s.coordinates){auto tag=byte();auto bits=u64();double d=0;std::memcpy(&d,&bits,8);p=tag?std::optional<double>(d):std::nullopt;}
 for(auto& t:s.text){t.clear();auto n=u16();for(size_t i=0;i<n;++i)t.push_back(wchar_t(u16()));}
 assert(at==b.size());return s;
}
static Bytes fromhex(std::string const& s){
 auto nibble=[](char c){if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;throw std::runtime_error("hex");};
 assert(s.size()%2==0&&s.size()<=180000);Bytes out;out.reserve(s.size()/2);for(size_t i=0;i<s.size();i+=2)out.push_back(uint8_t(16*nibble(s[i])+nibble(s[i+1])));return out;
}
int main(){
 assert(blood_thread_enter()==0);
 std::ifstream f("frames.hex");assert(f);std::vector<Snapshot> cases;std::string line;
 while(std::getline(f,line)){if(!line.empty()&&line.back()=='\r')line.pop_back();auto b=fromhex(line);auto s=decode(b);assert(frame_reference(s)==b&&frame_reserved(s)==b&&frame(s)==b);cases.push_back(std::move(s));}
 assert(cases.size()==3660);
 Snapshot max=cases.front();for(size_t i=0;i<7;++i){max.text[i].resize(text_max[i]);for(size_t j=0;j<max.text[i].size();++j)max.text[i][j]=wchar_t(j%2?0xd800:0xdc00);}
 max.coordinates[0]=-0.0;max.coordinates[1]=std::numeric_limits<double>::max();assert(frame_reference(max).size()==84223&&frame_reference(max)==frame(max)&&frame_reference(max)==frame_reserved(max));
 auto bad=cases.front();bad.boolean[21]=true;bad.boolean[22]=false;bool rejected=false;try{(void)frame(bad);}catch(std::runtime_error const&){rejected=true;}assert(rejected);
 bad=cases.front();bad.text[3].clear();rejected=false;try{(void)frame(bad);}catch(std::runtime_error const&){rejected=true;}assert(rejected);
 bad=cases.front();bad.text[3].resize(21,L'x');rejected=false;try{(void)frame(bad);}catch(std::runtime_error const&){rejected=true;}assert(rejected);
 const auto run=[&](unsigned mode,bool largest){
  uint64_t sum=0;
  auto act=[&](Snapshot const& s){auto b=mode==0?frame_reference(s):mode==1?frame_reserved(s):frame(s);sum+=b.size();sum+=b.back();sum+=b[b.size()/2];};
  if(largest){for(unsigned i=0;i<300;++i)act(max);}else for(unsigned n=0;n<10;++n)for(auto const& s:cases)act(s);
  return sum;
 };
 for(bool largest:{false,true}){
  assert(run(0,largest)==run(1,largest)&&run(1,largest)==run(2,largest));
  for(unsigned round=0;round<6;++round)for(unsigned j=0;j<3;++j){auto mode=(round+j)%3;auto t=std::chrono::steady_clock::now();volatile auto sink=run(mode,largest);auto ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-t).count()/(largest?300:36600);std::cout<<(largest?"max ":"corpus ")<<mode<<" ns/frame "<<ns<<" checksum "<<sink<<"\n";}
 }
 blood_thread_leave();std::cout<<"PASS 3660 original host DTO and max + 3 guarded invalid cases; all three serialization paths exact\n";
}