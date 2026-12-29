# Pure Blood audio lifecycle gate (native-host-v2 experiment)

This port is a pure, six-u64 state machine for the previously tested null-sink playback authorization and lifecycle. It intentionally does NOT port OS/device I/O, arbitrary text, voice enumeration, identity authentication, locale/ranking strings or physical output. Blood native host may call the pure functions directly; the Node/WASM harness is a differential verifier and candidate adapter, not production. No speed claim: this isolates security/ownership logic and reduces JS policy surface. No actual speaker/mic, user chat/profile, OS settings or installed app changes occurred.

## State and ABI

State storage six unsigned 64-bit words (48 bytes), initially all zero. [current generation, consumed route epoch +1, consumed reply sequence +1, last consumed gesture +1, active owner generation, phase]. Plus-one preserves -1 JS sentinel even for max safe integer. Generation is bounded to JS MAX_SAFE_INTEGER when crossing the reference ABI; on overflow fail closed, never wrap. Mode 0 auto, 1 manual. Host must validate context identity, current exact route/reply ID and sequence, selected/connected/ready, busy/call/demo/hint/quitting flags, valid text/settings/locale, trusted UI gesture token and auto stable-ready/opt-in before passing flags. No remote page or assistant content may supply these flags. Route epoch/settings revision/gesture counters must be monotonic and tied to the trusted host session, not a remote input.

admit(state, route, seq, gesture, mode, flags):
- flags bit0 validated exact/current context and request; bit1 auto opt-in/pending/ready timestamp; bit2 exact trusted one-use gesture.
- return 0 admitted, 1 stale, 2 not-authorized, 3 duplicate, 4 malformed; marks consumed high-water synchronously before async, even on failure. Manual trusted gesture can replay only on new gesture and consumes automatic reading for same reply. Denied/stale input changes no state.
- next() increments generation. It INVALIDATES old work but retains active ownership until exact finish; no false release.
- activate(ticket, fresh) needs newest nonzero generation, no active owner, fresh current host snapshot. Sets phase preparing/listing (1).
- current(ticket, guard) requires owner and generation equal, guard exactly 3 (current context & not aborted).
- advance(ticket, phase, guard) accepts 1->2(rendering), 2->3(sink) only, denies skip/repeat/stale. Host rechecks before every async boundary. Export wrappers take separate u32 guard bits and reject any non-1 values.
- finish(ticket) releases active only on matching exact owner after actual renderer/sink settles, even if superseded. No phantom free, no accidental release of new session. Cancel-resistant sink stays owned/blocked, no second play. Never claim actual device stop from pure state.

Existing reference audio-session-reference.cjs unchanged from prior 15-test checkpoint. port-reference.py deterministically produces audio-session-blood.cjs by replacing generation/mark/authorize/ownership checks and inserting phase gates, preserving existing async orchestration, exact voice ranking, bounded DSR1 frame, explicit local voice proof, context callback, zeroing, cancel/reap/drain/no auto replay. audio-gate.cjs loads isolated WASM; one state per instance (48-byte allocation; lifetime matches controller), no external imports. Gate native host can use pure main.blood functions without WASM. Existing selected local voice exact label/locale, rate 0/volume 100, explicit memory PCM profile remain unchanged. The earlier limitations still hold: no Nano/official replacement, unvalidated DE Auto routing unsupported, >512 text unsupported; no actual playback sink included.

## Evidence

- Pinned Blood native unit tests 3/3, check and lint 0 findings, wasm32 target built.
- Existing unchanged JS null-sink lifecycle suite 15/15 passed (including 2 synthetic actual bounded native SAPI render calls).
- Candidate Blood-backed lifecycle same 15/15 passed including both synthetic native memory outputs to null sink.
- 20,000 deterministic seeded direct gate differential transition events: exact return values and all six state words against JS model extracted from reference clauses + async ownership phase representation.
- 600 deterministic end-to-end decisions against unchanged controller: exact reasons, sink counts, renderer counts, selected voice labels, pending state with mixed route, reply, settings, busy, auto and manual/invalid tokens. Two additional controlled async traces: cancel during render and blocked prior sink ownership, exact matching.
- Synthetic unit tests only; no physical playback/mic/hook, no performance claim. Preserve current production platform paths and prior explicit physical-device acceptance gates.

## Offline reproducibility

Extract the source-only archive into new isolated scratch. Already-cached official Blood 0.0.26 x64 zip, installed Windows SDK/linker, Node 22+, Python 3 for port regeneration. On Windows from scratch root:

```powershell
$archive = 'C:\path\to\offline\blood-0.0.26-windows-x86_64.zip'
if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash.ToLowerInvariant() -ne '99ce754484151e748bb0a02d67c5e2889c25ba56f1b1a805a28bc4d96d3f3cbb') { throw 'Compiler hash mismatch' }
$root = (Get-Location).Path
Expand-Archive -LiteralPath $archive -DestinationPath (Join-Path $root 'compiler')
$compiler = Join-Path $root 'compiler\bin\blood.exe'
$db = Join-Path $root 'db'
$env:BLOOD_JOBS = '1'
Push-Location (Join-Path $root 'prototype')
try {
  foreach ($verb in @('check','test','lint')) {
    & $compiler --db $db $verb
    if ($LASTEXITCODE) { throw "$verb failed" }
  }
  & $compiler --db $db build dotty_audio_gate --target wasm32-unknown-unknown --emit cdylib --offline -o (Join-Path $root 'audio-gate.wasm')
  if ($LASTEXITCODE) { throw 'build failed' }
} finally { Pop-Location }
python port-reference.py
$env:DOTTY_GATE_IMPL='reference'; node --test audio-session.test.cjs
if ($LASTEXITCODE) { throw 'reference failed' }
$env:DOTTY_GATE_IMPL='blood'; node --test audio-session.test.cjs
if ($LASTEXITCODE) { throw 'Blood lifecycle failed' }
node --test audio-gate-differential.test.cjs
if ($LASTEXITCODE) { throw 'differential failed' }
```

Pure synthetic default suite 14 pass + 1 native-skipped. To run optional actual bounded native worker into null sink, build sibling agent-platform-sapi-bounded-a1 from its source archive per its README (same-account installed Hedda Desktop and David Desktop required), set DOTTY_NULL_REAL=1 and rerun both lifecycle suites. This never uses audio devices. Source archive excludes WASM, binaries, compiler, DB/cache, PCM, logs, benchmark results and personal data. Tests use synthetic text and opaque IDs only.
