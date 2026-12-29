#include "native-office-templates.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
#include <random>
extern "C" uint64_t dotty_office_template_frame(uint32_t,const uint8_t*,size_t,uint8_t*,size_t);
using dotty_export::Bytes;using dotty_office::Writer;
uint32_t rng=0x9b2d67c1;uint32_t rnd(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
Bytes raw(size_t n){Bytes b(n);for(auto& x:b)x=uint8_t(rnd());return b;}
Bytes slides(size_t count,size_t length){Bytes b;for(size_t i=0;i<count;++i){auto n=length;for(int j=0;j<4;++j)b.push_back(uint8_t(n>>(8*j)));auto x=raw(n);b.insert(b.end(),x.begin(),x.end());}return b;}
std::optional<Writer> legacy(uint32_t k,Bytes const& b){return k==1?dotty_office::rows(b):dotty_office::slides(b);}
int main(){assert(blood_thread_enter()==0);struct E{~E(){blood_thread_leave();}}e;std::array<uint8_t,65536> out{};size_t checks=0,denied=0;
 for(size_t i=0;i<2000;++i){uint32_t kind=i%2+1;size_t n=i<10?i:size_t(rnd()%11000);auto b=kind==1?raw(n):slides(1+i%8,n? n:1);auto old=legacy(kind,b);out.fill(165);auto got=dotty_office_template_frame(kind,b.data(),b.size(),out.data(),out.size());assert(blood_last_trap_code()==0);if(!old){assert(got==0&&std::all_of(out.begin(),out.end(),[](auto v){return v==165;}));denied++;}else{assert(got==old->frame.size()&&std::equal(old->frame.begin(),old->frame.end(),out.begin()));checks++;}}
 for(auto [kind,count,n]:{std::array<size_t,3>{1,1,128},std::array<size_t,3>{1,1,6000},std::array<size_t,3>{2,1,128},std::array<size_t,3>{2,8,128}}){auto b=kind==1?raw(n):slides(count,n);auto ref=legacy(uint32_t(kind),b);assert(ref);auto iterations=10000u;uint64_t ca=0,cb=0;auto t=std::chrono::steady_clock::now();for(unsigned i=0;i<iterations;++i){auto f=legacy(uint32_t(kind),b);assert(f);ca+=f->frame.size()+f->frame[i%f->frame.size()];}auto a=std::chrono::steady_clock::now();for(unsigned i=0;i<iterations;++i){auto got=dotty_office_template_frame(uint32_t(kind),b.data(),b.size(),out.data(),out.size());assert(got==ref->frame.size());cb+=got+out[i%got];}auto z=std::chrono::steady_clock::now();assert(ca==cb);std::cout<<"kind "<<kind<<" parts "<<count<<" bytes "<<n<<" C++ "<<std::chrono::duration<double,std::milli>(a-t).count()<<"ms Blood "<<std::chrono::duration<double,std::milli>(z-a).count()<<"ms checksum "<<ca<<"\n";}
 std::cout<<"PASS "<<checks<<" exact C++ opaque native frame parity, "<<denied<<" bounded refusals; no real documents or app\n";
}
