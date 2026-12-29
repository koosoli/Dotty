# Stable roadmap

## dev.20
- [x] Toggle chat by repeating shortcut and animate the full clamped displacement.

## dev.19
- [x] Repeated shortcut focus, typing laptop and clamped bubble hop.
- [ ] Verify physical shortcut and live working animation on installed app.

## dev.18
- [x] Verified actual Dot image and zoom in installed Dev.17; reserve space for the caption and controls.
- [ ] Verify image bubble height in installed Dev.18.

## dev.17
- [x] Optional Windows-only Ctrl+Alt+Shift chord, fire on release with no other key, no key logging or suppression, helper self-test and normal shortcut compatibility.
- [ ] Physical one-handed modifier shortcut test with user; verify process exits with app.

## dev.16
- [x] Live image attachment existed in the original chat but did not appear in the mini bubble. Added bounded image detection, local on-demand preview and inline thumbnail with zoom.
- [ ] Verify actual attachment preview after install; cross-origin and off-screen cases must fail closed to original chat.

## dev.15
- [x] Diagnosed stale virtualized history: the original conversation can open scrolled up, with an explicit jump-to-latest control. Added exact-route hidden-only follow and guarded historical rows.
- [ ] Verify restart and real message/card latency without opening the full chat.
- [ ] Live test image attachments in real Dot responses.

## dev.14
- [x] Live inspection reproduced a question-labelled toggle group in official chat that was missing from Dotty. Extended recognition and event fingerprints; lower fallback polling latency.
- [ ] Verify actual card appears and accepts a selection from the new installed build. Measure delivery latency; safe official handoff for approval cards.

## dev.13
- [x] Compact incoming bubbles, click to expand the reply composer, transient unread label with persistent counter, and double-click mascot to open chat (local source).
- [x] Normal-chat patch proposals by default; separate explicit Work/Codex option; existing local reviewed patch and syntax-check workflow remains.
- [ ] Verify actual personal Dot choice cards and setup/action widgets end to end. Recognised choice groups use exact official controls; sensitive setup/consent cards hand off to official chat. Actual official markup and full parity are not verified.
- [ ] Confirm physical Windows microphone/TTS and install preview only after review.

## dev.12
- [x] On-demand local scene3d solids, axes, legend, orbit, reset, close and optional Brain preset. Native Blood rendering remains a separate milestone.

## dev.11
- [x] Save and reuse validated image recipes for up to four explicitly selected files. Additional workflow types remain open.

## dev.10
- [x] Centered square and 16:9 crops and PNG/JPEG copies. Freehand cropping remains out of scope.

## dev.9
- [x] Local text-only PPTX export from validated slides with explicit confirmation. PowerPoint desktop visual review pending.

## dev.8
- [x] Local single-sheet XLSX export from bounded table cards with confirmation and atomic publication. Multi-sheet editing remains outside this increment.

## dev.7
- [x] User confirmed HAL send in dev.6 after resolving a full-chat draft.
- [x] Offline German waveform through the local speech recognizer and both composer buttons, preserving existing text in an isolated profile.
- [ ] Verify the physical default microphone and real speech on dev.7. Test English on a PC with the matching desktop recognizer.


## dev.6 profile recovery
- [x] Inline ChatGPT connection action and opt-in redacted status via local MCP. Live user retry pending.
- [x] Separate profile indicator, normal startup using the saved personal route, stale status rejection and draft/attachment guard tests.
- [ ] Confirm physical Windows dictation insertion with the new local engine.


The main development line (`main` and `stable-roadmap`) extends Electron 0.12.2 (1736dec). Preserve the released shell, sprites, fonts, interaction and profile. The Blood/WebView2 experiment remains paused on lightweight-webview2. Scope every verification to its branch.

- [x] Confirm original runtime and isolated avatar smoke, 63 baseline tests.
- [x] Windows 0.12.2 development build passed 68 tests including in-memory German WAV rendering and isolated Electron control smoke. Three accessible desktop voices here. The separate German neural output was verified on a Windows audio session.
- [x] Local German Nano pack rendered and played a spoken sentence including 42. Process meter registered 82 samples. No English neural pack verified.
- [ ] Provide a reproducible licensed optional pack and test longer text.
- [ ] Local speech and explicit voice selection, original voice support, stop and opt-in automatic reading.
- [x] Unit-tested permission scope, rejection of OS denial, saved consent and revoke. 70 tests passed. Live microphone, call and OS dialogs untested.
- [ ] Verify profile continuity, scoped microphone consent and safe resource savings.
- [x] Reopened the existing Electron chat partition twice on the saved personal route. The original composer and a prior assistant reply were present both times without sign-in. No message sent.
- [x] Language picker fixtures and isolated Electron panel checks passed. The official page had no current language card. A live mini-chat reply and rendered history were subsequently verified in RC1. Live selection and general cards remain open.
- [ ] Official choices and authorized inline images. Continue B through E in order with F for each release.
- [x] 0.13.0-rc.1 published as a Windows prerelease: 75 tests, two portable starts, real mini-chat send/reply and history after a restart. Keep 0.12.2 as rollback; live calling and real choice cards still need tests.
- [ ] Verify on Windows with rollback before updating any installation.

## 0.13.0-dev.5 scope

- [x] Bounded local 2D motion tracks with play, pause, scrub and PNG frame extraction. Explicit playback only.
- [x] Exercise encrypted pins, deletion, selected local PNG preview and selection-to-draft conflict handling with synthetic data.
- [x] Reject wrong route, stale, hidden, ambiguous or cross-origin-restricted assistant image fixtures.
- [ ] Verify actual assistant images and user confirmation dialogs. Test physical Windows voice input. Verify keyboard layout choices.
- [ ] Bloodshot 0.1 project render supports external sources. No invocation until a fixed adapter, restricted output, cancellation and sandbox are verified. 3D, video export, cross-app selection and a persistent desktop pin layout remain open.

## 0.13.0-dev.4 scope

- [x] Exercise all five v1 interactive card types using a synthetic Electron reply. No implicit network or persistence.
- [x] Discover the Downloads workspace, support a user-selected directory and test atomic export in a temporary folder. Reject redirected destinations.
- [x] Test plain-text formatting, CSV escaping, A4 PDF generation and resizing a selected PNG copy. Actual user-selected destinations and native confirmation dialogs still need manual QA.
- [x] Add parser-only TypeScript, module and JSON checks, plus a five-change undo stack and conflict checks.
- [ ] Advanced spreadsheet and presentation layouts, inline authorized images, pinboard, additional workflow types, scratch cleanup on crash, full builds and manual OS dictation remain pending.

## 0.13.0-dev.3 scope

- [x] Local syntax command with confirmation, output bounds, timeout and cancellation. The isolated Electron runner checked input without executing it.
- [x] Manual single-file v1 patch parsing, native review prompt and in-memory last-change undo. Filesystem fixtures exercised conflicts, unique lines, links, BOM and CRLF. A real user-confirmed edit in the app is still pending.
- [x] Offline authenticated MCP fixture and opt-in test run, bounded line handling. Live diagnostics remain pending.
- [x] Version 1 bar chart validation and local rendering in the isolated reply panel.
- [ ] User verification of physical dictation and patch review. General build/test profiles, private live diagnostics, 3D, images and later milestones remain open.

## Windows development checks after RC1

- [x] Verified the RC1 personal mini-chat test reply and its matching history entry after restart. Installed RC1 with a 0.12.2 rollback copy.
- [x] Auto used Anna on a formatted German sample. Four segments rendered from a 505-character fixture. Settings played explicit Nano DE. Windows fallback remains available.
- [x] Confirmed cancellation before key injection when composer focus changed. Electron text insertion preserved existing input in chat and reply. Physical speech still needs a person.
- [x] Local JavaScript syntax check in a temporary project rejected outside paths, links and oversize input. No project code executed. Preserve unrelated full-chat drafts before online submission.
- [x] Authenticated stdio tools for version, local voice integrity, offline fixture and optional fixed tests. No live remote access or send capability.

## Immediate user-reported regressions (28 December 2026)

- [ ] Dictation: reproduce the mini-chat microphone/Windows voice-input failure in a real test. Fix focus and input delivery so speech fills the existing draft, with cancellation and no automatic send. Remove verbose technical messages (Windows voice input opened, waiting for dictation, review draft before sending). Keep only a discreet mic state and a minimal actionable error.
- [ ] TTS: diagnose why Auto falls back to Windows on Olivier's PC. Validate the existing local German neural pack end-to-end, use it when the language is supported, and fall back only when necessary. Settings must allow selecting the provider and an actual available voice, with sample/play/stop and persisted selection. Public optional pack licensing and distribution remain pending; do not claim a bundled neural pack until verified.
- [ ] Coding panel: reproduce the existing-draft guard (`Im ganzen Chat liegt bereits ein Entwurf.`). Preserve any unsent full-chat draft; make legitimate coding flow independent where supported, otherwise provide a minimal safe action. Test with a separate non-destructive, project-scoped task and real progress. Keep local deterministic patch/build/test and official Work/Codex handoff separate; no quota bypass.
- [ ] Dotty local MCP diagnostics/test interface: documented stdio or authenticated localhost-only server with narrow, permission-scoped tools for version, connection status, redacted diagnostic/error logs, UI/panel state and test fixtures, non-sensitive settings review, and explicit allowlisted local build/test operations. Do not expose credentials, cookies, tokens, private chat history, arbitrary shell or broad filesystem access. Test authorization, redaction, path confinement, cancellation and deliberate sends. Do not claim a remote Dot can access custom localhost MCP without a verified supported integration.
- [ ] Keep all mini-chat/panel copy minimal and the original v0.12.2 look intact. No technical filler or promotional descriptions.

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
