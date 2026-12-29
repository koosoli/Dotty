# Actual host hydration seam (after Preview23 acceptance, source-only)

Existing `load_appearance()` is correctly local-first: recover safe private 23 cosmetics before `visual_.init`, set local panel preferences, explicitly remembered route only in setup edit (not auto-connect). `PanelState::synchronize` updates remote content/status and does not overwrite local preferences. Do NOT re-read actual profile or overwrite local cosmetics on every official login/route change. Do not copy previous browser cookies, permission state or legacy protected fields.

Add a read-only trusted `SettingsBinding::verified_appearance()` returning optional JsonObject from its existing store only when `ready()&&!uncertain()` and current owner thread; catch and return none. No extra storage read, no exposed IPC. Existing `initialize` already returns recovered exact safe cosmetics. This readback is verified immutable store state, not actual effect proof.

When `load_appearance` succeeds, ordinary existing CosmeticSettings current and panel state are applied; when uncertain or unavailable, remain safe built-in seed and show explicit local-storage warning once, no automatic new seed/repair or session mutation fallback while uncertain. Do not open a window or touch focus just to report hydration.

After exact successful `visual_.presentCollapsed(...)` in the existing `collapse()` native branch, optional owner-only proof hook (NOT hidden test mode and NOT a separate presentation):

    if (!appearanceEvidence_) appearanceEvidence_=std::make_unique<dotty_appearance::Hydration>(GetCurrentProcessId());
    if (auto actualSaved=settings_.verified_appearance(); actualSaved&&cosmetic_) {
        auto applied=cosmetic_->exposed();
        if(actualSaved->Stringify()==applied.Stringify()) {
          dotty_appearance::Scope scope{GetCurrentProcessId(),visual_.visualEpoch(),settings_revision_,coordinator_.snapshot().generation};
          if(appearanceEvidence_->begin(scope,*actualSaved,true))
             dotty_appearance::observe_native_idle(*appearanceEvidence_,scope,visual_);
        } else appearanceEvidence_->invalidate(GetCurrentProcessId());
    } else appearanceEvidence_->invalidate(GetCurrentProcessId());

`appearanceEvidence_` private host member, never remote/UI command. `visual_.visualEpoch` exact native presentation generation; no mixing with local WebView generation. This starts fresh local-surface proof each successful native presentation and verifies only actual 5 native idle fields. Other fields remain pending; do not aggregate into claim of 23-field parity. On native→local handoff invalidate native evidence for owner; local fallback uses original UI, no forced config substitution. Route changes alone can invalidate reply evidence via explicit `change_scope` with same owner/generation/revision and new monotonic route ID; never use route hint as authority. Future trusted local effect adapters need separate monotonic surface generation or unified owner lifecycle, not blindly reuse raw local WebView generation with native epoch (different namespaces). Current seam intentionally only native idle proof.

Invalidate evidence on any settings revision change, storage uncertainty/root loss, native failed/hidden owner, shutdown, or local/native handoff. No new UI or hidden window, no wake timer, no focus change. A visible actual fallback or mismatch is not a storage failure; retain approved durable prefs and mark effects pending/failed. Root may report only exact measured native idle proof after approved actual installed runtime acceptance. Pure synthetic checks do not prove actual rendered UI. Actual non-native style/name/language, motion/greeting, panel chatTop/chatSize/full official placement, response UI/history, badge and privacy need explicit source/effect-specific acceptance. This hook is candidate source; parent/bridge decides integration after final preview and compilation slots.
