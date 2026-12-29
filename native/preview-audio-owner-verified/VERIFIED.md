# Actual Preview 2.3.2 host-to-audio owner verified source

This isolated source checkpoint adds an optional `DOTTY_PREVIEW_AUDIO_OWNER` seam, **default off/null in production**. The dedicated `DOTTY_PREVIEW_AUDIO_FIXTURE` is fake-only and cannot be a production factory. Tested against the exact previously prepared 2.3.2 native host source, not a user account, existing profile, installed app or actual device. The actual PreviewHost, Coordinator and PanelState authoritative status path were used with a synthetic source, then a dedicated actor thread entered the same Blood 97-export runtime and composed real Host/Bridge policy with fake Windows/Nano/sink. No HWND, browser, profile, account, model, microphone or sound output.

## Result
Hidden fixture PASS first run exit0, 1995.8ms aggregate (includes intentional 850ms stream quiet periods, not playback performance). One genuine arrival notification, no stream/repaint duplicate, actual accepted status proof before authoritative arrival, active status cadence, navigation cancellation before new fake PCM, exact Blood runtime thread enter and leave after backend drain. No new audio factory enabled, no installed UI sound/voice/sample/read-live change.

## Reproduce
Use fresh isolated source copy of the exact 2.3.2 host inputs and the verified 97 runtime header/import/DLL. Apply the three patches only to expected source (or `prepare-owner-seam.py` + insert `hidden-audio-fixture.inc` before `hiddenPanelFixture`, exact stager tested). Stage new headers and `preview-audio-fixture.cpp`. Link with MSVC 14.44.35207 `/nologo /std:c++20 /EHsc /utf-8 /O1 /MD`, SDK10.0.26100.0, pinned WebView2 SDK1.0.2903.40. `cl <flags> preview-audio-fixture.cpp preview-visual-fixture.obj interaction.obj layered_transport.obj wic-codec.obj brain-root.obj /Fepreview-audio-fixture.exe /link windowsapp.lib ole32.lib runtimeobject.lib user32.lib shell32.lib advapi32.lib gdi32.lib bcrypt.lib dcomp.lib runtime-core.lib kernel32.lib ntdll.lib crypt32.lib windowscodecs.lib <verified WebView2LoaderStatic.lib>`. Existing root C4244/LNK4031 warnings only; link exit0. Hidden subprocess with CREATE_NO_WINDOW, no args, <=12s timeout. Existing verified object inputs are separate fixture dependencies, not shipped in source archive.

## Merge guidance
Rebase optional owner code on newer actual host; do not overwrite live 2.3.3/2.3.4 source. Audio accepted proof only from successful status/follow exact current named official source BEFORE render consumes arrival. Native observer signal only wakes poll, never grants proof. One authoritative animation/auto/sequence; no fake local controller when collapsed. Active audio requests working cadence only while pending, no idle extra polling. Thread hooks explicitly enter runtime on actor then destroy backend/worker/sink before leave. Own local vs official status separate. Native user-owned accepted typed settings transaction, independent audio revision (not avatar resize), physical per-control gestures, actual verified catalog, real WASAPI/Nano and official completion are still separate gates. `Binding` never constructed by default. Local voice sample actor integration verified separately.

## Exact input/output receipts
- `preview-main.cpp` base SHA256 `117c5a53e859e736f1e74f87e2307a2a79199ff29a0c8808f455ea4a4194cc21`
- `local-panel.cpp` base SHA256 `533b803bf386556e45ae303b34b830942f4ef0ad27b10cd20f898d4c9c7f425c`
- `preview-main-revision-fixture.cpp` base SHA256 `a9894ca37b998641602d0488626b172d24bc749bc700be0a1838c717ef1c1161`
- `reply-lifecycle.hpp` base SHA256 `8e97106189d0f5b17f7ebf08d2d2d9cf389d4308b4317b4259198bd88e8282d1`
- `runtime-core.h` SHA256 `327d5a83888b9c952ac1b415ebc9dc3fd0c0d4edce64ab1547640e3efba2a1c6`
- `runtime-core.lib` SHA256 `e3a58a7e0524e93a23f9cf61539a2168925c396e2814742cf3110da963d66b84`
- `runtime-core.dll` SHA256 `991c54fc234c9bd3626b1f6d6337607c44056044f5f63e53947f14737ebfa22f`
- `preview-visual-fixture.obj` SHA256 `751964f9012c36042f75584577f12f4012ae25baf4354091495d8c89335f489f`
- `interaction.obj` SHA256 `e1922eb4abb2900fd3b832774598d71220336aa5e5097e7c03cd8e5a33784e66`
- `layered_transport.obj` SHA256 `abab2e6bced7416af638dac4d24f4e345cb853be3c78f81035749694aa6c6b2d`
- `wic-codec.obj` SHA256 `aaf866e9ec50b56b981f22c8a639810bd375dd8bb0d44ff4c78a648ad117f74f`
- `brain-root.obj` SHA256 `d1b1dae34fa923158226908b9f6e9b866457745692494ca3307635c8c167d5de`
- `preview-audio-fixture.exe` SHA256 `2e90912169f4e79abc448b320bed971a8f6e38faa0ac42fc777b475a40843f85`
