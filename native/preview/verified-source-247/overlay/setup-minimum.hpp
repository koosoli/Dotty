#pragma once
#include "setup-chrome.hpp"
namespace dotty_setup {
// Source-derived current plan, including all visible transient sections.
// This is an outer-owner size policy, never an auth/presentation grant.
struct MinimumFlags {bool advanced{},fallback{},approval{},google{},feedback{},attention{},release{},browser{};};
inline int minimumClientHeight(int clientWidth,unsigned dpi,MinimumFlags f,int bodyDip=120)noexcept{
 const int tall=sc(2400,dpi);auto q=arrange(clientWidth,tall,dpi,f.advanced,f.fallback,f.approval,f.google,f.feedback,f.attention,f.release,f.browser);
 // `arrange` consumes header and reserved footer regions. Use same exact
 // plan rather than independently summing constants. Include bottom margin.
 const int footer=(std::max)(0,tall-q.body.y-q.body.h);
 return q.body.y+sc(bodyDip,dpi)+footer;
}
struct OuterMinimum{int width{},height{};bool fitsWork{};};
inline OuterMinimum minimumTrack(unsigned dpi,MinimumFlags f,DWORD style,DWORD ex,int currentClientWidth,int workWidth,int workHeight)noexcept{
 const int width=sc(410,dpi);const int basis=(std::min)(width,(std::max)(0,currentClientWidth));int height=minimumClientHeight(basis?basis:width,dpi,f);RECT r{0,0,width,height};
 if(!AdjustWindowRectExForDpi(&r,style,FALSE,ex,dpi?dpi:96))return {};
 int w=r.right-r.left,h=r.bottom-r.top;bool fits=w<=workWidth&&h<=workHeight;
 return {(std::min)(w,(std::max)(0,workWidth)),(std::min)(h,(std::max)(0,workHeight)),fits};
}
struct GrowPlan {int x{},y{},w{},h{};bool change{},fitsWork{};};
// Browser-only owner has no official body: reserve only complete chrome, plus
// a modest 12-DIP breathing area. Never used when Advanced or controller active.
inline GrowPlan browserCompact(RECT current,RECT work,int currentClientWidth,unsigned dpi,MinimumFlags flags,DWORD style,DWORD ex)noexcept{
 if(!flags.browser||flags.advanced||flags.approval||flags.google||flags.release||flags.fallback)return {};
 int cw=(std::min)((std::max)(sc(410,dpi),currentClientWidth),sc(560,dpi));int ch=minimumClientHeight(cw,dpi,flags,12);
 RECT r{0,0,cw,ch};if(!AdjustWindowRectExForDpi(&r,style,FALSE,ex,dpi?dpi:96))return {};
 int w=r.right-r.left,h=r.bottom-r.top,ww=work.right-work.left,wh=work.bottom-work.top;if(w>ww||h>wh||w<=0||h<=0)return {};
 return {(std::clamp)(int(current.left),int(work.left),int(work.right)-w),(std::clamp)(int(current.top),int(work.top),int(work.bottom)-h),w,h,w!=current.right-current.left||h!=current.bottom-current.top,true};
}
inline GrowPlan browserRestore(RECT current,RECT saved,RECT work,unsigned dpi,DWORD style,DWORD ex)noexcept{
 RECT fallback{0,0,sc(760,dpi),sc(680,dpi)};if(!AdjustWindowRectExForDpi(&fallback,style,FALSE,ex,dpi?dpi:96))return {};
 int ww=work.right-work.left,wh=work.bottom-work.top;int sw=(std::max)(int(saved.right-saved.left),int(fallback.right-fallback.left)),sh=(std::max)(int(saved.bottom-saved.top),int(fallback.bottom-fallback.top));int w=(std::min)(ww,sw),h=(std::min)(wh,sh);if(w<=0||h<=0)return {};
 return {(std::clamp)(int(current.left),int(work.left),int(work.right)-w),(std::clamp)(int(current.top),int(work.top),int(work.bottom)-h),w,h,w!=current.right-current.left||h!=current.bottom-current.top,true};
}
inline GrowPlan growForBody(RECT current,RECT work,int currentClientWidth,int currentClientHeight,unsigned dpi,MinimumFlags flags,DWORD style,DWORD ex,int bodyDip=120)noexcept{
 // Call only on a real chrome state transition, never timer, drag, hidden
 // resume or already entered credentials. Caller retains actual auth scope.
 const int needed=minimumClientHeight(currentClientWidth,dpi,flags,bodyDip);if(currentClientHeight>=needed)return {current.left,current.top,current.right-current.left,current.bottom-current.top,false,true};RECT r{0,0,currentClientWidth,needed};if(!AdjustWindowRectExForDpi(&r,style,FALSE,ex,dpi?dpi:96))return {};
 int w=r.right-r.left,h=r.bottom-r.top,ww=work.right-work.left,wh=work.bottom-work.top;if(w>ww||h>wh||w<=0||h<=0)return {current.left,current.top,current.right-current.left,current.bottom-current.top,false,false};
 return {(std::clamp)(int(current.left),int(work.left),int(work.right)-w),(std::clamp)(int(current.top),int(work.top),int(work.bottom)-h),w,h,true,true};
}
}
