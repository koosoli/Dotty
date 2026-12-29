# Direct native voice host seam (source only, not a released provider)

## Integration

No changes to installed app or shared branches. Source `voice-policy-unified.blood`
replaces the standalone policy in the unified runtime, reusing the existing
canonical `dotty.speech_text_eligible` with Blood's dot-qualified namespace.
Copy it as `native/voice-policy/voice-policy.blood`; apply the accompanying
`runtime-prepare.patch` to `native/runtime-core/prepare.py` after reviewing the
current file (baseline 28d9aea). It adds only this source mapping and `voice_*`
export whitelist. The existing native settings, audio/mic, visual/card and
other modules remain unchanged. `voice-host.hpp` is a private C++20 adapter,
not an IPC API, no imports beyond unified runtime and portable C++ library.
The header declares stable native ABI; production must use verified native
runtime artifact, enter/leave Blood runtime on the owning thread, and keep
provider state in privileged host. Never expose raw plans/proof booleans,
handles, digest evidence or provider paths to WebView/remote assistant/MCP.

DPS1 snapshot validates with actual existing Blood settings validator before
reading exact `speechEngine`, language, auto/read button, and UTF16 preferred
voice (including JS lone-surrogate behavior). The snapshot must originate
from trusted settings owner and monotone revision. No settings storage writes.
DSV1 strict UTF8 decode (including BOM and supplementary characters), length,
ASCII locale, controls and full-frame validation mirrors existing list module.
CatalogProof is private host evidence from same-account authoritative native
and System.Speech comparison; exact ordered label+locale, bound settings
revision, 5min expiration. Existing runtime must compare/recheck current list
identity before use; mismatch or duplicate exact label/locale is unavailable
in this native seam, not arbitrary fallback. Keep legacy guarded enumeration
fallback until real native token identity and actual provider are proven.
No external voice/model or cloud route introduced.

The native audio gate owns generation, current exact route/reply, mode and
trusted gesture/opt-in flags. One admitted synthetic segment per job only;
never call this per text fragment in production (would consume duplicate
reply). Production multi-segment orchestration needs one owner across all
parts, exact text segmentation and existing long-reply bounds. This sample
supports up to 512 UTF16 units, no truncation. German eligible Auto/Nano
requires a Nano attempt first; missing/invalid package or known pre-output
failure permits Windows only in Auto. Explicit Nano never falls back to
Windows, English included. Explicit official delegates via existing exact
verified control once, not an actual general OpenAI endpoint. Windows voice
selection here is NOT Windows playback success, and no official click is
performed. UI should expose stored preference, report actual capability or
unavailable, never mark tests as voice playback success.

## Nano fixed render-only worker and package boundary

Original `app/neural.cjs` six filenames and SHA256 values are pinned exactly;
all six match original source, no new model or modified binary. `NanoRender`
contains fixed `--render` argument, 90s max timeout, text as UTF16 data only,
max 44+2*24000*60 bytes. No command-string construction or arbitrary path.
`prepare_nano` checks exact current audio generation and text eligibility,
leases private pinned package evidence, stores directory/file identity+size.
`claim_launch` checks exact revision/current generation, same text and pinned
identities, revalidates package, and consumes once. Adapter must NOT start a
physical player; use only the original hash-pinned renderer `--render` mode;
stdout complete mono PCM24k16 canonical 44-byte WAV and exact child exit.
Known codes 1..5 with zero bytes are established pre-output failure for that
exact audited `speech/player.cpp`. Unknown result/partial/timeout/malformed
success/cancellation do not replay/fallback. Require exact child/job reaped;
strict WAV memory check and gate transition to sink-ready are not actual
hardware output. Zero synthetic WAV used in tests; no actual speech generated.
`finish` only when exact real adapter/sink drain proof provided. Cancel invalidates
generation immediately and retains owner until actual settle. Host must securely
clear its payload/PCM buffers on completion and cancellation; this seam clears
owned text, but does not implement process pipes, secure wipe of worker memory
or sink. Prior fixed-job memory worker and sink adapters remain separate.

`win-nano-pack.cpp` is compile-only narrow Windows adapter (never linked/run).
Internal factory resolves OS LocalAppData known folder, then only fixed Dotty/
voices/nano-de-v1 directories and exact six known filenames. Opens read-only
non-inherited handles with no share-delete or share-write, no reparse traversal
at final components, canonical local-drive final-path checks, exact six entries,
rejects extra/missing/hard-linked or nonregular files, bounded regular file size
(<=64 MB), per-file volume/128-bit file ID, incremental CNG SHA256 and identity/
size recheck, retains opened directory/file handles. Revalidates before launch.
No profiles are inspected by tests, no real pack accessed. Compile only isn't
runtime proof: verify ACL/shared-directory behavior, loader image/dependency
search and exact pinned path from held handle, race policy (including all
ancestor reparse points, unexpected directory entries during execution), fixed
restricted subprocess environment and job ownership/timeout in isolated fake
pack test before considering real approved model. The adapter exposes no
launcher; existing original physical player and optional installed model pack
unchanged. Do not initialize any real audio endpoint or read original model in
native integration tests. Non-Windows adapter absent, capability unavailable.

## Reproduction

Use trusted Blood 0.0.26 archive SHA256
`99ce754484151e748bb0a02d67c5e2889c25ba56f1b1a805a28bc4d96d3f3cbb`,
`BLOOD_JOBS=1`. Apply integration source+patch in separate experimental checkout
or reproduce with current `native/runtime-core/prepare.py` to fresh ignored
`dist/native-runtime-core-*`, append unified source+whitelist in scratch.
Current pinned compiler commands from scratch/prototype:

```
blood --db <scratch>/db check
blood --db <scratch>/db test
blood --db <scratch>/db lint
blood --db <scratch>/db build dotty --emit cdylib --emit-header <scratch>/runtime-core.h --offline -o <scratch>/runtime-core.dll
```

Run the existing shared-core/verify.py with previously validated synthetic
oracle JSON, runtime-core/verify-extra.py with synthetic DPS1 frames and
source-derived avatar RGBA. If original avatar fixture unavailable, compare
to the previously verified runtime DLL's exact output and report limitation.
`python verify-policy.py <original-modular-app-dir> <runtime-core.dll>` runs
exact differential (actual original JS selectVoice, speech text reference,
mocked actual local-speech dispatch; no real subprocess voice or profile).
`node settings-fixtures.cjs <native-repo-root> <scratch>/settings.bin` builds
32 synthetic actual JS normalized settings frames. Use VS developer x64
prompt, MSVC 14.44.35207 Windows SDK 10.0.26100.0:

```
cl /nologo /std:c++20 /EHsc /utf-8 /W4 /WX /O1 /MD fixture.cpp <verified runtime-core.lib> /Fe:fixture.exe
cl /nologo /std:c++20 /EHsc /utf-8 /W4 /WX /O1 /MD /c win-nano-pack.cpp
```

Only first synthetic fixture linked; keep verified DLL in same scratch;
run fixture.exe with settings.bin hidden (Python CREATE_NO_WINDOW) from
that scratch. Second object compile only, never linked or run. Fixture
imports runtime-core and CRT only, no SAPI/WinMM/MMDevAPI/BCrypt pack verifier.

Observed 90 application exports / 223232B native DLL, 44/44 native unit tests,
check/lint clean; 1139 exact shared core calls, 3660 typed settings frames,
original source-derived avatar output byte-exact (SHA256
d882a272abc82986daeeca890fd2dfaa420e3733e9afc487b2ff7606e32f3ba0), existing hit/audio/mic/visual/card tests, 73536 selection,
65542 canonical Nano eligibility, 56 dispatch, 11 malformed checks all pass.
Direct C++ unified fixture 32 settings frames, strict catalog and pack,
known-empty fallback/expiry/generation/replay/cancel synthetic cases pass.
Compiler /W4 /WX actual Windows pack verifier object only. No runtime speed,
real provider availability, physical audio quality or device permission claim.
