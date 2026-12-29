# Generation-owned native TTS worker integration (experimental, no physical audio)

Source-only stage for native host, not installed or released. Actual bounded
Windows SAPI memory-only worker and existing guarded fixed sibling job adapter,
read-only SAPI enumeration and fake counting sink linked to verified experimental
90-export native runtime (the prior unified source artifact). No Electron or JS
host in actual fixture. The real WASAPI and real Windows Nano pack verifier
objects compile separately with /W4 /WX but are NEVER linked, loaded or run.
No physical device, microphone, recording, real user text, model downloads,
real model package checks, or OS/app/profile writes. Fake Nano uses synthetic
zero PCM 24 kHz, not real TTS quality or sound data.

## Host API

`tts-session.hpp` is a private C++20 actor-thread adapter, directly calling
existing unified Blood `dotty_gate_*`, `voice_*` and typed settings/catalog
helpers in previous `voice-host.hpp`. Not an IPC API, no external arbitrary
paths, commands, handles, grants or booleans. Host must verify exact owner,
current reply/route/settings revision, trusted manual gesture or ready auto
opt-in, busy/call/demo/hint/quitting flags and monotone clock. Admission consumes
exact high-water and retains one generation over **all** immutable segments.
Input segmentation must be from trusted original preprocessing; max 1,024
parts, each <=512 UTF16 units, total <=36,000, strict valid UTF16/no NUL or
unsupported controls, no silent truncation. Existing longer original single
System.Speech response may exceed this bound; native production needs exact
normalization/prosody and parity, so unsupported inputs remain gated, not
pretend fully supported. Window/route/settings change immediately invalidates
generation, exact worker/sink drain required before release. Actor has one
20-minute bounded session; real SAPI worker has separate 90s default limit and
2 MiB cap; fake Nano max 90s/2,880,044 bytes, fixed render-only mode.

`prepare` chooses same settings rank and selected exact locale from private
same-account proven `CatalogProof` only. Selected Windows voice held across
segments, checked against current proof/revision/expiry. Actual sample fixture
only permits two previously individually vetted offline local Desktop engines:
Microsoft Hedda Desktop de-DE and Microsoft David Desktop en-US. At test time
original System.Speech `listSystem()` read-only labels were exactly Hedda,
David, Zira in that order; actual native DSV1 catalog must match same order or
fixture exits unavailable. No claim arbitrary registered engines are local,
HD or safe. Other selected labels fail closed, not another silent fallback.
Future Windows adapter needs full same-account installed token and locality
parity, exact on-demand list verification and native TTS quality testing.

`memory-adapters.hpp` actual memory worker uses fixed DSR1 frame, rate0/volume100,
selected exact label/culture and plain bounded UTF16. Checked header, exact
complete WAV, 22,050Hz mono PCM16, guarded SHA-locked sibling binary, bounded
pipe/timeout, exact child/job owned/reaped before any sink. The existing worker
is memory-only; no speaker calls. No unknown error replay/cross-provider retry.
Nano is injected `NanoWorker` interface and `PinFactory` only. Six original
package digests in `voice-host.hpp`, original fixed `--render` argument,
owned/held package proof identity and length checked twice before start;
no real launcher here. The real `win-nano-pack.cpp` from prior checkpoint is
source included for integration compile proof only, never called. Keep model
verification and restricted, fixed render-only child/job launcher separately
gated. Explicit Nano never falls back to Windows. Auto German may fallback
only on missing/invalid package before invocation or known empty result **after
exact worker drain**; unknown result, partial, cancellation or malformed
success never retries. Once any segment audio was accepted, later failure is
reported PARTIAL, not unavailable or full success. Existing original Nano
renderer output format is 24kHz, 44-byte WAV mono PCM16; require complete,
validated bounded WAV before sink opens. This test generates zero-filled
synthetic WAV only, no actual Nano inference.

Sink ABI same as existing `dotty_sink_*`, supports fixed 22,050 and 24,000 Hz
profiles with their separate exact max frames. Modified fake and compile-only
real WASAPI source uses per-profile cap; no actual device/volume/mute touched.
Fake count queue accepts up to 16 frames at a time; offsets advance only by
accepted frames, drain exactly, then next immutable segment index advances
under same Blood generation. No repeat after partial acceptance; error/Stop or
Reset failure quarantines exact owner and prevents other jobs until released.
Zero buffers on finish. `Status::official_delegate` is one-use verified route
handoff only, not a local fallback. `official_closed` distinct from local
`complete`, not proof audible playback. On cancellation after claim, retain
owner/quarantine until exact official adapter acknowledges settlement. Actual
official UI control/call is not used. Need genuine official UI lifecycle proof.

## Evidence

Actual `fixture.exe` hidden with native selected DE/EN memory renderer:
- Same generation across two DE segments, exact 2×82,878 accepted/consumed fake
  frames; EN exact 69,768; no stale/repeated manual gesture.
- Actual memory worker immediate cancel/reap, 1ms timeout, tiny 2-byte cap;
  all no sink and no replay.
- Fake Nano 24k/1200 frames then actual SAPI fallback after known-empty later
  segment; known-empty **first** segment fallback also exact; unknown partial
  Nano result and explicit Nano missing pack no Windows fallback. Auto missing
  pack selects actual Windows. Prior complete segment followed by unknown
  failure = PARTIAL and no re-output.
- Fake sink Stop fault quarantine, no successor, exact retry cancel discards
  16 buffered frames. Stale revision while fake Nano child refuses cancel
  retains exact owner; release only after fake child actually reaped.
- Official one-use handoff, cancellation quarantined until matching settlement,
  distinct normal official_closed. Invalid rate/unauthorized fake opens denied.

Final rebuilt source including distinct normal official_closed case passed
3/3 end-to-end synthetic runs (median 1.354s aggregate fixture, not a
speech/physical performance benchmark). Earlier three-run checkpoint also
passed at median 0.988s; these are not controlled comparative timings.
`llvm-readobj --coff-imports fixture.exe` shows unified runtime, BCrypt, OLE32
(read-only voice enumeration), Kernel32 and CRT; **no WinMM, MMDevAPI,
WASAPI or Nano model library**. Actual worker only memory COM output. Actual
WASAPI and pinned Nano pack verifier AMD64 objects compiled /W4 /WX with local
SDK, excluded from fixture. No claims about real audible quality/stop/device
behavior. Full physical output integration and cross-platform adapters remain
unverified. Keep production fallback and current installed stable behavior.

## Build and reproduction

Extract source archive to fresh isolated scratch on Windows x64, local VS
Developer PowerShell (MSVC 14.44.35207), installed Windows SDK 10.0.26100.0,
LLVM clang-cl, Python 3 and cached official Blood 0.0.26 archive exact SHA256
`99ce754484151e748bb0a02d67c5e2889c25ba56f1b1a805a28bc4d96d3f3cbb`.
Use verified experimental unified runtime built from canonical native voice
policy source, with existing `voice_*`, `settings_snapshot_valid`,
`dotty_gate_*` exports. Supply trusted runtime DLL and import library SHA256,
not hashes computed from an unknown supplied artifact. Script uses fresh
verified compiler extraction, `BLOOD_JOBS=1`, checked/linted worker build,
creates fresh compile-time sibling SHA header from memory worker executable,
compiles fake and actual adapter objects separately, links only fake sink,
never links actual WASAPI or pack verifier. Hidden fixed synthetic test only.
```
.\build-fixture.ps1 -Archive <cached compiler archive> -RuntimeDirectory <verified experimental runtime directory> -RuntimeDllSha256 <trusted digest> -RuntimeLibSha256 <trusted digest>
```
Same-account installed reference list must match fixture's prior vetted order;
if not, report unavailable, do not auto-download/select another voice or
alter account. Source archive excludes binaries/objects, DB, compiler, model
files, generated SHA header, WAV/PCM, voice lists/logs, test outputs and profile
records. Existing original C adapter source reused unchanged; only fake and
compile-only WASAPI per-profile caps/source changes, unified host seam added.
