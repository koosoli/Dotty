#pragma once
#include <cstdint>
#include <optional>
#include <array>
namespace dotty_preview::focus {
enum class SourcePanel:uint8_t{none,chat,reply,peek,other};
struct Scope{uint64_t session{},layout{};uint32_t localGeneration{};unsigned dpi{};SourcePanel panel{};bool operator==(Scope const&)const=default;};
struct Point{int x{},y{};};
struct Rect{int left{},top{},right{},bottom{};bool operator==(Rect const&)const=default;
 bool hit(Point p)const noexcept{return right>left&&bottom>top&&left<=p.x&&p.x<right&&top<=p.y&&p.y<bottom;}};
struct Facts{bool current{},visible{},hardware{},notFixture{},blocked{};};
inline bool eligible(Scope s,Facts f)noexcept{
 return s.session&&s.layout&&s.localGeneration&&s.dpi>=48&&s.dpi<=768&&s.panel!=SourcePanel::other&&f.current&&f.visible&&f.hardware&&f.notFixture&&!f.blocked;
}
class OpenClickGate{
 struct Down{Scope scope;Rect rect;Point point;uint64_t time;};
 struct Lease{Scope scope;Point point;uint64_t time;};
 std::optional<Down> down_;std::optional<Lease> lease_;
 static bool elapsed(uint64_t a,uint64_t b,uint64_t cap)noexcept{return b>=a&&b-a<=cap;}
public:
 void clear()noexcept{down_.reset();lease_.reset();}
 // Native ReleaseCapture after a completed release must not revoke its lease.
 void cancelPress()noexcept{down_.reset();}
 bool press(Scope s,Facts f,std::array<std::optional<Rect>,2> rects,Point p,uint64_t now){
  clear();if(!eligible(s,f))return false;
  for(auto r:rects)if(r&&r->hit(p)){down_=Down{s,*r,p,now};return true;}return false;
 }
 bool release(Scope s,Facts f,std::array<std::optional<Rect>,2> rects,Point p,uint64_t now){
  auto d=down_;clear();if(!d||d->scope!=s||!eligible(s,f)||!elapsed(d->time,now,1200)||!d->rect.hit(p))return false;
  if(!((rects[0]&&*rects[0]==d->rect)||(rects[1]&&*rects[1]==d->rect)))return false;
  // Original drag handler cancels ordinary tap at >=4 logical pixels.
  const double dx=(double(p.x)-d->point.x)*96.0/s.dpi,dy=(double(p.y)-d->point.y)*96.0/s.dpi;
  if(dx*dx+dy*dy>=16.0)return false;
  lease_=Lease{s,p,now};return true;
 }
 // Only current exact original local source panel request for chat may use a
 // lease; no send/call/permission or arbitrary focus/navigation authority.
 bool take(Scope s,Facts f,bool requestedChat,Point sourcePoint,uint64_t now){
  auto l=lease_;clear();return l&&l->scope==s&&requestedChat&&eligible(s,f)&&elapsed(l->time,now,800)&&std::int64_t(sourcePoint.x)-l->point.x>=-2&&std::int64_t(sourcePoint.x)-l->point.x<=2&&std::int64_t(sourcePoint.y)-l->point.y>=-2&&std::int64_t(sourcePoint.y)-l->point.y<=2;
 }
};
}