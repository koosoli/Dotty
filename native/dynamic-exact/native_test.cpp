#include "layered_transport.hpp"
#include "build/compositor.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
#include <cstdint>
using namespace dotty;
static std::vector<std::uint8_t> read(const std::string& p){
 std::ifstream f(p,std::ios::binary);assert(f.good());return {std::istreambuf_iterator<char>(f),{}};
}
int main(){
 assert(blood_thread_enter()==0);
 std::ifstream list("layers/cases.txt");std::string id;unsigned phase,a,t,size,dpi,flags;std::uint64_t idx,token,elapsed;int w{},h{};std::size_t ntiles;double hopY;
 std::size_t frames=0,all=0,diffs=0,exact=0,tiles=0,covered=0;
 while(list>>id>>idx>>token>>phase>>a>>t>>size>>dpi>>flags>>elapsed>>w>>h>>ntiles>>hopY){
  assert(dotty_exact_phase_key(true,token,phase,a,t,size,dpi,flags,elapsed)==idx);
  assert(dotty_exact_phase_key(false,token,phase,a,t,size,dpi,flags,elapsed)==0);
  assert(dotty_exact_phase_key(true,token^1,phase,a,t,size,dpi,flags,elapsed)==0);
  assert(dotty_exact_phase_key(true,token,phase,a,t,size,dpi,flags,1234567)==0);
  assert(dotty_exact_phase_key(true,token,phase,a,t,size,120,flags,elapsed)==0);
  assert(dotty_exact_phase_key(true,token,phase,a,t,size,dpi,flags|128,elapsed)==0);
  if(phase==5)assert(std::abs(dotty_hop_zero_y(elapsed)-hopY)<0.00002);
  auto b=read("layers/"+id+"-scene.pbgra"),tbuf=read("layers/"+id+"-hud.pbgra"),f=read("reference/"+id+"-full.pbgra");
  std::size_t n=0;assert(layoutBytes({w,h},n)&&b.size()==n&&tbuf.size()==n&&f.size()==n);
  std::vector<std::uint8_t> out(n),occupancy(n/4);assert(dotty_dynamic_compose(b.data(),n,tbuf.data(),n,out.data(),n)==n);
  assert(blood_last_trap_code()==0);
  for(std::size_t k=0;k<ntiles;++k){
   std::string file;std::uint64_t x,y,tw,th;assert(bool(list>>file>>x>>y>>tw>>th));
   auto tile=read("layers/"+file);assert(x+tw<=static_cast<unsigned>(w)&&y+th<=static_cast<unsigned>(h));
   for(auto j=y;j<y+th;++j)for(auto i=x;i<x+tw;++i){auto at=j*w+i;assert(!occupancy[at]);occupancy[at]=1;++covered;}
   assert(dotty_dynamic_tile(w,h,x,y,tw,th,tile.data(),tile.size(),out.data(),n)==tile.size());++tiles;
  }
  MemoryDib dib;assert(dib.create({w,h})&&dib.uploadPremultiplied(out));
  std::size_t diff=0;for(std::size_t j=0;j<n;j+=4){
   bool mismatch=false;for(unsigned c=0;c<4;c++){assert(dib.bytes()[j+c]==out[j+c]);mismatch|=out[j+c]!=f[j+c];}
   diff+=mismatch;
  }
  std::printf("%s exact PBGRA %zu/%zu changed %zu, tiles %zu\n",id.c_str(),n/4-diff,n/4,diff,ntiles);
  ++frames;all+=n/4;diffs+=diff;exact+=diff==0;
 }
 blood_thread_leave();std::printf("TOTAL %zu/%zu exact frames, %zu/%zu exact pixels, %zu source tiles, %zu tile pixels; no HWND created\n",exact,frames,all-diffs,all,tiles,covered);
 return frames==24&&exact==24&&diffs==0?0:1;
}
