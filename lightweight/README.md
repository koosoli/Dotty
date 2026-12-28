# Dotty Blood for Windows — experimental branch

The stable application remains separate. The native window, mascot rendering, settings and chat interaction are written in Blood 0.0.25 using ui.app. The typed reducer in ../native/model owns panel, draft, unread, timeout and polling policy. windows.cpp exposes the WinRT voice catalog and player, a per-user microphone preference and an Evergreen WebView2 controller over a C ABI. Node only generates the official-page scripts at build time. The native client does not run Electron or Node.

## Build and test

Use PowerShell 7 on x64 Windows with Git, Node, LLVM clang-cl, MSVC C++ tools, a Windows SDK including C++/WinRT, and the official Blood 0.0.25 compiler. Install the Microsoft Visual C++ runtime and Evergreen WebView2 runtime. From the repository root run

```powershell
./lightweight/build.ps1 -Blood (Get-Command blood.exe).Source
python lightweight/smoke.py
$env:BLOOD_DB = "$PWD/toolchain/dotty-db"
Push-Location toolchain/blood-src
blood test dotty_native_model
blood test dottylite
Pop-Location
./dist/DottyBlood.exe
```

The build uses an isolated pinned Blood source workspace for the experimental Windows toolkit. Reserve toolchain/blood-src/apps/dottylite and apps/dotty_native_model for build copies. Keep DottyWindows.dll beside DottyBlood.exe. When distributing a future build, include applicable upstream notices and WebView2 SDK license and notice files. No profile belongs in a package.

## Testing the preview

* Choose Chat and Dot öffnen. If prompted, sign in manually in the separate WebView2 profile under %LOCALAPPDATA%\DottyBlood\WebView2. Navigate to the personal Dot and choose Dot verbinden in the mascot window. The native profile remembers the verified identifier and route form. Startup rechecks the official thread before permitting actions. Dot trennen forgets the selection. Log out separately in the official ChatGPT menu. Expired sessions can require sign-in. No authentication data is imported.
* The bridge reuses the stable public DOM validators, checks the personal route, refuses ambiguous editors and waits for the matching user message before clearing an unchanged draft. An uncertain send needs manual inspection. There is no automatic retry. No host object or web message channel is enabled.
* Optionen shows a voice name. Click to cycle installed Windows voices. The speech language switch selects German or English. Automatic selection prefers the chosen language, then English, with HD, Natural and Neural label hints within each group. No hidden or cloud voices are installed. Windows synthesis is explicit. OpenAI mode requires an exact visible Read aloud or Vorlesen control on the current assistant row. No call is substituted.
* Left-click the notification icon for chat. Right-click for Chat, Dot öffnen or Optionen. In settings, cycle between disabled and Ctrl+Alt+Shift with D/V or J/K for chat and the official window. No shortcut starts a call. Occupied combinations are reported.
* Datei im Dot returns to the bound page for manual file selection and submission. Dotty clicks only an unambiguous attachment button beside a unique editor on the bound official route. If the page blocks the picker, select the file in the official composer yourself. The mini composer never sends an unverified web attachment. Diktieren requests Windows voice typing via Win+H only after a foreground process and UI Automation edit-focus check. If the check fails, use Win+H manually. Close voice typing in Windows before confirming Diktat geschlossen. The microphone setting below applies only to WebView2.
* Microphone approval is initially off. The toggle records permission only for the official ChatGPT microphone under HKCU\Software\DottyBlood. Anruf vorbereiten arms a 15-second window for one user-initiated microphone request on the bound page. Start the actual call in the official UI. Other origins and permission kinds are denied. WebView2 permission persistence is disabled per request. Windows privacy settings still apply. Revoking closes the WebView2 controller and requires reopening the chat. Finish calls and save any web draft first.
* The offline smoke test creates a temporary adapter using a reserved .invalid host with local HTML and a disposable registry key. It never opens the live chat, captures audio or speaks.

The pinned SDK can report a separate refusal for ui.app.guide.main when the app depends on ui.app. See pkg/ui/app/guide_tests.blood. Inspect the picked and executed test counts separately from this upstream capability conflict.

## Release gates

A working local fixture does not establish live chat compatibility. Verify sign-in, exact personal routing, real send confirmation, replies, permission prompts and denial, TTS playback, and call lifecycle with user consent before shipping. The native preview still lacks complete settings migration and persistence, inline attachments, screenshot, full localization, Brain/Coding panels and overlay parity. Windows remembers voice identity, speech mode and shortcut preset for this preview. Long history is bounded. Performance before opening WebView2 excludes browser processes. Do not replace a stable installation with this development build.
