#include "collapsed_host.hpp"
#include "build/avatar.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <string>
using namespace dotty;
static void dump(const std::string& path,std::span<const std::uint8_t> bytes) {
  std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));assert(f.good());
}
int main() {
  const auto status=blood_thread_enter();
  std::printf("Blood thread enter %d\n",status);
  assert(blood_last_trap_code()==0);
  MascotRequest request;assert(route(request)==Route::ExistingRenderer);request.fixtureOnly=true;
  const char* names[]={"bunny","blob","robot","cat","ghost","clippy","hal"};
  const char* themes[]={"lilac","ocean","mint","rose","amber","slate","ink"};
  const unsigned scales[]={50,75,100,142,150};
  std::size_t pixels=0,frames=0;
  auto t=std::chrono::steady_clock::now();
  CollapsedFrame frame;
  for(unsigned avatar=0;avatar<7;++avatar)for(unsigned theme=0;theme<7;++theme)for(auto size:scales){
    request.avatar=avatar;request.theme=theme;request.size=size;
    assert(route(request)==Route::NativeCandidate); assert(frame.prepare(request,true));
    auto p=frame.premultiplied(),v=frame.visual().bytes(),i=frame.interactive().bytes(),r=frame.straight();
    auto dim=frame.dimensions();assert(p.size()==static_cast<std::size_t>(dim.w)*dim.h*4);
    std::size_t body=0;
    for(std::size_t j=0;j<p.size();j+=4){
      auto a=r[j+3];assert(a==p[j+3]);assert(a==255?i[j+3]==255:i[j+3]==0);
      if(a==255)++body;
      for(unsigned ch=0;ch<3;ch++)assert(p[j+ch]==(unsigned(r[j+2-ch])*a+127)/255);
      for(unsigned ch=0;ch<4;ch++)assert(v[j+ch]+i[j+ch]==p[j+ch]);
      assert(frame.hit({static_cast<int>(j/4%dim.w),static_cast<int>(j/4/dim.w)})==(a==255?Hit::Body:Hit::None));
    }
    assert(body>0); ++frames; pixels+=p.size()/4;
    if((theme==0&&(size==50||size==75||size==150))||(theme==6&&size==75)){
      auto fname=std::string("build/")+names[avatar]+"-"+themes[theme]+"-"+std::to_string(size);
      dump(fname+"-shadow.rgba",r);dump(fname+"-shadow.pbgra",p);
      assert(frame.prepare(request,false));dump(fname+"-body.rgba",frame.straight());
    }
  }
  std::printf("PASS %zu frames %zu pixels direct DLL->RGBA->PBGRA->two GDI memory DIBs (%lld ms incl tests and fixture writes)\n",frames,pixels,static_cast<long long>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-t).count()));
  for(auto phase:{Phase::Hover,Phase::Busy,Phase::Calling,Phase::Brain,Phase::JoyHop,Phase::Expanded,Phase::Unread,Phase::Seeing}) {
    request.phase=phase;assert(route(request)==Route::ExistingRenderer);assert(!frame.prepare(request,true));assert(frame.straight().empty());
  }
  request.phase=Phase::Idle;request.pixel=false;assert(route(request)==Route::ExistingRenderer);request.pixel=true;request.dpi=144;assert(route(request)==Route::ExistingRenderer);
  request.dpi=96;request.hoverTools=false;assert(route(request)==Route::ExistingRenderer);request.hoverTools=true;request.passiveGreeting=true;assert(route(request)==Route::ExistingRenderer);request.passiveGreeting=false;
  request.fixtureOnly=false;assert(route(request)==Route::ExistingRenderer);request.fixtureOnly=true;request.avatar=7;assert(route(request)==Route::Invalid);
  request.avatar=0;request.theme=0;request.size=75;
  t=std::chrono::steady_clock::now();for(int j=0;j<100;++j)assert(frame.prepare(request,true));
  std::printf("100 rebuilds 75%% incl shadow/DIB allocation: %.2f ms; frame buffers %zu bytes (plus GDI metadata)\n",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count(),frame.straight().size()*6+frame.straight().size()/4);
  blood_thread_leave();std::puts("PASS fail-closed routing; no HWND created/presented, no live UI integration");
}
