# Actual native readback addition (bridge review, source only)

In existing PreviewVisualHost public API add `std::optional<PreviewKey> presentedKey() const noexcept;`; in preview_visual.cpp alongside physicalBounds add:

    std::optional<PreviewKey> PreviewVisualHost::presentedKey() const noexcept {
      if(!impl_ || GetCurrentThreadId()!=impl_->ownerThread || !impl_->shown || !impl_->frame)return std::nullopt;
      return impl_->key;
    }

`presentCollapsed` records key/epoch only after verified pinned atlas and native DIB presentation; actual visible ownership subsequently proven by `impl_->shown`. Native readback helper independently checks actual owned HWND pair, physical bounds and DPI and no activation, actual topmost style, committed key/source. Call only after successful native presentation with current durable hydration scope. This verifies 5 idle-surface appearance effects (avatarStyle/theme/size/hideToolsOnIdle frame/avatarTop), not full old semantics of hover or local fallback or every field. If native exact config unsupported or fallback local UI, status remains pending; do not override restored preference to fit atlas. Need separate actual local composition layout/owner event observations for other values; no fake local-render proof. No screen read/capture, no actual window creation here. Actual helper source-only, bridge to compile with owner slot and verify visible UI separately.
