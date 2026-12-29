#pragma once
#include "layered_transport.hpp"
#include <vector>
namespace dotty {
enum class Intent : std::uint8_t { HoverEnter,HoverLeave,Chat,Reply,Voice,Vision,Brain,Coding,Settings,Close,Menu,Drag,Resize };
struct Event { Intent type; int dx{},dy{}; };
class HiddenFixtureHost {
public:
 Size dimensions{};Point origin{};unsigned dpi{96},size{75};bool pending{},hasReply{},mapReady{};
 std::vector<std::uint8_t> mask,interactive;
 std::vector<Event> events;
 std::uint64_t clockMs{};
 bool hovered{},pressed{},moved{};
 Hit down{Hit::None};
 Point first{},last{},tap{};std::uint64_t tapMs{};bool lastTap{};
 Hit hit(Point p) const noexcept;
 void motion(Point p);
 void press(Point p);
 void release(Point p);
 void cancel() noexcept;
 void leave();
 LRESULT dispatch(UINT msg,WPARAM wp,LPARAM lp);
private:
 void click(Hit h,Point p);
};
Rect resizeAtTopRight(Rect old,Size next,Rect work) noexcept;
LRESULT CALLBACK FixtureWndProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp);
}
