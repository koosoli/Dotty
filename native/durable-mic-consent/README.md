# Native durable microphone consent storage (source-only synthetic)

This implements the privileged Store interface of native-mic-coordinator-a1,
not actual microphone capture, device activation, OS permission changes,
browser account access or legacy migration. No real user profile touched.

Copy only consent-root.c, durable-consent.hpp, consent-fixture.cpp,
run-tests.ps1 and README.md. Reuse earlier preview-app-root.c,
private-settings-static.hpp, canonical atomic/prefs/private-settings sources,
platform mic-coordinator.hpp/permission_policy.hpp and its adapter headers.
Never stage generated ciphertext, compiled DLL/EXE, fixtures/logs, runtime,
SDK, or user information.

## Separate static private namespace

Trusted privileged native host resolves exact OS LocalAppData ancestor, not a
model-selected path. The fixed new child DottyNativePreviewConsent is a
distinct ACL-protected namespace, separate from DottyNativePreview (WebView
profile/cookies/local panel) and DottyNativePreviewPreferences (appearance/
route hint). Neither other namespace is opened. Reuse existing private atomic
immutable journal primitive inside the new root's literal DottyPreviewSettings
child. The names PreviewSettings-<fixed hex sequence>.json are historical
low-level names; **their payloads here are authenticated binary DPAPI
ciphertext, not JSON or cosmetic preferences**. They never enter settings
normalizer or browser profile. Strict protected owner+LocalSystem ACL,
full directory/file identities and exact path, no reparse/hardlink,
exclusive writer lock, immutable same-handle staging/flush/no-replace
publication, bounded listing, no recursive deletion or arbitrary paths.
Any weak existing namespace or interrupted temporary file refuses access;
no automatic ACL repair, old-generation recovery or plaintext fallback.

Compile consent-root.c as the ONLY static adapter TU. It includes
preview-app-root.c -> private-settings.c -> adapter.c. Add include paths for
these canonical files, guard original adapter.c API macro, /DAPI= and same
CRT as host (/MD tested elsewhere). Link kernel32, ntdll, advapi32, crypt32,
bcrypt, windowsapp and existing unified runtime-core. No duplicate adapter
objects, separate helper DLL or direct renderer/MCP access. C++ caller
uses DurableStore(anchor,activation). The default PrivateApi constructor
argument is fixed direct static function pointers; injection is synthetic
failure-test only, not host-protocol accessible.

## Record authority and consent scope

Only exact ConsentKey purpose 1 (official personal Dot call) or purpose 2
(local dictation), trusted opaque principal/profile key, exact selected_id,
case-sensitive values and the platform's existing safe_key/id_ok validators.
Maximum 16 keys, schema1, canonical ordered unique binary records, exact
record sequence, no URL or route token, no actual credentials/account
identity extraction, no lease, owner, OS state, device identifier, transcript
or temporary grant persisted. No legacy micApproved/rememberMic boolean
authorises anything. A record means trusted host has explicitly approved
remembering that exact purpose/principal/profile/selected Dot, and is only
usable after independently verified current principal/selected route/profile,
native gesture, setting opt-in, current OS permission checks and existing
Blood microphone gates. The storage cannot activate the device.

Use Windows current-user CryptProtectData/CryptUnprotectData,
CRYPTPROTECT_UI_FORBIDDEN (no machine-scope flag), optional entropy fixed
application domain plus held full consent-root ID, strict bounds, magic/schema/
sequence and exact-key parsing; checksum/DPAPI authenticity validated before
any record interpreted. Only synthetic plaintext in process memory, wipe
temporary byte buffers, never log or externally transmit scope data.
This is per-user app-context authentication, not protection against arbitrary
malicious code with same Windows account/admin privileges. Whole namespace
rollback, deletion or DPAPI misuse by same privileged user is outside this
boundary. No claim cross-user verification beyond standard API.

## Crash and revocation semantics: dirty startup epoch

At startup open exclusive writer, read/authenticate greatest sequence only.
A prior clean snapshot is eligible to restore. A prior dirty snapshot denotes
interrupted session and *restore nothing* (request consent again). Before any
load can return even one eligible positive grant, atomically publish and
verify a **new dirty epoch**. Failure means store unavailable, no grant
returned. All successful save/erase operations publish authenticated dirty
snapshots with the exact current key set before returning successful, never
update prior record in place. Idempotent no-change operations still verify
latest exact sequence/identity/hash/root. If any active-session storage
operation fails, clear memory grants, mark fault, no clean seal; the already
published dirty epoch means restart cannot revive the previous remembered
grant, including failed revocation. No automatic retries. Invalid/missing
lookup is distinct from corrupted/faulted store: ReadConsent.ok false for
unavailable, true with empty value for genuinely absent scope.

close_clean(coordinator_drained) requires explicit trusted call after
all actual call/recognizer owners closed and coordinator has no fault.
Never invoke from destructor or crash handler. Verify active state,
retention and latest exact identity/hash, then publish clean snapshot of
the exact current key set. After that commit point, state is closed.
If process dies before clean commit, next startup sees dirty and grants
are discarded. If a valid clean seal actually commits but acknowledgement
is interrupted, it contains only the exact already-drained post-revocation
state, not older grants. The prior atomic adapter verifies file flush and
same-handle publication but full power-loss directory metadata durability
and rollback-resistant OS counter were not established: no absolute claim
against sudden disk/controller failure, filesystem rollback or malicious
same-user deletion of dirty marker. At a failed startup before dirty marker
can be written, no consent was exposed and no successful revoke may be
reported; cannot guarantee a durable tombstone when the storage is
unwritable. Host must keep microphones disabled and surface unavailable, not
pretend revoke succeeded. During an active healthy epoch failed revocation
is covered by the pre-existing committed dirty marker.

Internal journal retention authenticates current/oldest record, prunes only
exact oldest identity after successful dirty append, keeps at least latest
three records; before clean seal maintain again. Older ciphertext is never
restored and no user content is deleted. This fixed housekeeping of internal
consent epochs differs from user preferences history. Unknown/corrupt record
or retention failure faults the store rather than bypassing safety.
Bounded history normally has three active/four closed generations.

## Host API

- DurableStore(anchor,activation) creates/opens private state only when local
  host activated. Health inactive/active/blocked/fault/closed; healthy()
  checks current exact durable marker and can revoke on storage mismatch.
  crash_recovered() indicates prior dirty epoch, not automatic grant.
- Derives existing dotty_mic_host::Store with load / save / erase exact ABI.
  All calls owner UI thread by construction; wrong thread refuses.
  No additional public command or arbitrary-key direct IPC.
- close_clean(drained=true) only after trusted coordinator actual drained
  AND !Coordinator.faulted(), before store destruction. A route or account
  change must first explicitly erase old scoped records through coordinator
  and drain owned resources; new verified principal/route is independent.
- Standard destructor only clears in-memory metadata; never writes clean
  marker. Abrupt process exit intentionally remains dirty.

## Reproduce

    ./run-tests.ps1 -Native <canonical native dir> -Runtime <compiled current runtime-core> -StaticHeader <private-settings-static.hpp> -AppRootSource <preview-app-root.c> -MicSource <native-mic-coordinator-a1> -BuildDirectory <new-ignored-dist>

Pinned Blood runtime and local SDK/clang-cl, C+C++ source-only, Python hidden
fixture launcher, BLOOD_JOBS=1, no actual device/OS permission API calls or
visible UI. Synthetic fixture uses only distinct test roots, mock keys and
DPAPI blobs; actual abrupt process exit is the same known harmless fixture
with fixed mode. No project/user profiles/settings touched.

## Actual evidence

Build1 passed 89 assertions on the current canonical native runtime, including
exact independent purpose/principal/profile/selected Dot matching, invalid
schema and reserved IDs, wrong thread, single writer, approval opt-in and
explicit erase, clean close/reopen persistence, dirty epoch no restore,
12 repeated save/erase cycles without journal exhaustion, randomized
authenticated DPAPI ciphertext, wrong root/sequence/tamper rejection, bounded
unique records, exact malformed-frame rejection, old boolean JSON rejected
without repair, injected failed revoke fault and no resurrection, startup
write failure unavailable, live app-root ACL downgrade refusal, record-cap
fault and recovery. Independently three hidden fixture processes created a
clean remembered record, opened/marked dirty and used actual ExitProcess
without destructor/clean close, then reopened; no remembered grant restored.
No actual microphone/OS permission API, user profile, browser data or
visible UI was used. Source-only, not production integrated.
