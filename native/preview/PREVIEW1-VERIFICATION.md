# Dotty Native Preview 0.14.0-preview.1 — verified local artifact

Not the installed stable replacement. Standalone compiled native DottyNativePreview.exe with one 85-export Blood runtime DLL and source-generated visual assets; no Electron, Node executable, app.asar or bundled Chromium. System WebView2 and Windows Visual C++ runtime required.

- Portable archive: Dotty-native-preview-v0.14.0-preview.1-win-x64.zip
- SHA-256: 99ac22b23a387f80c6f9762aa398de92920de22b2844203e556af3a79d28829b. Bytes: 457,256.
- Host executable SHA-256: 2a219b6200683f4fd776cfeb772a0389e87c90dc4f04080084b21fca23578034, bytes: 761,344. Native core DLL bytes: 216,064. Native runtime artifact from pinned compiler, 41 unit tests and exact shared API/module checks.
- The exact packaged host was independently run in explicit hidden --fixture mode with separate test companion executables and fresh synthetic profiles: exit 0. Real original local state IPC, separate hidden official-shaped fixture, choice/send/history, cosmetics, bilingual controls, native synthetic picker/voice policy and bounded PNG image UI; source, generation, same-origin frame and stale request rejection; zero fixture foreground/visibility. Actual preview mode was then launched only on the user's explicit selection. Companions and fixture profiles are not shipped.
- Native preview runtime archive has exactly one EXE and one DLL, static system WebView2 loader, closed source asset whitelist and verified exact atlas manifest. PE import inspection: Windows system/CRT + runtime-core.dll; no Electron/Node binary.
- User visual acceptance FAILED: first launch still showed a provisorical plain Win32 login/setup window. This must not ship as stable. Next preview must immediately show original pixel avatar and compact original connect UI, before login; no giant setup fallback. Actual live login/sends and physical device/file/coding feature parity remain unverified.
