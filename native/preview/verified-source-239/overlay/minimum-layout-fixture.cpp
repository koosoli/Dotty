// Pure layout arithmetic + Win32 nonclient metric only; no HWND, no actual
// monitor query, no focus/pointer/window movement.
#include "setup-minimum.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_setup;
int main(){unsigned checks=0;for(unsigned dpi:{96u,144u})for(int width:{410,480,650,760})for(unsigned f=0;f<64;++f){MinimumFlags m{bool(f&1),bool(f&2),bool(f&4),bool(f&8),bool(f&16),bool(f&32)};int w=sc(width,dpi),h=minimumClientHeight(w,dpi,m);auto p=arrange(w,h,dpi,m.advanced,m.fallback,m.approval,m.google,m.feedback,m.attention);assert(p.body.h>=sc(120,dpi));auto onePixelShort=arrange(w,h-1,dpi,m.advanced,m.fallback,m.approval,m.google,m.feedback,m.attention);assert(onePixelShort.body.h<sc(120,dpi));auto track=minimumTrack(dpi,m,WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,0,w,sc(1200,dpi),sc(900,dpi));assert(track.width>0&&track.height>0&&track.width<=sc(1200,dpi)&&track.height<=sc(900,dpi));++checks;}std::cout<<"PASS "<<checks<<" exact dynamic minimum body cases, no HWND\n";}
