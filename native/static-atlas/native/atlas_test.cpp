#include "atlas_host.hpp"
#include "build/avatar.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <string>
#include <iterator>
using namespace dotty;
static std::vector<std::uint8_t> read(const std::string& p) {
 std::ifstream f(p,std::ios::binary);assert(f.good());return {std::istreambuf_iterator<char>(f),{}};
}
int main(){
 assert(blood_thread_enter()==0);
 std::ifstream cases("../atlas/cases.txt");
 std::string id,layer;unsigned a,t,s,hide;
 std::size_t frames=0,all=0,different=0,preDifferent=0;
 while(cases>>id>>a>>t>>s>>hide>>layer){
  auto base=read("../atlas/"+layer+".rgba"),expected=read("../reference/"+id+".rgba");
  std::vector<std::uint8_t> native;
  MemoryDib v,i;
  assert(composeStaticFixture(a,t,s,base,native,v,i));assert(native.size()==expected.size());
  std::size_t diff=0,prediff=0;
  auto vb=v.bytes(),ib=i.bytes();
  for(std::size_t j=0;j<native.size();j+=4){
   bool d=false,pd=false;
   for(unsigned ch=0;ch<4;ch++){
    d|=native[j+ch]!=expected[j+ch];
    unsigned target=ch==3?expected[j+3]:(unsigned(expected[j+2-ch])*expected[j+3]+127)/255;
    pd|=unsigned(vb[j+ch])+ib[j+ch]!=target;
   }
   diff+=d;prediff+=pd;
  }
  std::printf("%s exactRGBA=%zu/%zu exactPBGRA=%zu/%zu\n",id.c_str(),native.size()/4-diff,native.size()/4,native.size()/4-prediff,native.size()/4);
  ++frames;all+=native.size()/4;different+=diff;preDifferent+=prediff;
 }
 blood_thread_leave();std::printf("TOTAL %zu frames exactRGBA %zu/%zu exactPBGRA %zu/%zu; no HWND created\n",frames,all-different,all,all-preDifferent,all);
 return frames==27&&different==0&&preDifferent==0?0:1;
}
