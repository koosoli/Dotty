#include "film-playback-native.hpp"
#include <cassert>
#include <bit>
#include <chrono>
#include <cmath>
#include <iostream>
#include <vector>
using namespace dotty_film_native;
static unsigned checks=0;void t(bool ok){assert(ok);assert(blood_last_trap_code()==0);++checks;}
static bool bits(double a,double b){return std::bit_cast<uint64_t>(a)==std::bit_cast<uint64_t>(b);}
static std::array<double,2> refpoint(std::span<const Key> keys,double time){size_t i=0;while(i<keys.size()&&!(keys[i][0]>=time))++i;if(i==0)return {keys[0][1],keys[0][2]};if(i==keys.size())return {keys.back()[1],keys.back()[2]};auto const& a=keys[i-1];auto const& b=keys[i];return {a[1]+(b[1]-a[1])*(time-a[0])/(b[0]-a[0]),a[2]+(b[2]-a[2])*(time-a[0])/(b[0]-a[0])};}
struct Ref{double t=0,origin=0,last=-1;bool playing=false;uint32_t step(Event op,double now,double slider,double duration,bool visible=true){
 if(op==Event::toggle){if(playing){playing=false;return 4;}if(t>=duration)t=0;origin=now-t*1000;playing=true;return 2;}
 if(op==Event::tick){if(!playing)return 0;if(!visible){playing=false;return 4;}if(now-last>=40){double raw=(now-origin)/1000;t=raw<=0?0:raw>=duration?duration:raw;last=now;if(t>=duration){playing=false;return 5;}return 3;}return 2;}
 if(op==Event::scrub){playing=false;t=slider;return 5;}playing=false;return 4;
}};
int main(){t(blood_thread_enter()==0);struct E{~E(){blood_thread_leave();}}e;Scope scope{1,2,3,4,5,6};
 std::array<Key,3> a{{{0,10,20},{2,30,80},{4,60,40}}};std::array<Track,1> tracks{{{Shape::circle,u"Ball",a}}};auto m=Model::make(u"Synthetic",4,tracks);t(bool(m));auto p=Playback::create(*m,scope);t(p&&p->active()&&!p->playing());t(!p->advance(scope,Event::toggle,1000,0,true));
 auto f=p->initial_frame(scope);t(f&&f->actions==1&&f->points&&f->points->xy[0]==10&&f->points->xy[1]==20);t(!p->initial_frame(scope));
 f=p->advance(scope,Event::toggle,1000,0,true);t(f&&f->actions==2&&p->playing()&&!f->points);
 f=p->advance(scope,Event::tick,1500,0,true);t(f&&f->actions==3&&f->time==0.5&&f->points&&f->points->xy[0]==15&&f->points->xy[1]==35);
 f=p->advance(scope,Event::tick,1510,0,true);t(f&&f->actions==2&&!f->points&&f->time==0.5);
 f=p->advance(scope,Event::scrub,0,2,true);t(f&&f->actions==5&&!p->playing()&&f->points&&f->points->xy[0]==30&&f->points->xy[1]==80);
 f=p->advance(scope,Event::toggle,1600,0,true);t(f&&f->actions==2&&p->playing());
 f=p->advance(scope,Event::tick,3600,0,true);t(f&&f->actions==5&&f->time==4&&!p->playing());
 f=p->advance(scope,Event::toggle,3700,0,true);t(f&&f->actions==2&&p->playing());
 f=p->advance(scope,Event::tick,3800,0,false);t(f&&f->actions==4&&!p->playing()&&!f->points);
 auto stale=scope;stale.reply_revision++;f=p->advance(stale,Event::toggle,3900,0,true);t(f&&f->retired&&f->actions==4&&!p->active()&&!f->points);t(!p->advance(scope,Event::toggle,3900,0,true));
 p=Playback::create(*m,scope);t(p&&p->initial_frame(scope));t(!p->advance(scope,Event::scrub,0,5,true)&&p->active());t(!Playback::create(*m,Scope{}));
 // Bounded direct render preparation (not actual pixels): 4 tracks x24 keys,
 // exact old clock/point reference and all action bits, alternating timings.
 std::array<Key,24> dense{};for(size_t i=0;i<dense.size();++i)dense[i]={20.0*double(i)/23.0,double(i)*3,100-double(i)*2};dense.back()[0]=20;
 std::array<Track,4> many{{{Shape::circle,u"one",dense},{Shape::square,u"two",dense},{Shape::triangle,u"three",dense},{Shape::circle,u"four",dense}}};
 auto big=Model::make(u"Bounded four tracks",20,many);t(big&&big->number_count()==298);struct Input{Event op;double now;};std::vector<Input> trace;Ref reference;double now=1000;
 for(unsigned i=0;i<50000;++i){Event op=reference.playing?Event::tick:Event::toggle;trace.push_back({op,now});reference.step(op,now,0,20);now+=16.0;}
 auto exact=Playback::create(*big,scope);t(exact&&exact->initial_frame(scope));Ref ref;
 for(auto in:trace){auto flags=ref.step(in.op,in.now,0,20);auto actual=exact->advance(scope,in.op,in.now,0,true);t(actual&&actual->actions==flags&&bits(actual->time,ref.t)&&actual->playing==ref.playing);if(flags&1){t(bool(actual->points));for(size_t i=0;i<4;++i){auto expected=refpoint(many[i].keys,ref.t);t(bits(actual->points->xy[i*2],expected[0])&&bits(actual->points->xy[i*2+1],expected[1]));}}else t(!actual->points);}
 auto cpp=[&](){Ref r;uint64_t sum=0;for(auto in:trace){auto flags=r.step(in.op,in.now,0,20);sum+=flags;if(flags&1)for(auto const& track:many){auto q=refpoint(track.keys,r.t);sum+=std::bit_cast<uint64_t>(q[0]);sum+=std::bit_cast<uint64_t>(q[1]);}}return sum;};
 auto blood=[&](){auto x=Playback::create(*big,scope);assert(x&&x->initial_frame(scope));uint64_t sum=0;for(auto in:trace){auto f=x->advance(scope,in.op,in.now,0,true);assert(f);sum+=f->actions;if(f->points)for(size_t j=0;j<8;++j)sum+=std::bit_cast<uint64_t>(f->points->xy[j]);}return sum;};
 for(int round=0;round<5;++round){auto timed=[](auto fn){auto t0=std::chrono::steady_clock::now();auto v=fn();auto t1=std::chrono::steady_clock::now();return std::pair(v,std::chrono::duration<double,std::milli>(t1-t0).count());};std::pair<uint64_t,double> ca,cb;if(round%2){cb=timed(blood);ca=timed(cpp);}else{ca=timed(cpp);cb=timed(blood);}t(ca.first==cb.first);std::cout<<"bounded 50k direct clock/sample events round "<<round<<" C++ "<<ca.second<<"ms Blood "<<cb.second<<"ms checksum "<<ca.first<<"\n";}
 std::cout<<"PASS "<<checks<<" direct native film consumer checks, 50k exact old clock/sample event trace; no IPC, pixels, user media/account or OS timer\n";
}
