# Original Dotty → native Blood parity audit

The reference is the last working installed experimental Electron Dotty Blood.16 (`e43a28d157fdb5dbd1d054a9c2def04da0424099`), not the rejected native preview. This is a strict, ongoing line/function audit, not a feature-complete claim. There are **192 tracked reference files**, 12,886 text source/document/test lines, and 1,784 JS/TS AST function-like bodies or non-JS declaration hints in the reference inventory. All reference paths were preserved byte-for-byte in the native source checkout at audit start `5f27c1c`, but many are not executed in the no-Electron host. Identical source is **not** functional parity.

## Method

- `legacy-file-inventory.csv` is the immutable complete tracked-file inventory with SHA256 and every text line count, including tests/docs/assets. Binary assets are marked binary, not ignored. `legacy-function-inventory.csv` enumerates AST JS functions, anonymous callbacks and methods, and conservative declarations for Blood/C/C++/Python/PowerShell; non-JS complete line review remains manual. `inventory.cjs` regenerates from the exact reference commit without running app code.
- Audit every executable line and function, including inline event handlers, timers, callbacks, IPC, configuration and fallbacks, using old source file+line and exact corresponding native implementation. Assign exact/partial/missing/regressed/intentional safety restriction; add proof and explicit real-device/visible test requirement. A stub, test-only adapter, source-byte match, synthetic fixture, or standalone Blood function is not live parity. Preserve old semantics unless a necessary safety restriction is explicit.
- Compare in actual packaged artifact, not only fixture layout. Hidden fixture must exercise the same host state path the user uses, not bypass it by starting a fresh prepositioned controller. Native visual tests must not flash or take focus from other apps. Do not copy old credentials or weaken consent.
- Pin audit to reference and current commit; update coverage as agents deliver actual review. Unreviewed inventory rows remain **unreviewed** until a concrete mapping exists.

## Ownership / complete coverage

| Slice | Responsible | Scope |
|---|---|---|
| Actual host and official bridge | Bridge | main/preload lifecycle, login/sign-in/connection, send/choice/history, windows/tray/shortcuts/startup/focus/monitor and IPC |
| Original avatar visuals | UI | avatar HTML/CSS/JS visual events, hearts/petting, hop/work/call/idle animation, settings/appearance, drag/resize/buttons/hover |
| Typed data, interactions and chat | Scene | protocol/navigation/DOM/chat/reply/history/choices/read and timeout/size state, Blood core mappings, source semantics |
| Document/attachment/image/visual cards | Image | source/renderers, recipes, PNG/vision/attachments, document exports and safe approved upload integration |
| Settings, Brain, coding and MCP/IO | Docs | persistence/pins, project folder/file/coding/undo/compilation/diagnostics/MCP/approved storage |
| Audio, mic and platform | Platform | TTS voices/Nano, notification tone, dictation and calls, mic permission/revocation, platform boundaries |
| Build/package and release | Root | source inventory, original build/install/testing and actual package/closed assets, compiler/ABI/manifest, independent build/install/visual tests and user acceptance |

## Live regression blockers (actual user reports, 29 Dec)

| Report | Root cause / status | Required gate |
|---|---|---|
| No chat or any panels open | Confirmed packaged `ui-assets` had 12 files but native closed runtime accepts exactly 9; package initialization refused every panel. Fixed package source and regression test. | Actual extracted archive exact whitelist and production open path now independently passed in 2.2.1; user visible acceptance pending. |
| Native tools do not open reliably | Native noactivate tool taps required SetCapture success (foreground-limited); refusal canceled regular taps. Source fix in progress. | Actual production WndProc 14 taps and 2 leave cancels now independently passed; user visible acceptance pending. |
| Reopened/other local panels can stall | Reused hidden WebView controller viewport resize not proved by pre-positioned fresh fixture; strict layout gate awaited show. Timeout guard order and stale callback epoch defects, unconditional approval reflow. | Same host collapse→chat→collapse→settings→brain→coding→chat lifecycle now independently passed hidden; actual user visible acceptance pending. |
| Pet hearts gone | Native frozen hover frame cannot express original CSS heart/petting motion. | Preserve source motion/timing and actual pointer activation; transparent DComp active fallback or exact native scheduler. |
| Original reply and status behavior | Verified source audit found showText privacy mismatch, unread/newReplyPending missing, streamed chunk sequence increments, no-op markRead/fit/timeout, stale history, draft/choice response discrepancies. | Old baseline/read/sequence/timeout/active history/explicit approval semantics in actual host; no false successful send. |

## Release rule

No stable or main promotion until line/function review catches differences and actual user-visible/functional tests meet original behavior. Keep the port moving through verified small changes, never claim remaining regressions solved because code exists. The native preview is still experimental. User explicitly wants the native port continued, not a downgrade.

First review slices: [Host and IPC](LEGACY-HOST-PARITY-AUDIT.md), [Visual and interaction](VISUAL-PARITY-AUDIT.md), [Settings/coding/IO](SETTINGS-CODING-IO-AUDIT.md), [Chat and data](CHAT-PARITY-AUDIT.md). Scene includes 149 exact inventory-row reviews and 72 shared chat/reply rows; overlap stays conservative, do not claim a function fully reviewed on one slice alone. Platform and image review slices are included. All 1,784 function/test inventory entries and all 12,886 text lines now have reviewed ranges; this measures audit coverage, not parity completion. Binary assets retain source identity only. Current native panel-open hotfix has actual host hidden lifecycle and packaged asset parity proof; user-visible acceptance pending.
