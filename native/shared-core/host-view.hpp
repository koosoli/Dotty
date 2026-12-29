// Native view projection from typed, authoritative host facts only.
// The result is display state, never permission to send/capture/act.
#pragma once
#include "dotty-core.h"
#include <cstdint>
#include <optional>
#include <algorithm>
namespace dotty_view {
enum class Session:uint32_t {offline,ready,draft,active};
enum class Reason:uint32_t {choose,sleeping,other,loading,call,busy,draft,ready,waiting};
struct StatusFacts{bool sameRoute,connected,call,busy,draft,attachments,ready,previous;};
inline Session session(StatusFacts s){
 const bool connected=s.sameRoute&&s.connected,active=connected&&(s.call||s.busy),draft=connected&&!active&&(s.draft||s.attachments),ready=connected&&!active&&!draft&&s.ready;
 const auto ref=!connected?Session::offline:active?(s.previous?Session::active:Session::offline):draft?Session::draft:ready?Session::ready:Session::offline;
 const uint32_t flags=uint32_t(s.sameRoute)|(uint32_t(connected)<<1)|(uint32_t(active)<<2)|(uint32_t(s.previous)<<3)|(uint32_t(draft)<<4)|(uint32_t(ready)<<5);
 auto native=dotty_session_assess(flags);
 return blood_last_trap_code()==0&&native==uint32_t(ref)?Session(native):ref;
}
struct LiveFacts{bool selected,open,exact,loading,call,busy,draft,ready;};
inline Reason diagnostics(LiveFacts s){
 const auto ref=!s.selected?Reason::choose:!s.open?Reason::sleeping:!s.exact?Reason::other:s.loading?Reason::loading:s.call?Reason::call:s.busy?Reason::busy:s.draft?Reason::draft:s.ready?Reason::ready:Reason::waiting;
 uint32_t flags=uint32_t(s.selected)|(uint32_t(s.open)<<1)|(uint32_t(s.exact)<<2)|(uint32_t(s.loading)<<3)|(uint32_t(s.call)<<4)|(uint32_t(s.busy)<<5)|(uint32_t(s.draft)<<6)|(uint32_t(s.ready)<<7);
 auto native=dotty_live_classify(flags);
 return blood_last_trap_code()==0&&native==uint32_t(ref)?Reason(native):ref;
}
struct Size{int32_t width,height; bool operator==(const Size&)const=default;};
inline bool bounded(int32_t v){return v>=0&&v<=1000000;}
inline std::optional<Size> footprint(int32_t percent){
 if(percent<50||percent>150)return {};
 auto w=dotty_footprint_axis(percent,144),h=dotty_footprint_axis(percent,193);
 if(blood_last_trap_code()!=0||w!=(144*percent+50)/100||h!=(193*percent+50)/100)return {};
 return Size{w,h};
}
inline std::optional<Size> window(bool open,int32_t percent,Size panel,Size work){
 if(!bounded(panel.width)||!bounded(panel.height)||!bounded(work.width)||!bounded(work.height))return {};
 const auto av=footprint(percent);if(!av)return {};
 const int32_t w=dotty_window_width(av->width,open?panel.width:0,work.width,open?1:0),
 h=dotty_window_height(av->height,open?panel.height:0,work.height,open?1:0);
 const Size ref{std::min(work.width,open?std::max(panel.width,av->width):av->width),
                std::min(work.height,open?std::max(av->height,panel.height-106+av->height):av->height)};
 if(blood_last_trap_code()!=0||Size{w,h}!=ref)return {};
 return Size{w,h};
}
}
