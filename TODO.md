# Stable roadmap

This branch extends Electron 0.12.2 (1736dec). Preserve the released shell, sprites, fonts, interaction and profile. The Blood/WebView2 experiment remains paused on lightweight-webview2. Scope every verification to its branch.

- [x] Confirm original runtime and isolated avatar smoke, 63 baseline tests.
- [x] Windows 0.12.2 development build passed 68 tests including in-memory German WAV rendering and isolated Electron control smoke. Three accessible desktop voices here. Speaker playback remains unverified.
- [x] Local German Nano pack rendered and played a spoken sentence including 42. Process meter registered 82 samples. No English neural pack verified.
- [ ] Provide a reproducible licensed optional pack and test longer text.
- [ ] Local speech and explicit voice selection, original voice support, stop and opt-in automatic reading.
- [x] Unit-tested permission scope, rejection of OS denial, saved consent and revoke. 70 tests passed. Live microphone, call and OS dialogs untested.
- [ ] Verify profile continuity, scoped microphone consent and safe resource savings.
- [x] Reopened the existing Electron chat partition twice on the saved personal route. The original composer and a prior assistant reply were present both times without sign-in. No message sent.
- [x] Language picker fixtures and isolated Electron panel checks passed. The official page had no current language card. Live selection, historical cards, general choices and an end-to-end reply remain open.
- [ ] Official choices and authorized inline images. Continue B through E in order with F for each release.
- [ ] Verify on Windows with rollback before updating any installation.

## Original plan retained in full

The following checkmarks and native implementation notes apply only to lightweight-webview2. Shared features remain requirements here.

# Dotty native roadmap

Checked items have scoped test evidence. Implemented means pending verification. Blocked items require the named gate. Everything else is planned. Ship A through the F checks first, then repeat F for B–E.

## A — Native Windows parity
- [x] Confirmed signed-in restore after preview restart via Options (Connected). Tested idle lilac bunny at 142% with the Windows region mask. See [source review](https://github.com/koosoli/Dotty/blob/lightweight-webview2/lightweight/PARITY.md).
- [ ] Resolve 1 px idle sprite height difference, antialiasing and hover toolbelt. Verify all source mappings before declaring parity.
- [ ] Verify live delivery and reply. The single connection test left a draft. The poll priority fix passed the offline fixture only.
- [x] Tested Blood Windows build, pixel gallery, scale controls, tray activation, shortcut presets and offline WebView2 bind, send and history fixture.
- [x] Tested signed-in HAL on Windows through the native Chat entry point with the verified saved Dot identifier. The preview remained connected after hiding WebView2. No credentials copied.
- [x] Offline test restored selection across processes and controller recreation, then revalidated and refused sends after disconnect.
- [ ] Implemented Connect your Dot, verified-route setup hiding and automatic restore. Verify restart and upgrade on real HAL, Eco wake and explicit logout via official UI. No private APIs.
- [ ] Match 0.12.2 floating comic bubbles, draggable mascot, fixed scale, hover-only toggle, pet/work/phone animation, themes, Clippy and HAL, quiet adjustable sounds, configurable hotkeys, menu quit and optional autostart.
- [ ] Verify real replies, history, attachments, dictation, calls, one-shot screen sharing and Brain presets. Guard outside dismissal during drafts, attachments, sends, calls, dialogs and dictation.
- [ ] Render official multiple-choice cards as keyboard-accessible native buttons. Preserve state, history and free text. Dispatch the exact original choice once. Never proxy sensitive approvals.
- [ ] Implemented scoped persistent microphone permission. Verify revoke, OS denial, verified-origin microphone only and deliberate capture.
- [x] Tested isolated German Nano and Apptor synthesis with ten offline transcription matches.
- [ ] Blocked on actual playback and quality tests before neural default. Verify DE/EN, explicit system and official modes, best installed language then English fallback, missing voice handling, preview, stop, one-shot and persistent new-reply toggle in bubble and settings.
- [ ] Keep UI and policy in Blood with narrow adapters. Profile CPU, GPU and memory separately for host and children at idle, chat, waiting, calls and inactivity. Lazy event-driven Eco must preserve notifications and sessions.
- [ ] Test Windows x64, Pop!_OS/Linux WebKitGTK and macOS WKWebView separately. No desktop support claims before verification.

## B — Visual protocol
- [ ] Versioned declarative JSON only in fenced dotty-visual blocks. Validate schema, depth, size and compute bounds. Safe text fallback. No generated code, scripts, HTML, commands or implicit file/network access.
- [ ] Native Blood gpu, shader, motion, image and math for 2D/3D charts, scenes, labels, sliders, pause and reduced motion. Explicit zoom, open and save for authorized inline images.
- [ ] Discoverable opt-in Dot instruction preset with examples. No silent edits. Local rendering uses no model request. Normal Dot limits apply.

## C — Interaction
- [ ] Checklists, polls, comparisons, calculators, quizzes, private pinboard with opt-in persistence and delete. Shortcut help for explicitly selected text only.
- [ ] Evaluate installed Bloodshot at D:\ArtCraft\Bloodshot, MIT 0.1.0 experimental Windows and Blood 0.0.23 pin. Optional bounded dotty-film timeline with trusted renderer, preview, play, export, limits and cancellation. No arbitrary compilation, shell or resident service. Default to lightweight native graphics.

## D — Reviewed coding
- [ ] Manual dotty-patch only inside selected projects and files. Validate patches, contain links and paths, review diff, explicitly apply and undo. No silent uploads.
- [ ] Local, Hybrid default with confirmation before delegation, and Codex modes. Prefer supported CLI or MCP. Show model usage separately from local CPU work.
- [ ] Allowlisted build, compile and test runner with approval of exact executable, arguments and contained working directory. Visible stdout, stderr, exit, duration, cancel, timeout and resource limits. No hidden execution, arbitrary generated commands or quota bypass.

## E — Local outputs
- [ ] Discover OS Downloads/Dotty via known folders. Configurable outputs, scratch, temporary files, pins and workflows. Protected app data for authentication. Review permissions, atomic writes and cleanup.
- [ ] Shared validated protocol for native PDF, sheets, presentations, deterministic crop, resize, conversion, color edits and reusable allowlisted workflows.

## F — Every release
- [ ] Audit maintainability, errors, privacy, secrets, assets and dependency licenses. Run Blood check, lint, tests, Windows build, authenticated regression and performance tests. Record handwritten language counts excluding generated, vendored and asset files.
- [ ] Update README, architecture, support matrix, install/build instructions and English screenshots where possible, German acceptable. Preserve license and sponsor links.
- [ ] Blocked on real core verification. Publish changelog, checksums and portable Windows package. Back up installation and settings, test rollback and launch through normal shortcut before retiring stable.
