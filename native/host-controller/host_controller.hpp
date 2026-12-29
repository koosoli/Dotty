#pragma once
#include "gesture_service.hpp"
#include <memory>
#include <vector>
namespace dotty_host_fixture {
using namespace dotty;
using namespace dotty_gesture;
enum class Route{NativeCollapsed,NativeAnimated,LocalPanel,LocalFallback};
struct Key{
 unsigned avatar{},theme{},size{},dpi{},phase{},flags{};std::uint64_t elapsed{},source{};
 bool operator==(const Key&)const=default;
};
struct Tile{std::string file;std::uint64_t x,y,w,h;};
struct Record{std::string id,kind;Key key;Size dim;std::vector<Tile> tiles;};
struct Frame{
 std::vector<std::uint8_t> prem,mask,interactive;
 MemoryDib visualDib,inputDib;
};
class Frames {
 std::vector<Record> cases_;
public:
 explicit Frames(std::string path);
 const std::vector<Record>& cases()const{return cases_;}
 const Record* find(Key k)const;
 std::unique_ptr<Frame> render(Key k)const;
};
class Controller{
 HiddenFixtureHost& input_;Service& svc_;dotty_local::PanelState& panel_;const Frames& frames_;std::unique_ptr<Frame> frame_;
 bool fixture_;
 Route route_{Route::LocalFallback};
 std::optional<Key> desired_;
 void releaseNative()noexcept;
 void handoff(Route r)noexcept;
public:
 Controller(HiddenFixtureHost& h,Service& s,dotty_local::PanelState& p,const Frames& f,bool fixture):input_(h),svc_(s),panel_(p),frames_(f),fixture_(fixture){}
 Route route()const{return route_;}
 unsigned owners()const;
 bool nativeVisibleIntent()const{return route_==Route::NativeCollapsed||route_==Route::NativeAnimated;}
 bool localVisibleIntent()const{return !nativeVisibleIntent();}
 bool select(Key k);
 bool input(HWND w,dotty_local::LocalSource const& s,uint32_t generation,Monitor monitor);
 bool dismiss(dotty_local::LocalSource const& s,std::wstring_view raw,Monitor current,Key currentKey);
 void invalidateDpi()noexcept{handoff(Route::LocalFallback);}
};
}
