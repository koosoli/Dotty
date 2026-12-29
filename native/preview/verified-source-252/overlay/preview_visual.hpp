#pragma once
#include <windows.h>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <vector>
namespace dotty_preview {
struct PreviewKey {
 unsigned avatar{},theme{},size{},dpi{},phase{},flags{};
 std::uint64_t elapsed{},source{};
 bool operator==(const PreviewKey&)const=default;
};
enum class PreviewIntentKind {Chat,Reply,Brain,Coding,Settings,Voice,Vision,Menu,Drag,Resize,HoverFallback,PetEnter,PetMotion,PetLeave,UnsupportedKey,UnsupportedDpi,UnsupportedInput,Close};
struct PreviewIntent {PreviewIntentKind kind;int dx{},dy{};uint64_t visualEpoch{};PreviewKey key{};};
using Callback=std::function<void(const PreviewIntent&)>;
class PreviewVisualHost {
 struct Impl;std::unique_ptr<Impl> impl_;
public:
 PreviewVisualHost();~PreviewVisualHost();
 PreviewVisualHost(const PreviewVisualHost&)=delete;PreviewVisualHost& operator=(const PreviewVisualHost&)=delete;
 // Creates hidden own HWNDs only after verifying a closed pinned atlas directory.
 // Call from owning native UI thread, not from WebMessage code.
 // Owning entrypoint registers/releases the combined Blood runtime once.
 bool init(HINSTANCE instance,const std::filesystem::path& atlasDir,Callback callback);
 std::optional<PreviewKey> idleKey(unsigned avatar,unsigned theme,unsigned size,unsigned dpi,bool tools=false)const;
 std::optional<PreviewKey> quietIdleKey(unsigned dpi,bool systemDark)const;
 std::optional<PreviewKey> quietIdleKey(unsigned size,bool german,unsigned dpi,bool systemDark)const;
 std::vector<PreviewKey> supportedKeys()const;
 std::uint64_t sourceToken()const noexcept;
 // Explicit owner must hide local system-WebView surface before invoking.
 // Real presentation is implementation only; compile-tested, not executed.
 // Sampled dynamic key requires explicit debug-preview opt-in; production
 // animation timeline is still unsupported and falls back to local WebView.
 bool presentCollapsed(PreviewKey key,POINT physicalTopLeft,bool topmost,bool allowAnimatedSample=false);
 bool moveNoActivate(POINT physicalTopLeft);
 // Cold panel preparation: revoke input, retain exact visual alpha only.
 bool suspendInput(PreviewKey expectedIdle);
 bool retainedVisual(PreviewKey expectedIdle,uint64_t epoch)const noexcept;
 void hideAndRelease() noexcept;
 void destroy() noexcept;
 HWND inputHwnd()const noexcept;
 HWND visualHwnd()const noexcept;
 bool presented()const noexcept;
 bool ownedHover()const noexcept;
 bool ownedPress()const noexcept;
 uint64_t visualEpoch()const noexcept;
#ifdef DOTTY_VISUAL_TAP_FIXTURE
 std::optional<PreviewKey> fixtureQuietKey(unsigned dpi,bool systemDark)const;
 std::optional<PreviewKey> fixtureQuietKey(unsigned size,bool german,unsigned dpi,bool systemDark)const;
 bool fixtureTap(PreviewKey key,unsigned hitCode,bool leaveBeforeUp=false);
 bool fixtureHover(PreviewKey key);
 bool fixtureColdFrame(PreviewKey key);
 bool fixtureCloseRequest(bool visualWindow);
 bool fixtureSuspendInput(PreviewKey expectedIdle);
 bool fixtureRetainedVisual(PreviewKey expectedIdle,uint64_t epoch)const noexcept;
#endif
 RECT physicalBounds()const noexcept;
};
}
