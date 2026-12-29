# Local controls extension (synthetic only)

Replace these five files under `native/webview2/` on top of the local-panel, shell and coordinator candidates. `build-local-panel.ps1` now generates `synthetic-presets.json` from exact app-owned `app/presets.cjs` at build time. Keep the existing `synthetic-state.json`, `local-ui-gen.cjs` and upstream support sources; none of them are user data.

## Boundary / verified behaviour

- Exact original local avatar HTML/CSS/JS and app-defined English/German presets; only in-memory cosmetics (including locale) update. Native bind, exact local controller/source/main-frame, immutable owner, monotonic generation/ID, bounded fields/queues and explicit one-use native permits remain authoritative.
- Brain opens the real editor, selects a preset, and edits its local field. Save rejects the Promise so the existing renderer cannot falsely say saved; share explicitly denies remote send. No persistent preferences or brain update.
- Coding opens the original panel and offers a clearly marked synthetic read-only project label after a trusted fixture-only permit; no physical directory selected, no file reads/writes. Check/patch/undo/cancel and coding/Work modes are explicitly denied; no subprocess or remote send. Unknown actions/modes/paths are rejected at the IPC boundary.
- Vision only returns localized denial after exact typed local intent, no capture page/controller, source enumeration or screen data. Voice settings, TTS sampling, read-aloud, call and dictation are denied/no-op; dictation does not insert text into the draft. No device activation or permission request. Full platform/image/file contracts remain staged independently.
- Existing remote fixture still permits its explicitly synthetic, owner-approved chat and choice/history. The later Brain, coding, audio, vision operations do not increment its send count. The previous navigation, child-frame, focus and hidden controller tests remain in the same fixture.

## Reproduction

Use the existing pinned local WebView2 prerequisites and prior `build-local-panel.ps1` invocation with the same parameters; `-RunHiddenRuntimeFixture` re-runs both local and remote synthetic controllers using fresh empty profiles and original whitelisted local assets. No live ChatGPT, account, installed app profile, physical device, real filesystem task or visible window. The fixture requires an existing WebView2 installed runtime; no installation occurs. The source-only package contains no DLLs, SDK, profile, logs or generated presets.

Verified on OliTower: deterministic native fixture passed (including exact bilingual preset names, atomic cosmetics, malformed/unknown ops, one-time Vision permit), and actual hidden integrated runtime passed: source about:blank, production route denied, 2 top-frame signals / 2 rejected, 2 navigations, 0 blocked network/resource/nav, 1 local denial (forged identity), 0 unrelated foreground changes, both controllers hidden and fixture never focused. This is not a production or physical microphone/capture signoff; capability gates remain closed.