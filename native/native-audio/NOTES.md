# Native Blood audio worker + null-sink host (experimental stage)

Native Windows x64 capability only. This fixture does NOT use JS/Node for the actual host, playback services, microphone, output device, real chat or private data. Every test input is fixed DE/EN synthetic text or a deliberately invalid selector, and output is only OK/ERR plus aggregate checks in Blood. Python test runner launches hidden executable subprocesses; nothing is installed. No claim about audio quality, actual speaker output or speed benefit over prior implementation.

## Source and execution

- prototype/gate.blood: previous tested pure Blood audio gate. Native host calls its functions directly (not WASM/JS). Synchronous authorization high-water, generation, phase 1/2/3 ownership, duplicate and exact release. No external text/route/permission grant.
- prototype/main.blood: fixed synthetic CLI selectors D (Hedda DE), E (David EN), C (cancel), T (timeout), B (tiny output cap), X (wrong locale). Root validates exactly one byte; rejects everything else. Blood constructs DSR1 frame for two fixed local Desktop voices with previously verified System.Speech parity and same-account SAPI label+locale exact match. This fixture does not yet implement general trusted-host UI voice ranking; use existing exact preference/local verified provider selection (earlier controller) for future extension. D/E request rate0/volume100, explicit 22050 mono PCM profile. No arbitrary text, paths, command or provider passed from stdin or external content. Advance gate before render and before null sink, invalidate generation on cancel, finish only after adapter confirms no owned job. On success revalidate WAV format/length; compute exact synthetic peak/count (DE 20417/82878, EN 31203/69768); clear frame and output storage. Null sink has no physical output API.
- prototype/sapi_list.c: earlier read-only SAPI enumeration with bounded DSV1, no synthesis or device activation. The Blood fixture requires exact single matching local label/locale.
- worker/: exact earlier bounded SAPI memory-only worker source. Worker selects exact SAPI token and re-verifies token ID/rate/volume, explicit bounded COM IStream, plain UTF16; never uses speakers/mic.
- prototype/audio_job.c: narrow Win32 adapter, single-thread host-owned single worker, no arbitrary executable/args/path. Fixed sibling dotty-sapi-render.exe, bounded SHA-256 verification against generated compile-time digest, rejects reparse-point file, opens with read-only lock that denies write/delete across process creation. Not code signing, not defense against hostile install owner or redirected containing directory; production needs package authenticity, canonical resource path policy, existing helper guard. Minimal explicit SystemRoot/WINDIR environment. Hidden CREATE_NO_WINDOW, CREATE_SUSPENDED, explicit inherited handle allowlist (stdin, stdout, stderr NUL), no shell. Assign to new kill-on-close Job Object before resume. Frame <=1688 bytes fits bounded input pipe; stdout drained in bounded chunks to maxPCM+46, no pipe output exposed before complete validated RIFF and child exit code zero. Timeout/cancel terminate exact job; require process signaled + job ActiveProcesses zero before terminal release. A real Windows race was observed: process signaled before job accounting zero; final adapter waits until confirmed zero instead of false failure. A cancellation/assignment failure that cannot reap retains/quarantines ownership, does not claim release. No auto retries.
- build-fixture.ps1: source-only offline reproduction, verifies exact cached Blood 0.0.26 archive, extracts freshly, builds memory worker and generates worker_sha.h from actual helper bytes (not part of source archive), builds host with one compiler worker, runs tests. Do not copy stale generated binaries/header into source.
- fixture-test.py: 23 synthetic invocations incl actual fixed memory rendering, cancellation, timeout, bounds, wrong exact locale, invalid selectors, missing/altered sibling rejected before launch. Test itself opens no audio device.

## Narrow native adapter ABI and integration limits

start(frame, timeout_ms) -> 1 started, negative terminal failure or -4 quarantine. Request max profile/bytes bounded; caller must have gate current and advanced rendering. Worker verifies full frame. start never accepts another job while owned.
poll(output_buffer, wait_ms <=20) -> 0 pending, positive exact WAV size only once terminal success (validated RIFF), -1 failure, -2 cancel, -3 timeout, -4 not reaped/quarantined. Output buffer >= requested cap+46 bounded by 2MiB+46; no partial WAV on failure. Owner retained until actual direct process and job members gone. On -4 or argument misuse caller checks owned and may only retry drain/cancel, no replacement job or playback.
cancel() -> -2 only after confirmed cleanup; -4 not reaped/quarantined. owned() -> 1 while any active object retained. Single trusted native host thread; pure gate owns generation, adapter one session no external handles exposed. Do not release gate or close host session on cancel until ownership actually drained. Job Object proves direct worker and descendants, not external COM server processes. Future production must separately validate external/third-party engine locality and cleanup, preferably vet known local engines only. Does not authorize actual audio output.

Future physical sink separate narrow per-session interface: verified PCM descriptor, current explicit manual/auto read authorization, begin/output chunk/drain/cancel exact handle, no system volume changes, no device initialization before authorization. Windows WASAPI IAudioClient/IAudioRenderClient; macOS AVAudioEngine/AVAudioPlayerNode; Linux PipeWire stream. Existing PLATFORM-SERVICES and null-sink contract specify cancellation, consent, no duplicate, focus/route/session and actual device validation. Mac/Linux untested. No production playback replacement, no mic, no new settings. Full host must preserve Nano/official paths, longer text segmentation/voice selection and verified local provider behavior; this fixed synthetic stage cannot replace current local-speech service yet.

## Evidence (final isolated build on OliTower)

Blood pinned check/test/lint: 4/4 tests, 0 lint findings; native executable built. Final synthetic test invocation:
- D 3/3 expected count/peak, median 219.76ms.
- E 3/3 expected count/peak, median 218.70ms.
- C 3/3 exact job cancelled/reaped, no PCM, median 43.77ms.
- T 3/3 exact job timed out/reaped, no PCM, median 63.04ms.
- B 3/3 tiny cap rejected, no WAV, median 168.02ms.
- X 3/3 wrong locale rejected, no WAV, median 78.64ms.
- Invalid selectors 3/3; missing and single-byte-altered worker 2/2 rejected.
Medians include host startup, voice list, worker hash, child startup, rendering or failure, null sink and cleanup; not a controlled comparative speed or playback benchmark. Native stage reduces JS dependency in this fixture. No physical listening quality or actual playback/stop/device release test.

## Reproduce

Extract source-only archive in fresh isolated Windows x64 scratch. Required cached official Blood archive, Windows SDK/clang/linker, Python 3; installed local Microsoft Hedda Desktop de-DE and David Desktop en-US same account, no network/voice downloads. If missing, report unavailable. Run:
```powershell
.\build-fixture.ps1 -Archive 'C:\path\to\offline\blood-0.0.26-windows-x86_64.zip'
```
The build script verifies archive SHA, extracts compiler, runs one-worker check/test/lint/build and synthetic tests. No generated PCM, binary, compiler, DB/cache, logs, SHA header, real chat data or user settings in this ZIP. Never double-click or use fixture as actual playback host. Keep all test/build output under isolated scratch. No claim source script was independently run from newly extracted archive on another SDK; current pinned extracted compiler source build/tests were verified on this machine.
