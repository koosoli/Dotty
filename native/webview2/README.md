# Native WebView2 bridge contract spike

This separate scratch checkpoint uses the current production public Dot DOM scripts from the Blood-modular checkout. It is a meaningful native adapter component, not a released desktop shell. It never creates a WebView, browser, profile or window. All examples use synthetic offline IDs. No network or account access.

## What was built and verified

- bridge-gen.cjs emits 13 compile-time templates from current app/dot-bridge.cjs, app/attachment-bridge.cjs, app/history-bridge.cjs, app/dom.cjs and app/reply-image.cjs. Node runs at build time only, no private endpoints or runtime Node.
- adapter.cpp contains bounded typed Status, Card, FileMeta, AttachmentStatus, SendResult, Stamp and Request; fixed numeric StatusWire C ABI; manual canonical card JSON field order, exact canonical HTTPS personal Dot route gate, single-pass slot replacement that cannot reinterpret text as later tokens; read-only status/history, hidden-only follow, exact choices, attachment prepare/status/clear and attached send, observer install/remove, row read aloud, exact image rect template generation.
- Real WebView2 COM contract: get_Source is checked independently of renderer route, then ExecuteScript composes a generation/ticket/operation + caller-generated random command nonce scoped asynchronous result slot. Companion poll_checked reads the one completed value once; cancel removes only that slot. Caller owns lifecycle, deadlines and callback generation verification. No automatically retried send. Renderer response remains untrusted: validate typed result before use.
- C++ fixture compiles and links with installed clang-cl, MSVC 14.44.35207, WinSDK 10.0.26100.0 and local pinned WebView2 SDK from old spike (1.0.2903.40). Native offline route/stamp/card/attachment/submit-status/COM-null assertions pass. The actual COM execution path is compiled but not exercised with a controller.
- Two additional Node tests compare all 13 native-emitted scripts byte-for-byte against production JS generators after normalising newlines; execute generated Promise slot protocol using an offline VM, including duplicate begin, pending, consume once, cancel and late completion.
- 36/36 copied original adapter/choice/attachment/observer/history/image/read-aloud fixture tests pass. No visible browser, no sign-in, no account URLs or profile touched.

## Integration path

Promote ONLY bridge-gen.cjs, adapter.cpp (split public header as needed), fixture.cpp, native-parity.test.cjs and this note to native/webview-bridge or lightweight host branch in a separate reviewed commit; use current production app imports, not scratch fixture tree. Generated scripts.h reproducibly built, not manually edited. Do not copy fixture.exe/obj, scratch app files, or credentials/profiles. Root remains in control of branch promotion. The existing lightweight/windows.cpp currently defines build-time bridge.cjs, source checks, Promise slot callbacks, status parse, Registry selection and microphone; replace those adapter pieces incrementally, not all host/UI.

Native host should hold trusted current controller generation, expected selected ID, current official top-frame source, pending ticket and one operation. Route parsing here deliberately accepts only canonical /dots/ID and /dots?id=ID (including trailing slash variants); encoded or extra-query source falls back to official UI. Browser JS still independently checks expected ID inside page; no canonicalisation or URL rewriting to force an account. Never trust a page-provided URL/nonce/gesture. Clear pending ticket and observer on navigation/rebind/close/crash, refuse stale callback even on same route. Source checks alone do not prove frame ownership; host obtains current top-level frame metadata.

Choices require explicit trusted local UI gesture, actual current card/id/label, not attempted, no active call; setup and unknown call go to official chat. Existing DOM validator still has final say about sensitive labels, exact row, original controls and card shape. Strict native guard is a new conservative boundary (not proven live parity). Native request fields are internal host facts, not direct renderer IPC. Before integrating, use previous host-port contract to verify trusted panel/gesture and original exact session status. Canonical card field order preserved because existing JS checks JSON.stringify equality before clicking.

Attachment native metadata does not contain file paths or bytes. Host must validate real user-selected paths, sizes, MIME/image limits, NFC/case-insensitive distinct names and unchanged file properties with current JS rules (native extra metadata validator alone is not a full Unicode normalizer). Prepare response selector must exactly match marker. **No CDP file transfer implemented here.** Next use WebView2 CallDevToolsProtocolMethod against unique marked file input only, exact current route, explicitly chosen paths; transfer once; verify official preview status; revalidate in existing DOM attached-send operation. Failure opens official composer; never silently send or retry. A pending/unconfirmed attachment state blocks subsequent plain send until user reviews/discards it.

## Remaining release blockers

1. Incorporate into old controller lifecycle, timeout and generation-stamped async callback flow. Existing Windows COM options must continue disabling host objects, remote WebMessage, popup and arbitrary navigation; official WebView owns TLS/login/profile. Do not import profile or credentials.
2. Actual approved observer console signal via WebView2 CDP execution context-to-top-frame mapping; if not verifiable, omit and use sparse fallback polling. No page command channel. Only exact marker signals re-read; never executes instructions.
3. Actual user-selected CDP files, attachment readiness/card result extraction and no retry on timeout/submitted unknown; typed history and inline image result transport/capture; all real browser/UI tests still required.
4. StatusWire returns fixed flags/call/card kind/count and bounded lengths. C++ owns actual typed strings/cards for now; add explicit length-checked copyout accessors and generation association as Blood UI needs them, do not expose raw page JSON. History currently has generator only; add bounded typed message array extraction and total budget before presenting native history. Image rect generator only; add explicit exact overlay-safe capture; do not broaden cross-origin access. Read aloud action only uses actual row; menu fallback and call/microphone state integration remain.
5. Native UI parity, user-approved signed-in send/reply, choices, real attachments, call/privacy/OS denial and rollback; compare connected WebView2 working set/private commit, idle CPU, startup and latency against stable Electron. No RAM claim from this offline adapter.

## Reproduce

Run build.ps1 in this isolated directory; uses already installed compiler and SDK. It generates templates, builds a console-only fixture and runs all tests. It does not launch a graphical window or contact any service.

## Transport continuation

See TRANSPORT.md for the subsequent typed native history/image transport, C ABI
bounded extraction, capture metadata and offline selected-file/observer state
models. Current template count is 14 and copied DOM fixtures 40/40. Both native
console fixtures are built by build.ps1. The original 13-template milestone
above remains historical evidence; actual CDP/capture/controller is still not
connected.

## Source-only runtime gate

This relocatable source directory is deliberately non-production. See RUNTIME.md
for actual hidden synthetic WebView2 runtime evidence, pinned local dependency
build commands and the strict fixture-only route boundary. TRANSPORT.md
describes typed native history/image and offline transfer/observer models.
