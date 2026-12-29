# Native-host v2 staging (experimental, not installable)

This branch is the next stage toward a lightweight native Blood desktop companion. It is based on the verified Blood.14 experimental Electron app, and does **not** replace the installed app, main/stable-roadmap, or any personal profile. Do not start a live account session or promote this branch as a release until the integration gates below pass. See the [living module map](https://github.com/koosoli/Dotty/blob/experimental/blood-modular/docs/BLOOD-MODULE-MAP.md) for active installed ports.

## Architecture

- Blood owns portable state, geometry, bounded data and document transforms, 3D raster, text preparation and host categories.
- A native collapsed mascot should use original source-derived pixel assets and alpha-aware OS compositing. Keep the existing renderer for any unverified variant/state; do not make a visually simplified replacement.
- Complex panels may be hosted lazily in an isolated system WebView using the existing pixel HTML/CSS/assets. The official personal Dot uses its own system-WebView environment and official browser UI; no account cookie/profile copying, private endpoints or unrestricted bridge.
- Narrow platform adapters handle official browser events, permission prompts, selected files, protected storage, physical input and audio. They never accept an arbitrary shell command or model-generated executable payload.

## Verified stages and open gates

| Stage | Status | Evidence / next requirement |
|---|---|---|
| Official WebView2 bridge | 🟡 Native fixture ready | [webview2/](webview2/) compiles against pinned SDK; 14 exact current DOM script generators, offline transport/route/attachment/choice/history fixtures, actual hidden synthetic runtime Promise/ticket and frame observer tests. No real account or transfer, native host controller lifecycle still needed. |
| Source-derived native avatar | 🟡 Native fixture ready | [collapsed-avatar/](collapsed-avatar/) direct Blood DLL → GDI alpha transport, 245 synthetic frames and 8.27M pixels exact transport. Opaque body pixel match, whole frame 81.07% parity; existing renderer remains authoritative. |
| Windows alpha transport | 🟡 Native fixture ready | [collapsed-avatar/](collapsed-avatar/) premultiplied BGRA, semantic masks, negative monitor/DPI and no-activation APIs tested synthetically. No actual HWND presentation yet. |
| Local UI via WebView2 | ⚪ Deferred until visual benefit | Hidden equal Blood.6 synthetic DOM loaded; WebView2 private commit 133.2 MiB vs Electron 146.4 MiB, but working set 294.5 vs 275 MiB. No hidden WebView screenshot was obtainable; mixed measurements are not a whole-app resource win. Prefer native collapsed mascot and lazy complex panels. |
| File publication | 🟡 Native adapter fixture ready | [atomic-io/](atomic-io/) 64 synthetic filesystem checks, handle-relative exclusive staging and non-replacing rename, one-shot consent and exact frozen publication identity model. Actual platform wiring still needed. |
| File/folder picker | 🟡 Compile-only candidate | [picker/](picker/) default disabled UI C ABI, 4,800 synthetic bounded UTF-16 wire fixtures; real COM dialog branch compiled only, never launched. |
| Local pin privacy | 🟡 Synthetic DPAPI v2 candidate | [pins-dpapi/](pins-dpapi/) old synthetic safeStorage v10 ciphertext is profile-bound and cannot be treated as raw DPAPI. Retain the old store, require explicit local migration via existing Electron API if needed; never extract account/profile keys. |
| Voice / mic / shortcuts | 🟡 Platform boundary | Current active native SAPI labels, text core and original playback/permissions work in Electron. [sapi-render/](sapi-render/) native in-memory SAPI synthesis tested without playback and cross-platform contract documented. Actual device/cancel/consent parity still required. Keep small C++ OS hook until native host owns events. |
| Session, history, image and attachments | 🟡 Offline bridge and typed models | Keep exact route, original DOM checks, trusted explicit gestures, current generation, one submission, no retry after unknown. Actual selected-file CDP transfer, capture and live consent still unverified. |
| Linux/macOS | 🔵 Pending | Independent system adapter implementations and tests, not inferred from Windows proof. |

## Non-negotiable release gates

1. Preserve all original Dotty avatar shapes, colors, fonts, controls, dark/light themes, hover/petting, calls, laptop and joy hops, scale and multi-monitor movement. Test exact same-DPI full-frame visual fixtures; hidden capture or memory-only synthetic tests must not create visible/focused windows. Only explicit click/shortcut may focus a composer.
2. Keep the official personal Dot connection: same exact selected route, actual login/choice cards, compact reply and images, history, drafts, attachments, calls, settings, persistent revocable microphone permission; never simulate an authorization or create hidden account shortcuts.
3. Keep explicit local code review and file permissions; exact path identity, non-replacing atomic publication, undo and independent reference checks remain authoritative. Protect data and don't log account content, input text or credentials.
4. Run all old/new regression tests, actual hidden synthetic host integration, package/native dependencies reproducibly, benchmark equivalent idle and connected workloads (private commit, working set, CPU, startup, reply latency and idle growth). Report mixed or negative results; do not advertise savings just because code changed language.
5. Native host installation only once functional and visual parity has been proven; stable installed app and rollback retained. Physical mic/audio/shortcut/window interactions and a real account connection need appropriate consent and dedicated tests. No further visible test window or focus theft.

Build and test each source-only prototype in isolation; optional system SDKs are local prerequisites, not committed artifacts. No user profiles, screenshots of the user desktop, private input, generated executables or compiler archives are tracked.

## Independent integration verification

The staged WebView2 bridge was rebuilt from normalized, source-manifest-verified files, including all 22 promoted Node fixtures and a hidden actual Evergreen synthetic controller run (two accepted top-frame signals / two rejected, route guard and generation invalidation, no fixture focus). The collapsed-avatar module was independently compiled and linked from the staged native Blood DLL: 245 frames, 8,279,628 pixels exact RGBA-to-PBGRA transport, 100 memory-only rebuilds in 40.50 ms; no HWND presented. Atomic-IO standalone C and Blood FFI both independently passed 32 synthetic filesystem checks plus frozen-approval lifecycle tests. Picker, protected storage and SAPI memory-render source-only modules were independently built/tested by the internal agents; they remain non-production, and real native host interaction gates still apply.
