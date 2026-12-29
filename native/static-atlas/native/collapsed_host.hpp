#pragma once
#include "layered_transport.hpp"
#include <vector>
namespace dotty {
enum class Phase { Idle, Hover, Busy, Calling, Brain, JoyHop, Expanded, Unread, Seeing };
enum class Route { NativeCandidate, ExistingRenderer, Invalid };
struct MascotRequest {
  unsigned avatar{}, theme{}, size{75}, dpi{96};
  Phase phase{Phase::Idle};
  bool pixel{true}, hoverTools{true}, passiveGreeting{false};
  bool animationInactive{true}, fixtureOnly{false};
};
Route route(const MascotRequest&) noexcept;
class CollapsedFrame {
public:
  // Direct native Blood DLL to two GDI memory bitmaps. No presentation method.
  bool prepare(const MascotRequest&, bool shadow);
  Size dimensions() const noexcept { return size_; }
  std::span<const std::uint8_t> straight() const noexcept { return rgba_; }
  std::span<const std::uint8_t> premultiplied() const noexcept { return pbgra_; }
  const MemoryDib& visual() const noexcept { return visual_; }
  const MemoryDib& interactive() const noexcept { return interactive_; }
  Hit hit(Point p) const noexcept;
private:
  Size size_{};
  std::vector<std::uint8_t> rgba_,pbgra_,mask_,v_,i_;
  MemoryDib visual_,interactive_;
  void clear() noexcept;
};
}
