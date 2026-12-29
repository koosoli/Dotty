# Combined native microphone lifecycle (experimental, device-free fixture)

Direct C++20 private host coordinator linked to verified unified native Blood
mic/settings ABI, with fake recognizer from prior synthetic SAPI dictation
fixture. Actual named-profile WebView2 permission source and native SAPI
recognizer are compile-only /W4 /WX AMD64 objects: **never linked into fixture,
never loaded or executed, no real microphone, permission prompt, account,
profile, UI or model access.** No production enablement, source-only checkpoint.

## Canonical integration

Apply `shared-call-policy.patch` to existing `native/webview2/permission_policy.hpp`
and `webview_permission.cpp` after review. The permission event adapter now
shares the exact `Coordinator::call_policy()` instance (shared_ptr) through
`bind_verified_route(Binding, shared_ptr<Policy>)`; no second copy of policy,
owner, remembered grants or independent persistence hook. Actual named
DottyOfficial normal profile and separate named InPrivate DottyLocalPreview
remain unchanged. Existing public `attach_preview_default_deny` still supplies
false for trial enablement. Do not expose public enable flag or use actual
browser login/call/mic until explicit separate interactive trial and exact
physical closure proof. Existing source/child frame/permission audit/default
deny/nonpersist/deferral/STA/screen block guards remain in adapter. Old `Hooks`
persist member is not a second authority in combined route binding; combined
store owns actual persistence. Host snapshot must be actual trusted current
WebView identity source/route/frame coverage/principal/profile/OS status.

Copy `mic-coordinator.hpp`, `fixture.cpp`, `settings-fixtures.cjs`,
`fixture-test.py`, `build-fixture.ps1`, `prepare.py`, this NOTES and the four
`adapters/*` sources into `native/mic-coordinator/`. Existing canonical
permission files are patched, not duplicated. `prepare.py` stages canonical
source and SHA manifest into a fresh ignored dist/native-mic-coordinator-*
scratch, no shared changes by stager. Fixture links actual unified library;
no new Blood ABI exports. If actual current runtime has 92 exports, preserve
existing mic/settings ABI and run independently, not assume verified artifact
from another source. Tested against previous 90-export synthetic runtime.

## Consent, settings and persistent scope

Actual DPS1 typed settings validated through existing `settings_snapshot_valid`;
`rememberMic` controls whether explicit app consent may persist, language
selects German/English exact installed recognizer (no cross-language silent
fallback). Visibility flags preserved as UI preference, not security authority.
The legacy `micApproved` boolean is intentionally NOT proof of prior native
consent, because no exact authenticated native scope record exists for it.
Existing setting alone never grants access; normal app prompt explicitly
accepts one-time or remembered access when preference permits; setting off
cannot save remembered grant. A setting toggle is not a browser/OS permission.
No automatic OS prompt response or privacy-setting edits.

One purpose=1 official call key and distinct purpose=2 local dictation key,
each bound exact opaque verified principal, app-owned profile identity and
selected personal Dot ID. No inheritance across call/local dictation, profile,
principal or selected Dot. Store is private virtual `load/save/erase` interface,
**memory-only fake** here; production must implement protected authenticated
atomic persisted records with durable revoke/tombstone semantics, private ACL,
crash recovery and fail-closed startup after storage faults. A failed save or
revoke blocks new use in current host, but synthetic memory fixture does not
establish durable fault recovery across a real crash. Never accept raw general
settings JSON, browser state, account cookies, assistant output or renderer
boolean as consent. Physical OS permission remains independent. Fresh host
same exact key can reuse stored approved grant without app prompt; setting off,
route/account change durably erases both and invalidates exact owners before
reuse. Unknown/malformed store evidence fails closed. Settings revision change
cancels actual in-flight work, not silently insert stale result. If prior
record erase fails, do NOT proceed with new session until protected store
recovery. Change selected route via new Coordinator only after old host
`invalidate_route` and `drained`, no duplicate active instance.

## Combined user-facing lifecycle

- Call uses shared exact official `Policy` and existing dedicated named-profile
  guard. Actual local desktop gesture arms lease; app deferral from exact top
  frame requests only microphone (no camera/screen). Remembered same scope
  avoids repeated app prompt; duplicate request/parallel deferral denied.
  One-time grant does not silently persist or reuse repeat permission.
  `poll_call` rechecks context/OS/lease; exact stale/expired/revoked route
  queues adapter close once, actual host must complete pending default-deny
  deferral and stop exact track/call/controller, then verify exact owner closed.
  Do NOT confuse a WebView ALLOW or private Policy state with OS capture or
  actual call started/stopped. Browser/OS prompts remain authoritative.
- Dictation only on trusted visible local mini-chat/reply input and fresh
  verified gesture, exact focus/composer/settings revision, no busy/call/send/
  quitting, vetted installed offline recognizer exact language. Mutually
  exclusive with call (including pending permission/stop quarantine). Both
  use pure Blood gate separate state, no cross-purpose authorization.
- ARM after explicit app consent or exact remembered grant, fake/real adapter
  prepares grammar only, never input. WAIT_OS emitted once per lease; host may
  request normal system permission once, cannot keep prompting or auto-approve.
  START only with actual OS granted, trusted exact scope/focus and lease.
  Adapter listening and final result event bounded strict UTF16 <=8000 units,
  host holds result without draft while input remains owned. HOLD means no
  insertion yet. On actual successful CLOSED, sample real composer/focus/context
  again; require exact unchanged original text and revision, insert at original
  caret with original JS adjacent-whitespace space behavior, preserve prefix/
  suffix, cap resulting draft 8000 units. Atomic `replace_exact` must recheck
  local input and original text at write. Draft only; no Send API, no remote
  script or automatic submit. Temporary text cleared where feasible. Focus loss,
  local composition changed, route, timeout, invalid text, OS denial, stop or
  recognizer failure discard pending final result. Failed physical close
  invalidates draft immediately, quarantines owner and blocks successor/call
  until exact drain; no new capture or fake claim of closed. Worker must be on
  dedicated owning thread with correct COM apartment; actual physical stop/
  device reliability and timeout still unverified.
- UI can remain bare bones (mic glyph and actionable unavailable error). No
  technical Windows internal status strings required. Explicit consent UX and
  real OS/account testing remain separate verified release gates.

## Verification

Final synthetic linked host 3/3 hidden runs (median 24.03ms whole fake fixture,
not actual latency). Uses actual original JS settings encoder/cleaner to make
8 typed DPS1 frames including legacy micApproved cases. Checks:
- Call remembered save, same-scope reuse no repeat, child denied, duplicate
  prompt ignored, one-time grant no persistence/reuse, exact close only,
  expiry and OS-denied active stop. Shared policy blocks call during active
  dictation and vice versa, including close quarantine.
- Separate dict app consent; repeated app prompt denied; one WAIT_OS intent,
  no fake start until OS granted; real adapter contract fake final text trimmed;
  HOLD original unchanged; exact closed inserts at caret preserving prefix/
  suffix; no submit/send interface; composer edit, focus loss, denied OS,
  wrong-language recognizer and route invalidation during HOLD discard result.
- Remembered same-scope fresh host loads two distinct records; another Dot
  cannot reuse; settings off removes records and future re-enable still asks;
  save and erase faults fail closed, exact call close/quarantine retained;
  failed recognizer close discards transcript and blocks new owner until retry.
- Actual SAPI recognizer and named-profile permission adapter source compile
  with pinned SDK and /W4 /WX only. `llvm-readobj --coff-imports fixture.exe`
  unified runtime + CRT/Kernel32 only; no WebView/SAPI/COM/device imports.
  No actual physical device, real profile/account or prompt tested. No new
  voice/dictation availability or performance claim.

## Reproduction

Use local x64 VS Developer PowerShell (MSVC 14.44.35207, installed Windows SDK
10.0.26100.0 WRL headers), LLVM clang-cl, Node/Python and verified experimental
unified runtime from pinned Blood 0.0.26. Current source stage uses verified
WebView SDK archive 1.0.2903.40 SHA256
`EF128016DD1E51C59178C827ED5B8AA3322C57AFA8675D930F8109505542AD74`.
First stage canonical files into new ignored scratch with `prepare.py` then:
```
.\build-fixture.ps1 -NativeRoot <native checkout> -RuntimeDirectory <verified runtime artifact> -RuntimeDllSha256 <trusted digest> -RuntimeLibSha256 <trusted digest> -WebViewSdkArchive <cached pinned archive>
```
This compiles actual WebView/SAPI objects only, never links them; links fake
recognizer only against actual unified Blood gate, builds 8 synthetic settings
frames from original settings source and runs 3 hidden fixtures. No generated
SDK, DLL, object, settings binary, data, real account or actual transcript in
source-only archive. Canonical existing permission source patch reviewed before
applying; no production enablement. Native protected storage, actual hardware
recognition and WebView track release still separate gates.
