#include "collapsed_host.hpp"
#include "build/avatar.h"
namespace dotty {
Route route(const MascotRequest& r) noexcept {
  if(r.avatar>6||r.theme>6||r.size<50||r.size>150||r.dpi<48||r.dpi>768) return Route::Invalid;
  // Until whole-frame + interaction parity, all live requests go to current renderer.
  if(!r.fixtureOnly||r.dpi!=96||r.phase!=Phase::Idle||!r.pixel||!r.hoverTools||
     r.passiveGreeting||!r.animationInactive) return Route::ExistingRenderer;
  return Route::NativeCandidate;
}
void CollapsedFrame::clear() noexcept {
  size_={};rgba_.clear();pbgra_.clear();mask_.clear();v_.clear();i_.clear();visual_.reset();interactive_.reset();
}
bool CollapsedFrame::prepare(const MascotRequest& r,bool shadow) {
  clear();
  if(route(r)!=Route::NativeCandidate)return false;
  size_=footprint(r.size);std::size_t n=0;if(!layoutBytes(size_,n)){clear();return false;}
  rgba_.resize(n);pbgra_.resize(n);mask_.resize(n/4);v_.resize(n);i_.resize(n);
  auto fn=shadow?dotty_avatar_shadow_raster:dotty_avatar_idle_raster;
  auto written=fn(r.avatar,r.theme,r.size,rgba_.data(),rgba_.size());
  if(written!=n||blood_last_trap_code()!=0||!premultiplyRGBA(rgba_,pbgra_)){clear();return false;}
  // Exact source grid is fully opaque. Fractional ellipse shadow is decorative.
  // This is NOT a complete hover-control interaction mask; live route stays disabled.
  for(std::size_t j=0;j<mask_.size();++j)mask_[j]=rgba_[4*j+3]==255?static_cast<std::uint8_t>(Hit::Body):0;
  if(!splitPremultiplied(pbgra_,mask_,v_,i_)||!visual_.create(size_)||!interactive_.create(size_)||
     !visual_.uploadPremultiplied(v_)||!interactive_.uploadPremultiplied(i_)){clear();return false;}
  return true;
}
Hit CollapsedFrame::hit(Point p) const noexcept {
 return hitAt(size_,mask_,interactive_.bytes(),p);
}
}
