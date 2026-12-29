#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdint>
#include <cstddef>
#include <span>

namespace dotty {
constexpr DWORD VisualExStyle=WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW;
constexpr DWORD InteractiveExStyle=WS_EX_LAYERED|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW;
constexpr DWORD PetStyle=WS_POPUP; // hidden creation, never WS_VISIBLE
constexpr int MaxSide=4096;
struct Size { int w{},h{}; };
struct Point { int x{},y{}; };
struct Rect { int left{},top{},right{},bottom{}; };
enum class Hit : std::uint8_t { None=0, Body, Chat, Voice, Vision, Brain, Coding, Settings, Close, Drag, Resize, Reply };
bool layoutBytes(Size size,std::size_t &out) noexcept;
bool premultiplyRGBA(std::span<const std::uint8_t> in,std::span<std::uint8_t> out) noexcept;
bool splitPremultiplied(std::span<const std::uint8_t> rgba, std::span<const std::uint8_t> hitMask,
                       std::span<std::uint8_t> visual,std::span<std::uint8_t> interactive) noexcept;
Hit hitAt(Size size,std::span<const std::uint8_t> mask,std::span<const std::uint8_t> interactive,Point p) noexcept;
Size footprint(unsigned avatarPercent) noexcept;
Size dpiPixels(Size dip,unsigned dpi) noexcept;
Rect anchoredBounds(Point avatarAnchorPhysical,Size avatarPhysical,Size expandedPhysical,Rect work) noexcept;
class MemoryDib {
public:
    MemoryDib()=default;
    MemoryDib(const MemoryDib&)=delete;
    MemoryDib& operator=(const MemoryDib&)=delete;
    ~MemoryDib(){ reset(); }
    bool create(Size physical) noexcept;
    void reset() noexcept;
    bool uploadPremultiplied(std::span<const std::uint8_t> pbgra) noexcept;
    std::span<const std::uint8_t> bytes() const noexcept { return {pixels_,length_}; }
    Size size() const noexcept { return size_; }
    // Compile-only in fixture. Caller owns the hidden layered HWND.
    bool present(HWND hwnd,Point destinationPhysical) const noexcept;
private:
    HDC dc_{};
    HBITMAP bitmap_{};
    HGDIOBJ old_{};
    std::uint8_t* pixels_{};
    std::size_t length_{};
    Size size_{};
};
// Explicit state changes on a caller-owned window only. No activation.
bool setTopmost(HWND hwnd,bool enabled) noexcept;
bool moveWithoutActivation(HWND hwnd,Point p) noexcept;
}

