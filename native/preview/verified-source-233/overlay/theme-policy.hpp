#pragma once
#include <optional>
#include <cstdint>
#include <string_view>
namespace dotty_theme {
struct Colour{uint8_t r,g,b;};
enum class Tone{dark,muted_light};
constexpr bool dark_background(std::optional<Colour> c) noexcept {
 // Conservative fallback for unknown/unavailable OS state, never white.
 if(!c)return true;
 return 2u*c->r+5u*c->g+c->b<=8u*128u;
}
constexpr Tone resolve(std::wstring_view preference,std::optional<Colour> c) noexcept{
 if(preference==L"dark")return Tone::dark;
 if(preference==L"light")return Tone::muted_light;
 return dark_background(c)?Tone::dark:Tone::muted_light;
}
}
