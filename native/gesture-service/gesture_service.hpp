#pragma once
#include "bridge/local-panel.cpp"
#include "interaction.hpp"
#include "build/hit.h"
namespace dotty_gesture {
using dotty::Point;using dotty::Rect;using dotty::Size;using dotty::Intent;using dotty::HiddenFixtureHost;
using dotty_local::LocalBoundary;using dotty_local::LocalSource;using dotty_local::PanelState;
struct Monitor{Rect work;unsigned dpi;};
enum class FocusIntent{none,chat_input,reply_input};
enum class Deferred{none,voice,vision,menu,close};
struct Model {
 Rect bounds;unsigned size{75};unsigned dpi{96};bool invalidated{};Rect savedCollapsed{};bool panelOpen{};
 static Size panelSize(std::wstring_view panel,unsigned size,unsigned dpi) noexcept;
 bool drag(int dx,int dy,Monitor target) noexcept;
 bool resize(int dx,int dy,Monitor monitor) noexcept;
 bool layout(std::wstring_view panel,Monitor m) noexcept;
};
class Service {
 HWND owner_;HiddenFixtureHost* host_;LocalBoundary& gate_;PanelState& panel_;LocalSource source_;uint32_t generation_;std::wstring ownerToken_;
 public:
 Model model;FocusIntent focus{FocusIntent::none};Deferred deferred{Deferred::none};
 bool hoverFallback{false};unsigned panelEpoch{};
 Service(HWND owner,HiddenFixtureHost& h,LocalBoundary& g,PanelState& p,LocalSource source,uint32_t generation,std::wstring ownerToken,Model initial):
   owner_(owner),host_(&h),gate_(g),panel_(p),source_(std::move(source)),generation_(generation),ownerToken_(std::move(ownerToken)),model(initial){}
 bool valid(HWND candidate,LocalSource const& s,uint32_t generation)const;
 bool consume(HWND candidate,LocalSource const& s,uint32_t generation,Monitor selected);
 bool closeFromLocal(LocalSource const& s,std::wstring_view raw,Monitor current);
 private:
 void open(std::wstring_view name,FocusIntent request,Monitor current);
 bool currentBinding()const;
 void invalidateMap();
};
}
