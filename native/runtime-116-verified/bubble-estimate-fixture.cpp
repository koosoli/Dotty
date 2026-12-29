#include "reply-fit.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
#include <vector>
#include <array>
extern "C" uint64_t dotty_bubble_estimate(uint32_t panel,uint16_t const*source,size_t count,uint32_t image);
using namespace dotty_reply;
Size blood(Panel p,std::u16string_view text,bool image){
 auto result=dotty_bubble_estimate(uint32_t(p),reinterpret_cast<uint16_t const*>(text.data()),text.size(),uint32_t(image));
 return {int32_t(result>>32),int32_t(result)};
}
uint32_t rng=0x9b2d67c1;uint32_t rnd(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
int main(){
 if(blood_thread_enter()!=0)return 2;struct Exit{~Exit(){blood_thread_leave();}}ex;
 std::vector<std::u16string> cases={u"",u"\uFEFF\u00A0\u3000",u"A\r\nB\r\n",u"\u200B",u"A\rB",u"\U0001F680",u"\u1680\u2029\u202F x \u205F\u3000"};
 cases.push_back(std::u16string(12000,u'x')+u"\r\nTAIL");
 cases.push_back(std::u16string(11999,u'x')+u"\U0001F680Z");
 cases.push_back(std::u16string(11999,u'x')+u"\nTAIL");
 cases.push_back(std::u16string(14000,u' ')+u"A");
 std::array<char16_t,21> units={u'A',u' ',u'\t',u'\n',u'\r',0x000b,0x000c,0x00a0,0x1680,0x2000,0x200a,0x200b,0x2028,0x2029,0x202f,0x205f,0x3000,0xfeff,0xd801,0xdc00,0xdfff};
 for(unsigned i=0;i<5000;i++){
  unsigned n=i<4500?rnd()%400:rnd()%16000;std::u16string s;s.reserve(n);
  for(unsigned j=0;j<n;j++)s.push_back(units[rnd()%units.size()]);
  cases.push_back(std::move(s));
 }
 // Exhaustively check each UTF-16 code unit as prefix and suffix, plus
 // every boundary where a surrogate may be paired or split by CRLF/trim.
 // These are synthetic code units, not decoded text or real messages.
 for(uint32_t c=0;c<=0xffff;c++){
  char16_t u=char16_t(c);
  std::u16string q(73,u'A');q.insert(q.begin(),u);q.push_back(u);cases.push_back(std::move(q));
 }
 for(char16_t hi:{char16_t(0xd7ff),char16_t(0xd800),char16_t(0xdbff),char16_t(0xdc00)})
  for(char16_t lo:{char16_t(0xdbff),char16_t(0xdc00),char16_t(0xdfff),char16_t(0xe000)}){
   cases.push_back(std::u16string{hi,lo});
   cases.push_back(std::u16string{hi,u'\r',u'\n',lo});
   cases.push_back(std::u16string(11999,u'x')+std::u16string{hi,lo,u'Z'});
  }
 for(unsigned n:{74u,75u,76u,199u,200u,201u,499u,500u,501u}){cases.emplace_back(n,u'A');cases.push_back(std::u16string(n-1,u'A')+u"\U0001F680");cases.push_back(std::u16string(n-1,u'A')+char16_t(0xd800));}
 size_t checked=0;
 for(auto const&s:cases)for(auto p:{Panel::other,Panel::chat,Panel::peek,Panel::reply})for(bool image:{false,true}){
  auto a=estimate(p,s,image),b=blood(p,s,image);if(a!=b){std::cerr<<"different case "<<checked<<" size "<<s.size()<<"\n";return 1;}++checked;
 }
 std::cout<<checked<<" exact synthetic UTF16 bubble geometry cases\n";
 std::u16string beyond(1000001,u'x');
 assert(dotty_bubble_estimate(3,reinterpret_cast<uint16_t const*>(beyond.data()),beyond.size(),0)==0);
 assert(dotty_bubble_estimate(3,reinterpret_cast<uint16_t const*>(beyond.data()),1,2)==0);
 assert(dotty_bubble_estimate(99,reinterpret_cast<uint16_t const*>(beyond.data()),1,0)==0);
 // Production host normally validates <=12000; explicit out-of-contract
 // source cap and bad enum are fail-closed, not a legacy parity claim.
 auto run=[&](auto function,std::u16string const&s,unsigned reps){
  auto t=std::chrono::steady_clock::now();uint64_t sum=0;
  for(unsigned i=0;i<reps;i++){auto r=function(i%2?Panel::peek:Panel::reply,s,i%3==0);sum+=r.w+r.h;}
  return std::pair{std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count(),sum};
 };
 std::u16string longText;for(unsigned i=0;i<400;i++)longText+=u"Line \U0001F680 text text text\r\n";
 std::u16string medium;for(unsigned i=0;i<32;i++)medium+=u"Line text\r\n";
 for(auto const& item:{std::pair{std::u16string(u"Short reply"),100000u},std::pair{medium,30000u},std::pair{longText,10000u}}){
  auto x=run(estimate,item.first,item.second),y=run(blood,item.first,item.second);assert(x.second==y.second);
  std::cout<<item.first.size()<<" UTF16 units "<<item.second<<" reps C++ "<<x.first<<"ms Blood "<<y.first<<"ms checksum "<<x.second<<"\n";
 }
}
