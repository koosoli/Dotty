# Native C++ settings normalization and immutable persistence proof

Source-only manifest:
- README.md
- native-settings.hpp
- settings-store.hpp
- settings-fixture.cpp
- persistence-fixture.cpp
- generate-oracle.cjs
- json-probe.cpp (optional synthetic parser behavior probe, not runtime)
- run-tests.ps1

No DLL/EXE/LIB/OBJ/generated headers, oracle JSON, fixture output, compiler
DB, logs or credentials. No actual user settings, file migration, encrypted
pin/official browser/profile access, real UI, installs or network. All tests
inside a new ignored synthetic folder.

## Reproduction / verified

Windows x64, MSVC 14.44.35207 + LLVM clang-cl, Windows SDK 10.0.26100.0
C++/WinRT Windows.Data.Json, direct verified unified native runtime-core
(Blood typed preferences number and DPS1 validator + pure service), verified
native bound-output C adapter and shared bound-batch/export headers.
Native settings code links windowsapp.lib and runtime-core.lib; persistence
uses BCrypt SHA shared native export helper and native adapter. No Node or
Python in runtime/preview implementation. Node is offline test oracle only;
Python simply launches fixture hidden. Command:

    ./run-tests.ps1 -Runtime <verified-runtime-core-build-folder> -ExportHeader <unified-native-export-service.hpp> -BatchHeader <bound-batch.hpp> -AtomicAdapter <verified-bound-atomic-adapter.dll> -SettingsReference <existing-native/settings-source-folder> -BuildDirectory <new-ignored-build-dir>

Use only locally built verified artifacts. -Vc and -SdkVersion if different.
BLOOD_JOBS=1, no install. Native test console hidden; no picker/window.

**4,180 native C++ WinRT normalization cases exactly match offline current
JavaScript reference DPS1 and JSON.stringify(prefs,null,2) bytes**, including
512 deterministic finite bit-pattern coordinate pair cases. Default/legacy
migration, rounding, nullable coordinates, enum/panel limits, exact UTF16
including lone surrogate escapes, trim whitespace, shortcut aliases and
numeric overflow/underflow; expected route supplied via trusted reference
oracle (not a claim of native WHATWG URL parity).
Native protected form merge, invalid/duplicate shortcut, non-escalating mic,
actual direct Blood revision cancels pending export, wrong owner refusal,
synthetic immutable generation exact read/write/no-overwrite collision,
corruption/schema rejection, explicit reopen pass build3. No real profile
migration or production private settings namespace. No resource/performance
claim.

## Native preview API (no Electron/Node/Python)

In privileged native host initialize C++/WinRT apartment on owned thread
appropriate to host, and enter unified Blood runtime, verify last trap code.
Release WinRT objects before uninit apartment (fixture explicitly scopes
oracle; uninitializing first can cause access violation). Header
native-settings.hpp:

- Snapshot represents exact current 51 fields as typed fixed arrays,
  25 bools, 7 bounded numbers, 9 enums, 7 optional panels, 2 nullable exact
  finite integral IEEE754 coordinates, 7 UTF16 strings. Existing Blood
  dotty_preference_number implements bounds/rounding; frame validates exact
  DPS1 with native settings_snapshot_valid. json_bytes serializes exact
  legacy field order and whitespace, escapes lone surrogate code units and
  uses ECMAScript decimal/exponent layout for finite integral coordinates.
- normalize(raw UTF16, legacy, trusted_route) uses Windows.Data.Json, with
  bounded lexical numeric compatibility shim outside quoted strings:
  WinRT rejects overflow accepted by JSON.parse; only valid out-of-range
  number tokens replaced with non-null wrong-type object (overflow) or
  signed zero (underflow) to preserve all cleaned fields' semantics. Invalid
  grammar remains parser-rejected. Max 262144 UTF16, nesting 64 (new
  conservative bound), DPS1 wire bounds and JSON byte max 256 KiB. Strict
  UTF8 conversion gate for bounded native file bytes; original Node
  Buffer.toString can replace malformed UTF8, whereas this proof rejects
  invalid bytes. Do not silently overwrite unsupported/oversized/malformed
  original legacy files. Actual migration requires explicit preview and
  rollback gate; not invoked in native preview.
- Existing legacy normalization: old missing/null language becomes de,
  old size100 only when language missing becomes75, chatTop nullish
  fallback old.top, malformed/null legacy parse defaults clean({}) English.
  Primitive/array without known properties uses old legacy fallback.
  Exact booleans/enums/UTF16 text limits/shortcut normalization. Native
  numeric parser tested against offline reference, not a bespoke parser.
- URL is **not** normalized from raw JSON. It is filled only from separately
  validated trusted route provided by native preview bridge selected_route
  (or default https://chatgpt.com/dots). Test oracle supplies reference
  sanitized URL externally to compare remaining snapshot exactly. Do not
  pretend WinRT URI equals WHATWG URL, read cookies/profile, infer route
  from disk, or auto-connect. Explicit native Connect and existing exact
  route/reserved-ID validation remain required.
- preview_safe(snapshot,validated_route,selected_root) explicitly clears
  raw micApproved value and substitutes trusted route + selected root
  metadata, default empty root. The persisted rememberMic preference is
  not a system grant; never derive microphone authority from disk/checksum/
  validated frame. Actual protected native grant bound to session/Dot/user,
  OS permission and revocation remains a separate service. Encrypted pins
  and official browser stores remain untouched.
- form_update(current,raw_form) native JSON merges current prefs and form,
  existing shortcut invalid/duplicate guards and normalizer; invalid JSON
  or wrong type refused. Preserves URL, outputRoot, brainText, x/y, panelSizes,
  micApproved cannot escalate (only retained && rememberMic). Startup is
  separate OS effect, not applied by this adapter. In-memory preview keeps
  normalized safe snapshot; actual host dispatch must use native settings
  revision/accepted local UI event to revoke pending export/picker/source
  tickets, then commit state. Root/route selection remains separately
  authorized canonical native picker/Connect state, never generic settings
  form. If save fails, preserve previous snapshot and report, no stale grant.

## Synthetic immutable generation service

settings-store.hpp uses verified actual bound native filesystem adapter and
unified Blood dotty_service_revise (trusted local owner/thread), before
publication and invalidates pending output. Exact normalized JSON bytes
bounded to 120000 for hex envelope, v1+seq+SHA256+payload with 256 KiB record
cap, immutable unique generated sequence filenames. No mutable latest file,
overwrite or automatic retry; monotonically increasing attempted sequence
per service instance after accepted settings revision. Existing output
directory pinned; absent strict FILE_CREATE only after authorized revision,
exact directory and full ID recheck; actual native bound no-overwrite write.
Return code0 success, code9 committed uncertain (never auto-retry/delete).
Wrong owner/raw mic bit or untrusted route/root snapshot refused before
creation. Read exact specified generation via held native directory safe
bounded regular single-link read, verify digest/sequence/schema; native
preview read revalidates exact 51 known fields before safe normalization.
Explicit reopen test; malformed or corrupted newest is refused, never grants
stale permissions or silently auto-overwrites. SHA256 integrity is not
authentication or authorization.

Actual synthetic test uses workflows and Dotty date/sequence JSON names
strictly as **test stand-in**, not real settings path and not intended for
production. Before real preview persistence, add dedicated fixed private
profile generation namespace, OS-known-root ownership/ACL and exclusive
writer policy, bounded generation selection/recovery and retention (no
untrusted enumeration, rollback or deletion), crash/disk-full/power-loss
metadata and platform parity. No actual legacy profile migration, encrypted
pin/browser authentication storage copying, or permission grant from disk.
A safe native preview can use native in-memory settings defaults and
validated form updates immediately; production private persistence remains
gated. Production should not include test oracle, Node, Python, or synthetic
workflow store.
