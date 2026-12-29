# Hidden synthetic WebView2 runtime gate (non-production)

This is a source-only staged native-host prototype, not a released application or user-chat bridge. No installation, remote account, real Dot URL, sign-in or live profile is included. Only synthetic fixture HTML and inert IDs are used in tests.

## Verified runtime result

Actual installed Evergreen WebView2 159.0.4402.78 on Windows x64, pinned SDK 1.0.2903.40, MSVC 14.44.35207, Windows SDK 10.0.26100.0. The runtime-fixture.cpp console harness creates a hidden NOACTIVATE/TOOLWINDOW HWND (never shown), controller IsVisible=false, 800×600 bounds. A foreground WinEvent hook asserts the fixture and descendants never acquire foreground, controller/window hidden; final verified run reported no unrelated foreground changes/events.

NavigateToString only, actual source about:blank. The fixture accepts the one explicitly pending local data-HTML navigation raised by that API. Document CSP forbids network connections, all WebResourceRequested requests return 403, non-fixture navigations and popup windows denied, permissions denied, host objects and page messages disabled. Browser launched with background networking/component update/sync disabled, nonresolving host-resolver rule and loopback blocked proxy. The fixture initiated no external navigation or network content requests (0 intercepted external request/nav events). This is not a machine-level firewall or telemetry audit.

Real production execute_checked rejects actual about:blank. To execute exact current generated DOM scripts against synthetic local DOM, runtime-fixture.cpp ONLY lexically shadows location.href with an inert synthetic canonical ID via fixture_wrap. No route exception or bypass was added to adapter.cpp or transport.cpp. Never reuse fixture_wrap or local navigation exception in product code.

Passed actual COM ExecuteScript Promise/ticket slot begin, completion, consume once and replay rejection; typed status/card with visible real DOM controls, one choice click, one confirmed fixture text send, typed history. MutationObserver produced exact marker via CDP Runtime.consoleAPICalled. Main frame identified through Page.getFrameTree and Runtime.executionContextCreated default context mapping; accepted 2 top-frame inert markers, rejected 2 (extra-text spoof and exact marker emitted from separately verified local about:blank child context via fixture-only CDP Runtime.evaluate). The child evaluation exists only to generate a negative test, never a production execution channel. Same-source second NavigateToString caused generation invalidation, old slot missing, old stamp rejected. Two local navigations, no fixture foreground/visibility. No real account data, file upload, CapturePreview or microphone.

Also verified from relocatable source-only copy: three native C++ executable builds, both console-only native fixtures, exact equivalence of 14 generated scripts and Promise slot parity, 22 promoted Node tests (includes four original DOM fixture suites with native transport tests). Earlier isolated broader app adapters passed 40/40 current tests plus 2 parity tests. MSVC raw literals split into adjacent bounded tokens because of compiler literal limit; actual generated script bytes still exact after newline normalization.

## Build from already installed pinned local dependencies

Keep this directory at native/webview2 in the experimental repository. Do not copy SDK binaries or profiles. PowerShell 7, local Node 22+, MSVC VC tools 14.44.35207, Windows SDK 10.0.26100.0 with C++/WinRT and Evergreen WebView2 runtime. Pinned Microsoft WebView2 SDK archive 1.0.2903.40, SHA-256 EF128016DD1E51C59178C827ED5B8AA3322C57AFA8675D930F8109505542AD74, separately extracted locally. build.ps1 verifies pinned archive and actual extracted compiler/linker files. It does not download, install, or modify SDK.

Example from repository root (replace placeholders with existing local installed paths):

    pwsh -File native/webview2/build.ps1 -WebViewSdkDirectory <extracted-sdk> -WebViewSdkArchive <pinned-archive> -VCToolsDirectory <installed-msvc-tools> -WindowsSdkDirectory <installed-windows-kit>

Outputs a new dist/native-webview2-fixture-* directory (or explicitly specified fresh OutputDirectory). Builds three fixture executables; runs two native offline fixtures plus Node tests by default. To run the separate hidden synthetic actual runtime gate, add -RunHiddenRuntimeFixture. It uses Start-Process WindowStyle Hidden, a fresh fixture profile named runtime-fixture-profile-* beside that fixture executable (rejects any other path), redirects output to isolated files, and never opens a real account. No build artifacts/profile/log tracked. Source-only promotion manifest enumerates allowed files.

## Remaining real native product blockers

- Production WebView2 controller lifecycle, navigation/rebind/close and generation-stamped async callback integration, exact personal route/selection and existing account/browser permissions. Runtime fixture demonstrated the mechanics only, not a real signed-in host. Retain separate system WebView profile and manual sign-in; never copy cookies or use private endpoints. Browser security options stay deny by default.
- In production derive default context/main frame mapping from actual controller; if unavailable, no observer and sparse fallback polling. The fixture uses explicit CDP child evaluation only for the negative test, not a command bridge.
- Native actual selected-file CDP transfer, explicit approval/identity/path validation, exact pending marker and ready preview, no retry after unknown; real capture/pixel decode, voice/call/mic permission and local UI integration. Typed transport and offline state models in TRANSPORT.md do not establish end-to-end live functionality.
- Existing browser-side exact controls, no hidden transport and safe handoff remain authoritative. Do not enable remote HostObjects or WebMessage. Do not use Blood TLS/crypto for account transport.
- Native avatar/panels visual parity, physical focus/shortcut/microphone tests, verified real account consent, same connected workload resource measurement, stable install rollback. No RAM saving or feature completeness claim from this fixture.
