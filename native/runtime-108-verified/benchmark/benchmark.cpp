#include "normalize.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
#include <iomanip>
#include <numeric>
extern "C" uint32_t speech_normalize_utf16(const uint16_t*,size_t,uint16_t*,size_t);
extern "C" int32_t blood_thread_enter(void);
extern "C" void blood_thread_leave(void);
extern "C" int32_t blood_last_trap_code(void);
using dotty_reply_audio::U16;
using dotty_reply_audio::normalized;
static U16 units(std::u16string_view s){return U16(s.begin(),s.end());}
static U16 repeat(std::u16string_view s,size_t cap){U16 out;out.reserve(cap);while(out.size()<cap){const auto n=std::min(s.size(),cap-out.size());out.insert(out.end(),s.begin(),s.begin()+static_cast<std::ptrdiff_t>(n));}return out;}
static U16 blood(U16 const& text){U16 out(text.size()*3);const auto n=speech_normalize_utf16(text.data(),text.size(),out.data(),out.size());assert(n&&n<=out.size()+1&&blood_last_trap_code()==0);out.resize(n-1);return out;}
using Cases=std::vector<U16>;
static uint64_t consume(U16 const& x){uint64_t c=x.size();for(auto v:x)c=(c*33u)^v;return c;}
static std::pair<double,uint64_t> measure(Cases const& cases,bool native,unsigned repeats){using namespace std::chrono;uint64_t h=0;const auto start=steady_clock::now();for(unsigned i=0;i<repeats;++i)for(auto const& s:cases){auto out=native?blood(s):normalized(s);h^=consume(out)+i;}return {duration<double,std::micro>(steady_clock::now()-start).count(),h};}
static double median(std::vector<double> x){std::sort(x.begin(),x.end());return x[x.size()/2];}
static void benchmark(std::string_view name,Cases const& cases,unsigned repetitions,unsigned rounds){assert(!cases.empty()&&rounds%2);for(auto const& s:cases)assert(normalized(s)==blood(s));auto a=measure(cases,false,1),b=measure(cases,true,1);assert(a.second==b.second);std::vector<double> cxx,bl;for(unsigned i=0;i<rounds;++i){if(i%2){b=measure(cases,true,repetitions);a=measure(cases,false,repetitions);}else{a=measure(cases,false,repetitions);b=measure(cases,true,repetitions);}assert(a.second==b.second);cxx.push_back(a.first);bl.push_back(b.first);}const auto c=median(cxx),n=median(bl),ops=double(cases.size())*repetitions;std::cout<<std::fixed<<std::setprecision(3)<<name<<" cases="<<cases.size()<<" ops/round="<<ops<<" C++_us/op="<<c/ops<<" Blood_us/op="<<n/ops<<" ratio="<<n/c<<" checksum="<<a.second<<"\n";}
int main(){assert(blood_thread_enter()==0);const std::u16string_view plain=u"Guten Morgen. Dies ist ein rein synthetischer Test ohne echte Nutzerdaten. ";const std::u16string_view marked=u"# Abschnitt\n **Gr\u00fc\u00dfe** - Text\n * Probe \u2014 \u201eZitat\u201c \u2026 a-b \u03b1-\u03b2\n";const std::u16string_view unicode=u"\U00010400-\U00010428 \u4e2d-\u6587 \u00a0\u2028# Kopf\n* Liste \u2026 \ufeff";Cases typical,medium,longs,adversarial;for(unsigned i=0;i<180;++i)typical.push_back(repeat(i%3==0?plain:i%3==1?marked:unicode,24+(i*37)%360));for(unsigned i=0;i<36;++i)medium.push_back(repeat(i%2?marked:plain,512+(i*151)%2048));for(unsigned i=0;i<6;++i)longs.push_back(repeat(i%2?marked:unicode,9000+i*600));adversarial={repeat(u"\n",12000),repeat(u"\r\n\u2028\u2029\t",12000),repeat(u"\n ",11998),repeat(u"\u2026",12000),repeat(u"**",12000)};adversarial[2].push_back(u'x');adversarial[2].push_back(u'y');benchmark("typical",typical,8,7);benchmark("medium",medium,3,7);benchmark("long",longs,1,5);benchmark("adversarial",adversarial,1,3);blood_thread_leave();}
