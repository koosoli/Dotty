# Bounded SAPI memory-only render worker (native-host-v2 experiment)

This worker is not installed or called by current Dotty. The only invocation was fixed synthetic DE/EN text and malformed synthetic frame tests. No physical speaker/microphone/recognizer/real chat/device policy access. It does not expose a playback API. Native host must decide who may request synthesis; a worker cannot establish an external provider's locality or permission.

## DSR1 protocol, little endian

One frame on stdin followed by EOF, no argument text or shell. Max frame 1688 bytes.

| offset | field | constraint |
|---|---|---|
| 0 | magic four bytes | DSR1 |
| 4 | u16 label code units | 1..256 |
| 6 | u16 locale code units | 1..64, alphabet/digits/hyphen |
| 8 | u16 text code units | 1..512 |
| 10 | i16 rate | -10..10 |
| 12 | u16 volume | 0..100 |
| 14 | u16 explicit PCM profile | 1 = PCM mono 22050 Hz 16 bits, other unavailable |
| 16 | u32 max PCM bytes | even 2..2097152 |
| 20 | u32 reserved | 0 |
| 24 | UTF16LE label, locale, text | exact lengths, no trailing bytes, NUL or unpaired surrogate, control chars limited to text tab/CR/LF |

The native adapter validates bounds independently of JS encode. Exact case-sensitive label and locale must identify one token in SPCAT_VOICES. Abort on ambiguous or malformed enumeration; no fallback to another token. Recheck actual token ID and rate/volume after setting. Call SetOutput(memory stream,FALSE) before and after SetVoice; verify format, plain text SPF_IS_NOT_XML. Never request default output or mic. The COM stream uses a fixed, zeroed heap buffer of maxPCM, lock-protected position/size/write/seek, overflow poison flag, COM refcounts and secure zero upon release. It permits no growth above cap. Unsupported stream methods fail; unsupported engine should fail closed. Blood output storage is a bounded 2 MiB + 46 byte WAV buffer. Return only complete validated WAV after successful synchronous Speak and close, not chunks. ERR! or nonzero/process error has no usable audio.

The caller validates full WAV metadata/size and returns data only on successful process close. Cancellation/timeouts kill the exact hidden process, wait for close, return no data, never retry/replay. Parent must use verified immutable helper path/manifest and same-account guarded voice list/local-approved voice provider. Test wrapper has an optional test-only spawn callback, remove from production/public API. A separate device service is required for playback. No audio logs, no arbitrary device or paths. No own external network access; untrusted/third-party SAPI engine internals are not guaranteed safe/local merely because registered. Restrict production to known tested local engines; do not silently select arbitrary voice modules.

## Tests and measurements

Windows x64 SDK 10.0.26100.0; Blood 0.0.26 check and lint clean. 8/8 tests: default and rate/volume DE/EN, three output caps (2, 1024, 32768 bytes), 16 malformed frames, exact wrong label/locale/case, invalid UTF16/NUL/rate/volume, plain XML-looking text and supplementary Unicode, preabort, abort+timeout (tested PID gone, no PCM). Final cancel close 38.81 ms; timeout close 13.79 ms. This confirms direct worker cleanup, not external COM server cancellation or physical device stop.

Comparison with System.Speech SetOutputToWaveStream configured before SelectVoice, identical fixed local voice and synthetic phrase, alternating order, 3 paired repeats default / 2 varied. Actual final build:

| Profile | rate/volume | samples | peak | correlation | normalized RMSE | ref median ms | native median ms |
|---|---|---:|---:|---:|---:|---:|---:|
| Hedda DE | 0/100 | 82878 | 20417 | .9998014 | 1.969% | 459.26 | 114.17 |
| David EN | 0/100 | 69768 | 31203 | .9999567 | 0.925% | 553.31 | 149.50 |
| Hedda DE | -2/70 | 103196 | 8594 | .9998271 | 1.837% | 477.39 | 121.58 |
| David EN | +2/60 | 54796 | 9085 | .9998931 | 1.452% | 490.03 | 141.52 |

Same sample count/peak/RIFF format, each engine internally deterministic; sparse PCM differences (not bit-identical) remain the same as fixed fixture stage. Full memory generation including process overhead faster 71–75% on this machine; not a playback or perceptual quality benchmark. No claim Windows HD/OneCore/etc voices have parity or that arbitrary voice output matches this explicit 22050 profile. More voices and formats need offline validation; do not assume.

Production blockers/gates: use guarded executable integrity/build metadata as sapi-list helper, consent gating in trusted native host, local-only vetted provider selection, longer text segmentation that preserves existing semantics, bounded IPC with timeout and real Job Object/child cleanup evidence if external servers present; test malformed frame/stream with fuzzed synthetic input. Real output device integration and stop/quality test requires separate explicit authorization. Do not swap production System.Speech playback/dictation or mix with current Nano worker. Native synthesis only is currently a non-production capability candidate.
