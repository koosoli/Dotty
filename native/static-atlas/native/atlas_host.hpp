#pragma once
#include "layered_transport.hpp"
#include <vector>
namespace dotty {
// Test-only composition of native opaque body over exact source-derived
// decor/shadow base. No live route, HWND, arbitrary skin or unverified asset.
bool composeStaticFixture(unsigned avatar,unsigned theme,unsigned size,
  std::span<const std::uint8_t> base,std::vector<std::uint8_t>& straight,
  MemoryDib& visual,MemoryDib& interactive) noexcept;
}
