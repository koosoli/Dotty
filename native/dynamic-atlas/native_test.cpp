#include "layered_transport.hpp"
#include "build/compositor.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
using namespace dotty;
static std::vector<std::uint8_t> read(const std::string& p){
 std::ifstream f(p,std::ios::binary);assert(f.good());return {std::istreambuf_iterator<char>(f),{}};
}
int main(){
 assert(blood_thread_enter()==0);
 std::ifstream list("layers/cases.txt");std::string id;int w{},h{};std::size_t frames=0,all=0,diffs=0,exact=0;
 while(list>>id>>w>>h){
  auto b=read("layers/"+id+"-scene.pbgra"),t=read("layers/"+id+"-hud.pbgra"),f=read("reference/"+id+"-full.pbgra");
  std::size_t n=0;assert(layoutBytes({w,h},n)&&b.size()==n&&t.size()==n&&f.size()==n);
  std::vector<std::uint8_t> out(n);assert(dotty_dynamic_compose(b.data(),n,t.data(),n,out.data(),n)==n);
  assert(blood_last_trap_code()==0);MemoryDib dib;assert(dib.create({w,h})&&dib.uploadPremultiplied(out));
  std::size_t diff=0;for(std::size_t j=0;j<n;j+=4){
   bool mismatch=false;for(unsigned c=0;c<4;c++){assert(dib.bytes()[j+c]==out[j+c]);mismatch|=out[j+c]!=f[j+c];}
   diff+=mismatch;
  }
  std::printf("%s exact PBGRA %zu/%zu changed %zu\n",id.c_str(),n/4-diff,n/4,diff);
  ++frames;all+=n/4;diffs+=diff;exact+=diff==0;
 }
 blood_thread_leave();std::printf("TOTAL %zu/%zu exact frames, %zu/%zu exact pixels; no HWND created\n",exact,frames,all-diffs,all);
 return frames==20&&exact==15&&diffs==179?0:1;
}
