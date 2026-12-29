# Exit Electron: native Dotty preview and production release gates

**Goal:** standalone native Windows host, using one pinned Blood runtime for application logic, native layered mascot/window/input and OS services. System-installed WebView2 may render official personal Dot and original expanded local HTML panels; no bundled Electron, Node, Chromium executable or app.asar at runtime. Electron may remain a test oracle for source visual parity; native distribution must not need it. Linux/macOS require separate OS adapters and actual testing.

## Current feature matrix (native preview 2 was rejected visually; Blood.16 rollback is temporary)

| Feature | Native evidence | Before production |
|---|---|---|
| Idle pixel mascot & scale/theme | exact static source atlas + direct native hidden layered DIB, shared runtime; 135% DE source PBGRA exact 164,706 tested pixels | real controlled visible preview with same anchor, scaling, no focus steal |
| Work/call/hover/hop | 24 exact sampled phase frames across two source runs, one tiny source AA variation; three exact pose hit maps | validated continuous runtime scheduler or exact system WebView fallback for every unsupported key; no duplicate pet |
| Native menu/drag/monitor | hidden typed hit-test and gesture owner/anchor tests | actual user interaction, monitor crossing, transparent click-through, tray/keyboard/focus and new reply hop |
| Original local chat, reply, history, choice | actual hidden original avatar with independent synthetic remote, exact owner/route/generation; image modal and sizing passed; hidden transparent composition controller passed; visible preview rejected | actual official personal Dot login and persistent profile, real message and choice parity without silent retries |
| Login/privacy | synthetic trusted route, same-origin frame denied; separate profiles and shared-process isolated profile exploration | explicit user sign-in in dedicated WebView2 profile; no copied cookies/credentials; clear setup status and real permission checks |
| Native idle/live lifecycle | owner-scoped singleton, lazy verified release, dormant ~3 MiB; dual WebView memory measured | live remote observer stays connected when local panel collapsed; measured actual reopened and closed states |
| Settings | exact 51-field typed snapshot, 4,180 direct C++/Blood comparisons and 51 private namespace/immutable generation checks; native popup controls support cosmetics | durable real settings and safe version migration; keep existing browser/pins separate |
| Local files & exports | pinned destination/parent/child identity, no overwrite, 63 direct ordered batch checks; exact native TXT/CSV/XLSX/PPTX; verified WIC/Lanczos image subset | real owner-thread picker, actual UI consent, approved file handle/ordered batch, safe actual outputs, native PDF stream exact five-page proof; complete codec/production output adapter |
| Coding | exact native patch preview, read-only project identity and authority; local/Work/coding controls present, unsupported disabled | approved native local edits/undo, independently verified no stale overwrite; official Work fallback only user-selected, no arbitrary execution |
| Audio / TTS | verified native memory SAPI worker + fake sink; compile-only WASAPI; pure duplicate/revoke gate | actual selected HD/system voice, start/stop/cancel, speaker output and native device permissions with user-approved test |
| Dictation / calls | native pure consent/dictation lifecycle; synthetic exact UI draft gate | real recognizer with one-time/persistent revocable mic permission, focus, stop/call handling, user hardware test |
| Local MCP / diagnostics | private authenticated synthetic host, exact JSON/ID and fixed harmless job fixture | actual launch/transport with trusted secret, redacted live state, approved fixed test runner, no arbitrary shell |
| Pins | DPAPI synthetic versioned store | explicit migration via old trusted store, no account/profile key handling; keep protected old data |
| Linux/macOS | source-only POSIX draft, portable pure core | native runtime builds, OS UI/storage/permissions/audio and actual visual test |

## Build and installation separation

1. Build verified unified native runtime and Windows host in ignored scratch. Use the original local HTML/CSS/JS/font assets and source-derived atlas, not screenshots of a user desktop.
2. Package an explicitly labelled **native preview** with system WebView2 prerequisite, separate preview data directory. Do not copy installed browser/profile settings or replace the active app merely because a fixture passed.
3. Run hidden fixture suite, no visible test windows. Offer user an explicit native preview test when a runnable host is ready. Ensure installation and restart are local and restore original app if verified startup fails.
4. Before claiming no Electron required, inspect archive: native exe/DLL, whitelisted local UI and source-derived assets only; no Electron/Node runtime, default_app.asar or Chromium executable. Actual native preview uses no Electron process.
5. Continue native module integration until complete or a measured technical/platform reason prevents it. Update living migration map, benchmarks, changelog and experimental GitHub branch at each verified checkpoint.
