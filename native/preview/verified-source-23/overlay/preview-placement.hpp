#pragma once
#include <algorithm>
#include <cstdint>
#include <string_view>
#include <cmath>
namespace dotty_preview::launch {
struct Point{int x{},y{};};
struct Size{int w{},h{};};
struct Rect{int left{},top{},right{},bottom{};};
enum class Surface{setup,official,pending_local,local,native,closed};
struct Ownership {
 Surface current=Surface::setup;std::uint64_t epoch=1;
 void change(Surface next)noexcept{if(current!=next){current=next;++epoch;}}
 bool localRequests()const noexcept{return current==Surface::local;}
 bool localWanted()const noexcept{return current==Surface::local||current==Surface::pending_local;}
 bool nativeRequests()const noexcept{return current==Surface::native;}
};
inline int scale(int dip,unsigned dpi)noexcept{return static_cast<int>(std::floor(double(dip)*dpi/96.0+.5));}
inline Size base(unsigned size,unsigned dpi)noexcept{return {scale((144*static_cast<int>(size)+50)/100,dpi),scale((193*static_cast<int>(size)+50)/100,dpi)};}
inline bool validWork(Rect r)noexcept{return r.right>r.left&&r.bottom>r.top;}
inline Point dock(Rect work,Size s,unsigned dpi)noexcept{
 const auto margin=scale(12,dpi);
 return {std::max(work.left,work.right-s.w-margin),std::max(work.top,work.bottom-s.h-margin)};
}
inline Point clampAnchor(Point p,Size s,Rect work)noexcept{
 return {std::clamp(p.x,work.left,std::max(work.left,work.right-s.w)),std::clamp(p.y,work.top,std::max(work.top,work.bottom-s.h))};
}
inline Size logicalPanel(std::wstring_view panel,unsigned size,Size override={})noexcept{
 const auto a=base(size,96);if(panel==L"none")return a;
 Size standard{};
 if(panel==L"chat")standard={385,350};else if(panel==L"reply")standard={410,545};else if(panel==L"peek")standard={310,325};
 else if(panel==L"brain")standard={420,550};else if(panel==L"coding")standard={430,510};else if(panel==L"history")standard={420,610};else if(panel==L"settings")standard={440,625};else return {};
 if(override.w>0&&override.h>0)standard=override;
 return {std::max(a.w,standard.w),std::max(a.h,standard.h-106+a.h)};
}
inline Size minimumPanel(std::wstring_view panel)noexcept{
 if(panel==L"chat")return {320,350};if(panel==L"reply")return {350,420};if(panel==L"peek")return {280,300};
 if(panel==L"brain")return {340,420};if(panel==L"coding")return {350,430};if(panel==L"history")return {350,400};if(panel==L"settings")return {360,470};return {};
}
// Client body bottom-right anchor, adjusted for actual window chrome.
// A clamped outer panel never mutates the persistent collapsed anchor.
inline Rect outerAtAnchor(Point a,Size avatar,Size client,Rect insets,Rect work)noexcept{
 const auto w=std::min(work.right-work.left,client.w+insets.right-insets.left);
 const auto h=std::min(work.bottom-work.top,client.h+insets.bottom-insets.top);
 if(w<=0||h<=0)return {};
 const auto x=std::clamp(a.x+avatar.w-client.w+insets.left,work.left,work.right-w);
 const auto y=std::clamp(a.y+avatar.h-client.h+insets.top,work.top,work.bottom-h);
 return {x,y,x+w,y+h};
}
inline Point resizeTopRight(Point old,Size before,Size after,Rect work)noexcept{return clampAnchor({old.x+before.w-after.w,old.y},after,work);}
struct NativeConfig {
 bool pixel{},sourceName{},sourceLanguage{},controlsExact{},greetingOff{},animationsOff{},idle{},noUnread{},noHop{},systemDarkOff{};
 bool exact()const noexcept{return pixel&&sourceName&&sourceLanguage&&controlsExact&&greetingOff&&animationsOff&&idle&&noUnread&&noHop&&systemDarkOff;}
};
}
