# Windows WASAPI sink adapter (compile-only, non-production)

This stage separates one narrow **real compile-only** sink from an entirely device-free fake implementation of the same interface. The WASAPI object was compiled with installed Windows SDK 10.0.26100.0 and local clang-cl /W4 /WX, AMD64; **never linked into any executable, never loaded, never executed, no real audio endpoint was initialized or queried**. Fake native Blood tests link only prototype/fake_sink.c. No audio playback/recording, microphone, real user text, system volume/mute changes, installed app or shared repo changes.

## Narrow ABI

audio_sink.h is identical for compile-only/ and prototype/. One owner, single dedicated trusted host thread; real COM owner thread is checked on write/end/poll/cancel. The real adapter receives trusted gate-approved opaque generation, not remote user/assistant-controlled input. The authorization integer is a local trusted proof marker, not a credential; never expose or accept from generic IPC/WebView. Caller uses current Blood audio lifecycle gate, verifies exact owner, current generation, state/phase=3 (playing), explicit manual trusted gesture or valid current opt-in auto request, no call/busy/quitting, current route and settings. Only then open. On context change/stop, invalidate generation and cancel exact sink. Do not mark gate finish until sink actually closes and owned()==0. Any quarantine/error with owned still nonzero blocks successor. No retry/replay after any accepted frames. Preserve existing System.Speech/Nano/official production paths until separate physical proof.

- open(owner:u64, authorization:u32, rate:u32, channels:u32, bits:u32) -> OPEN=1 or error. Reject owner zero, authorization not exactly 1, any prior owner, unsupported profile before any endpoint/COM calls. Only explicit bounded signed 16-bit mono 22050 Hz profile supported, matching prior verified memory worker. The real COM adapter initializes current default **render** endpoint eMultimedia only, shared mode with PCM auto-conversion/default SRC quality, fixed source WAVEFORMATEX, 100 ms buffer request; no input endpoint, default device edits, session/endpoint volume/mute manipulation, no exclusive mode. Unsupported device/format fails closed. No attempt to play during open; first accepted write starts audio. Device conversion and actual audio behavior unverified.
- write(owner, offset_frames, pcm_bytes) -> accepted frame count positive, 0 backpressure, ERROR=-1 or QUARANTINE=-2. Same exact owner/thread, sequential offset equals submitted frames, reject duplicate, wrong owner, odd/zero/oversize bytes and total max 2 MiB / 1,048,576 frames. Caller advances offset only by accepted count and submits remaining bytes, never repeats an accepted chunk. Adapter reads available padding and writes at most available engine buffer capacity. No unbounded queue or arbitrary buffer copy beyond input; one session. Full render/draft remains in host memory; clear when actual stream closes. No text/audio logging.
- end(owner) marks draining; no more writes. poll(owner) -> PENDING=0 until engine padding zero, then exact Stop+Reset and release COM resources, DRAINED=2 on success. Engine queue empty is not independently measured acoustic completion. If no frames submitted, close initialized stream without starting.
- cancel(owner) -> CANCELLED=3 only after exact Stop+Reset and release; flush queued samples, no replay. Failed Stop/Reset returns QUARANTINE and keeps exact owner + COM interfaces, no successor. Retrying exact cancellation can release after success; do not double-stop after successful Stop and failed Reset. Wrong owner/thread returns ERROR without modifying stream. Driver/endpoint loss and external effects not proven; caller may need user-visible unavailable state and explicit recovery. A broken or hung driver must not be masked as success. Host must bound polling/session deadline and stale event checks, cancel exact owner; COM calls may still be synchronous/blocking, so future physical implementation needs dedicated bounded worker and actual shutdown/timeout proof. No global process/audio stop, no user system volume/mute adjustments. Preserve original user mute state.

## Test evidence

Pinned Blood 0.0.26 check/test/lint: 8/8 native tests pass (3 pure gate + 5 fake sink), zero lint findings. Native fake fixture hidden returned OK:fake-sink. It uses no OS/audio includes in fake_sink.c and no real sink source in package.blood. Import inspection llvm-readobj on fake PE AMD64: KERNEL32 and C-runtime imports only (no OLE32, MMDevAPI, WinMM, SAPI, WASAPI device imports). The compile-only WASAPI object contains normal COM initialization/activation imports plus owner-thread check; real adapter is not linked or run.

Fake ring accepts at most 16 frames per write:
- unauthorized/invalid profile/zero owner open denied before fake open tally increments; exact trusted gate owner/phase open succeeds.
- 100 synthetic frames accepted and consumed exactly, partial writes and backpressure, duplicate offset/wrong owner rejected, no write after end, drain pending until last fake frame consumed, confirmed close with one Start/Stop/Reset.
- cancel after 4 frames consumed discards remaining 12, no further output, stale/wrong owner denied; pure generation invalidation and no successor before exact release.
- injected Stop failure and Reset failure independently quarantine old owner, reject new open/write/tick, retry exact cancel only when fault cleared; no double stop after reset failure.
- injected failure during drain-close does not report completion; exact retry release required. Synthetic buffer only, fake tick counters not physical performance or listening quality proof.

Native sink next gate: real speaker test explicitly authorized separately, test genuine output quality/rate, actual stop mid-utterance, release after error/device disconnect, default device/mute/volume unchanged, no focus stealing, no overlap/replay, bounded drain and driver timeout. No real endpoint test here; macOS/Linux sink contracts remain unimplemented, not claimed supported.

## Offline source-only reproduction

Extract into fresh isolated Windows x64 scratch, no installed app writes. Real adapter compile-only with local clang-cl and installed Windows SDK paths (set paths to local installation; no network):
```powershell
$root=(Get-Location).Path
$clang='C:\path\to\clang-cl.exe'
$sdk='C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0'
& $clang /nologo /c /W4 /WX /TC ('/I'+(Join-Path $sdk 'um')) ('/I'+(Join-Path $sdk 'shared')) ('/I'+(Join-Path $sdk 'ucrt')) ('/Fo'+(Join-Path $root 'compile-only/wasapi_sink.obj')) (Join-Path $root 'compile-only/wasapi_sink.c')
if($LASTEXITCODE){throw 'compile-only failed'}
```
**Do not link or execute this object.** Build fake package independently from cached verified Blood:
```powershell
$archive='C:\path\to\offline\blood-0.0.26-windows-x86_64.zip'
if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash.ToLowerInvariant() -ne '99ce754484151e748bb0a02d67c5e2889c25ba56f1b1a805a28bc4d96d3f3cbb') { throw 'Compiler hash mismatch' }
Expand-Archive -LiteralPath $archive -DestinationPath (Join-Path $root 'compiler')
$compiler=Join-Path $root 'compiler/bin/blood.exe'
$db=Join-Path $root 'db'
$env:BLOOD_JOBS='1'
Push-Location (Join-Path $root 'prototype')
try {
 foreach($verb in @('check','test','lint')){
   & $compiler --db $db $verb
   if($LASTEXITCODE){throw "$verb failed"}
 }
 & $compiler --db $db build dotty_sink_fixture.main --offline -o (Join-Path $root 'dotty-fake-sink.exe')
 if($LASTEXITCODE){throw 'fake fixture build failed'}
}finally{Pop-Location}
python -c "import subprocess; r=subprocess.run(['.\\dotty-fake-sink.exe'],capture_output=True,check=True,timeout=10,creationflags=subprocess.CREATE_NO_WINDOW); assert r.stdout==b'OK:fake-sink'; print(r.stdout)"
```
Optional `llvm-readobj --coff-imports dotty-fake-sink.exe` confirms no audio import libraries; real object symbols `llvm-readobj --symbols compile-only/wasapi_sink.obj`. No generated object, binaries, PCM, logs, compiler or DB included in source archive. Do not turn on real audio code in fixture.
