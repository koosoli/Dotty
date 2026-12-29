#pragma once
#include <windows.h>
#include <cstdint>
#include <optional>
#include <cmath>
namespace dotty_manual {
enum class Kind:uint8_t{none,send,save,close};enum class Gesture:uint8_t{none,click,enter};
struct Scope{uint64_t session{},layout{},focus{},settings{};uint32_t localGen{},remoteGen{};Kind kind{};bool operator==(Scope const&)const=default;};
struct Admission{bool current{},visible{},hardware{},notFixture{},safeOperation{};};
inline bool eligible(Scope s,Admission a){return s.session&&s.layout&&s.localGen&&s.kind!=Kind::none&&(s.kind!=Kind::save||s.settings)&&a.current&&a.visible&&a.hardware&&a.notFixture&&a.safeOperation;}
struct Rect{long left{},top{},right{},bottom{};bool operator==(Rect const&)const=default;bool hit(POINT p)const{return left<=p.x&&p.x<right&&top<=p.y&&p.y<bottom&&right>left&&bottom>top;}};
class Gate{
 struct Record{Scope scope;Gesture gesture;POINT point;Rect rect;uint64_t time;};std::optional<Record> down_,lease_;
 static bool elapsed(uint64_t a,uint64_t b,uint64_t limit){return b>=a&&b-a<=limit;}
public:
 void clear(){down_.reset();lease_.reset();}
 bool pointer_down(Scope s,Admission a,Rect rect,POINT p,uint64_t now){clear();if(!eligible(s,a)||!rect.hit(p))return false;down_=Record{s,Gesture::click,p,rect,now};return true;}
 bool pointer_up(Scope s,Admission a,Rect rect,POINT p,uint64_t now){auto d=down_;clear();if(!d||d->scope!=s||d->rect!=rect||!eligible(s,a)||!rect.hit(p)||!elapsed(d->time,now,1200))return false;lease_=Record{s,Gesture::click,p,rect,now};return true;}
 bool enter(Scope s,Admission a,bool sourceKeyboardInput,uint64_t now){clear();if(s.kind!=Kind::send||!sourceKeyboardInput||!eligible(s,a))return false;lease_=Record{s,Gesture::enter,{},{},now};return true;}
 bool take(Scope s,Admission a,Gesture g,std::optional<POINT> p,uint64_t now){auto l=lease_;clear();if(!l||l->scope!=s||l->gesture!=g||!eligible(s,a)||!elapsed(l->time,now,800))return false;if(g==Gesture::click)return p&&std::abs(double(p->x)-l->point.x)<=2&&std::abs(double(p->y)-l->point.y)<=2;return g==Gesture::enter&&!p;}
};
}
