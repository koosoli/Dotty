#include "host-view.hpp"
#include <cassert>
#include <cstdio>
using namespace dotty_view;
int main(){
 assert(blood_thread_enter()==0);unsigned n=0;
 for(unsigned b=0;b<256;b++){
  auto bit=[&](unsigned i){return (b&(1u<<i))!=0;};
  StatusFacts s{bit(0),bit(1),bit(2),bit(3),bit(4),bit(5),bit(6),bit(7)};
  auto expected=!s.sameRoute||!s.connected?Session::offline:(s.call||s.busy)?(s.previous?Session::active:Session::offline):(s.draft||s.attachments)?Session::draft:s.ready?Session::ready:Session::offline;
  assert(session(s)==expected);assert(session(s)!=Session::ready||s.sameRoute&&s.connected&&!s.call&&!s.busy&&!s.draft&&!s.attachments&&s.ready);n++;
  LiveFacts lf{bit(0),bit(1),bit(2),bit(3),bit(4),bit(5),bit(6),bit(7)};
  auto reason=!lf.selected?Reason::choose:!lf.open?Reason::sleeping:!lf.exact?Reason::other:lf.loading?Reason::loading:lf.call?Reason::call:lf.busy?Reason::busy:lf.draft?Reason::draft:lf.ready?Reason::ready:Reason::waiting;
  assert(diagnostics(lf)==reason);n++;
 }
 for(int percent=50;percent<=150;percent++){
  auto a=footprint(percent);assert(a);
  for(auto work:{Size{1920,1080},Size{640,480},Size{90,80},Size{0,0}})for(auto panel:{Size{320,300},Size{0,0},Size{900,650}})for(bool open:{true,false}){
   auto v=window(open,percent,panel,work);assert(v);assert(v->width<=work.width&&v->height<=work.height);n++;
  }
 }
 assert(!footprint(49));assert(!footprint(151));assert(!window(true,75,{100,100},{-1,200}));
 blood_thread_leave();std::printf("PASS %u native typed view facts/geometry checks; no UI or authorization effects\n",n);
}
