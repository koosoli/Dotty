#include "preview-placement.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
using namespace dotty_preview::launch;
int main(){
 Ownership moved;for(auto owner:{Surface::setup,Surface::official,Surface::pending_local,Surface::local,Surface::native,Surface::closed}){moved.change(owner);assert(restoreAnchorOnNativeFailure(moved)==(owner!=Surface::pending_local&&owner!=Surface::local));}
 // A synchronous native failure callback has already selected the new owner/anchor.
 moved.change(Surface::native);moved.change(Surface::pending_local);assert(!restoreAnchorOnNativeFailure(moved));moved.change(Surface::local);assert(!restoreAnchorOnNativeFailure(moved));
 auto same=[](Rect a,Rect b){return a.left==b.left&&a.top==b.top&&a.right==b.right&&a.bottom==b.bottom;};
 Rect left{0,0,1920,1080},right{1920,0,3840,1080};Size a{194,261};Rect b{1726,500,1920,761};
 // The old native proposal is 1731, still on left monitor, clamped 1726
 // indefinitely. Cursor-selected right monitor fixes that exact 5px seam.
 Point stuck=clampAnchor({1731,500},a,left);assert(stuck.x==1726);
 auto seam=dragAtCursor(b,a,a,{5,0},right);assert(seam&&seam->anchor.x==1920&&same(seam->outer,{1920,500,2114,761}));
 auto back=dragAtCursor(seam->outer,a,a,{-5,0},left);assert(back&&back->anchor.x==1726&&same(back->outer,b));
 auto above=dragAtCursor({50,0,244,261},a,a,{0,-5},{0,-1080,1920,0});assert(above&&above->outer.bottom==0&&above->anchor.y==-261);
 auto negative=dragAtCursor({0,50,194,311},a,a,{-5,0},{-1920,0,0,1080});assert(negative&&negative->outer.right==0&&negative->anchor.x==-194);
 auto expanded=dragAtCursor({0,20,600,700},{600,680},a,{10,0},left);assert(expanded&&same(expanded->outer,{10,20,610,700})&&expanded->anchor.x==416&&expanded->anchor.y==439);
 auto dpi=dragAtCursor({1812,500,1920,645},{162,218},{162,218},{5,0},right);assert(dpi&&same(dpi->outer,{1920,427,2082,645}));
 assert(!dragAtCursor(b,{100,100},a,{5,0},right));assert(!dragAtCursor(b,a,a,{8001,0},right));assert(!dragAtCursor(b,a,a,{5,0},{0,0,10,10}));
 // Independent transliteration of old dragBounds (round delta already
 // supplied; dimensions in the same coordinate system) + rememberAnchor.
 uint32_t seed=0x6d31725u;auto r=[&](uint32_t n){seed=seed*1664525u+1013904223u;return int(seed%n);};
 for(int i=0;i<100000;++i){int ox=r(8001)-4000,oy=r(8001)-4000,ww=400+r(2400),wh=400+r(1800);Rect w{ox,oy,ox+ww,oy+wh};Size av{72+r(145),97+r(194)},desired{av.w+r(2000),av.h+r(1600)};int bx=r(10001)-5000,by=r(10001)-5000,bw=1+r(1600),bh=1+r(1600);Rect before{bx,by,bx+bw,by+bh};Point delta{r(2001)-1000,r(2001)-1000};auto actual=dragAtCursor(before,desired,av,delta,w);assert(actual);int width=std::min(desired.w,ww),height=std::min(desired.h,wh),x=std::max(w.left,std::min(w.right-width,before.right+delta.x-width)),y=std::max(w.top,std::min(w.bottom-height,before.bottom+delta.y-height));Rect expected{x,y,x+width,y+height};assert(same(actual->outer,expected)&&actual->anchor.x==expected.right-av.w&&actual->anchor.y==expected.bottom-av.h);assert(same(outerAtAnchor(actual->anchor,av,desired,{0,0,0,0},w),expected));}
 std::cout<<"PASS 100000 synthetic exact legacy outer drag/remembered anchor reconstructions, bidirectional monitor seams, negative origins, cross-DPI target scale and bounds rejection\n";
}
