#include "transcript_policy.h"
#include <array>
#include <vector>
#include <algorithm>
#include <cassert>
#include <chrono>
#include <iostream>
#include <optional>
#include <numeric>
extern "C" uint32_t dotty_dictation_transcript_range(const uint16_t*,size_t,uint32_t*,size_t);
extern "C" uint32_t dotty_dictation_insert_plan(const uint16_t*,size_t,uint32_t,uint32_t,uint32_t*,size_t);
extern "C" int32_t blood_thread_enter(void);
extern "C" void blood_thread_leave(void);
extern "C" int32_t blood_last_trap_code(void);
using U16=std::vector<uint16_t>;
// Exact canonical native/mic-coordinator/mic-coordinator.hpp:41-46 reference.
// Actual old JS takes selectionEnd, not selectionStart; at is insertion point.
static std::optional<std::pair<U16,size_t>> insert_draft(const U16& original,size_t at,const U16& text){
 if(original.size()>8000||at>original.size()||text.empty()||text.size()>8000)return std::nullopt;const bool left=at&&!dotty_text_space(original[at-1]),right=at<original.size()&&!dotty_text_space(original[at]);
 if(original.size()+text.size()+(left?1u:0u)+(right?1u:0u)>8000)return std::nullopt;
 U16 out;out.reserve(original.size()+text.size()+2);out.insert(out.end(),original.begin(),original.begin()+static_cast<std::ptrdiff_t>(at));if(left)out.push_back(32);out.insert(out.end(),text.begin(),text.end());if(right)out.push_back(32);const auto caret=out.size();out.insert(out.end(),original.begin()+static_cast<std::ptrdiff_t>(at),original.end());return std::pair<U16,size_t>{std::move(out),caret};
}
static uint64_t range_cases=0,plan_cases=0;
static void range(U16 const& raw){size_t at=999;auto n=dotty_transcript_range(raw.data(),raw.size(),&at);std::array<uint32_t,2> out{0x12345678,0x87654321};auto ok=dotty_dictation_transcript_range(raw.data(),raw.size(),out.data(),out.size());assert(ok==(n?1u:0u)&&blood_last_trap_code()==0);if(n)assert(out[0]==at&&out[1]==n);else assert((out==std::array<uint32_t,2>{0x12345678,0x87654321}));++range_cases;}
static void plan(U16 const& orig,uint32_t at,uint32_t n){U16 text(n<=8001?n:0,84);auto old=insert_draft(orig,at,text);std::array<uint32_t,4> out{99,98,97,96};auto ok=dotty_dictation_insert_plan(orig.data(),orig.size(),at,n,out.data(),out.size());assert(ok==(old?1u:0u)&&blood_last_trap_code()==0);if(!old){assert((out==std::array<uint32_t,4>{99,98,97,96}));++plan_cases;return;}assert(out[0]<=1&&out[1]<=1&&out[2]==old->second&&out[3]==old->first.size());U16 full(orig.begin(),orig.begin()+at);if(out[0])full.push_back(32);full.insert(full.end(),text.begin(),text.end());if(out[1])full.push_back(32);assert(full.size()==out[2]);full.insert(full.end(),orig.begin()+at,orig.end());assert(full==old->first);++plan_cases;}
int main(){assert(blood_thread_enter()==0);for(unsigned i=0;i<65536;++i){auto c=static_cast<uint16_t>(i);range({65,c,66});range({c,65,c});plan({c},0,1);plan({c},1,2);plan({65,c,66},1,1);plan({65,c,66},2,1);}
 uint32_t seed=0x5ca7a1;auto rnd=[&]{seed=seed*1664525u+1013904223u;return seed;};constexpr std::array<uint16_t,21> pool{65,66,32,9,10,13,11,12,160,5760,8192,8232,8233,8239,8287,12288,65279,0,55296,56320,65535};for(unsigned i=0;i<30000;++i){U16 t;const auto n=rnd()%64;for(unsigned j=0;j<n;++j)t.push_back((rnd()%3)==0?static_cast<uint16_t>(rnd()):pool[rnd()%pool.size()]);range(t);plan(t,rnd()%70,rnd()%70);}
 for(size_t n:{0u,1u,7998u,7999u,8000u,8001u,8191u,8192u,8193u}){range(U16(n,65));range(U16(n,32));if(n){U16 t(n,65);t[0]=32;t.back()=160;range(t);}for(uint32_t a:{0u,1u,4000u,8000u,8001u,UINT32_MAX})for(uint32_t l:{0u,1u,2u,7999u,8000u,8001u,UINT32_MAX}){plan(U16(n,65),a,l);plan(U16(n,32),a,l);}}
 for(auto raw:{U16{55296,56320},U16{65,55296,56320,66},U16{65,55296,65},U16{56320,65},U16{32,0,32},U16{32,11,32},U16{65,11,66},U16{32,65534,32}})range(raw);
 std::array<uint32_t,4> guard{11,22,33,44};const uint16_t a[]={65};assert(!dotty_dictation_transcript_range(a,1,guard.data(),1));assert(!dotty_dictation_insert_plan(a,1,0,1,guard.data(),3));assert((guard==std::array<uint32_t,4>{11,22,33,44}));assert(!dotty_dictation_insert_plan(a,1,0,UINT32_MAX,guard.data(),4));assert((guard==std::array<uint32_t,4>{11,22,33,44}));assert(blood_last_trap_code()==0);blood_thread_leave();std::cout<<"OK: exact native C transcript trim "<<range_cases<<" and C++ insert-plan "<<plan_cases<<" synthetic comparisons; no device\n";}
