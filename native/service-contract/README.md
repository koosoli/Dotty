# Synthetic integrated native host local UI service contract

Status: 42 actual synthetic contract checks passed on Windows using the
previously verified native bound-output adapter and Blood settings validator
DLLs. **No production integration, actual UI/window, picker invocation,
browser/profile, user settings or real user files touched.** No new SDKs,
install, external network or Codex/Work. Source-only manifest:
- README.md
- service_contract.py
- settings-bridge.cjs
- test_service_contract.py
- run-tests.ps1

Copy only these files into a separate experimental native-host service test
module. Sources depend on existing native/settings/settings-frame.cjs and its
reference files (no duplicate). Build the existing atomic-io bound-output
adapter and settings probe in fresh ignored folders with their validated
run-tests.ps1 scripts. From this module:
    ./run-tests.ps1 -AtomicAdapter <verified-ignored-build/adapter.dll> -SettingsAdapter <verified-ignored-build/settingsprobe.dll> -SettingsSource <native/settings-source-folder> -BuildDirectory <new-ignored-build-folder>

Only use locally built verified adapters, not arbitrary DLL paths. Python
3.11 and Node.js required for synthetic host fixture. No compiled fixture or
generated outputs committed, and fresh build folder required. The picker
enabled DLL is never opened, loaded or invoked. Authentication/permissions
not tested against real app.

## Simplification

Previously separate custom/default Python host proofs duplicated preparation,
ticket validation and output commit. This fixture has one Fs thin private
binding plus one LocalService. One Selection root anchor and one Pending
snapshot; for custom workspace, anchor is workspace; for default, anchor is
trusted OS-known-folder fixture and Dotty child is optional. Shared same
fixed-child primitive probes outputs/workflows and pins existing handles; if
absent, strict exclusive creation after explicit approval only. ExitStack
owns every opened descriptor (including recheck descriptors and creation),
closes on cancel/expiry/revision/commit failure or completion. One pending
output bounds memory to 16 MiB; TTL 120 seconds, checked before each synthetic
operation. Production must add independent timer cleanup and close on window
destroy or native host exit; tests do not create timers.

Existing trusted JS settings normalization and WHATWG savedDot/shortcut
policy remain authoritative. Fixed settings-bridge invokes only those pure
reference functions from known source, no arbitrary code or selected source
execution. Exact 51-field typed frame/JSON correspondence checked by decode
roundtrip, actual native Blood validator then validates frame. In-memory
settings state deep-copied; observer cannot mutate protected state. Generic
form uses existing protected-field rules, preserving outputRoot, url,
brainText, x/y, panelSizes and non-escalating micApproved. Native root chooser
transition changes only outputRoot after exact canonical selected path and
full ID validation; reset uses trusted synthetic known-folder root, no mkdir
before output approval. Session change revokes remembered micApproval and
normalizes Dot URL. No native OS grant simulated or persisted.

Only a trusted local explicit event on the synthetic exact owner and caller
thread can prepare a picker or export; picker purpose fixed to workspace.
Opaque frozen in-memory picker token bound to thread/owner/generation,
single-use, TTL, and exact object identity. Picker result is metadata not a
permission; fake callback supplies synthetic fixture directory for actual
native canonical identity selection. Wrong owner, wrong thread, forged or
replayed token, expiry, cancellation and unsafe path are refused. No
GetCurrentThreadId/GetWindowThreadProcessId actual HWND checks in this Python
fixture; earlier native picker compile-only correction covers that source,
actual UI behavior unverified. Production uses real trusted native UI
dispatcher and exact HWND/thread, native gesture ticket, protected modal,
not exposed raw booleans/IDs/handles. Output approval blocked while another
picker token pending; synthetic overlapping prepare and chooser model a
revision race, not a real pair of simultaneous modal windows.

Session generation/revision increments on accepted settings update, root
selection/reset and official session change; pending output/picker canceled,
all held handles closed. Production should also bind active reply, selected
image/source ID, conversation and any vision/mic/context revocations; stale
approvals refused even with same URL. Root change validates candidate first,
then updates exact typed state and selected root atomically on trusted UI
thread; failed/canceled chooser leaves previous state unchanged.

Output Preview freezes nonce, generation, canonical workspace path, kind
and generated name, selected workspace/target identities, exact immutable
bytes + SHA-256 and length. Root and directory identities checked again
inside native bound commit; same held child used for actual no-overwrite
publication. Approval consumes exact ticket before any filesystem creation.
Existing-child pin, absent-at-preview strict create, no fallback on race
collision; require fresh preview. Return code 9 after actual native publication
is committed/destination uncertain: do not auto-repeat/delete. Test service
propagates distinct ambiguity error. Existing native output/workflow
allowlist and bounds preserved.

## Tests

42 checks: initial typed defaults and 51 fields, default preview read-only,
denial/replay, wrong owner/thread/picker purpose, forged/replayed picker,
output approval blocked during picker, exact root change and pending
invalidation, one outstanding output cap, observer-copy isolation, protected
fields/non-escalating microphone, regular prefs update, frozen payload and
forged output preview, wrong owner/thread output callback, exact native
publication, session generation and stale picker/output, unsafe junction
selection and canceled picker preserving state, existing output child pinned
against rename, absent workflow collision, fresh workflow approval, TTL,
same-path root substitution, default reset and default native publication,
closure revocation. Test root and all fixture "outside" sentinels confined to
new ignored build folder. New native Blood/atomic binaries not built here;
uses validated previous proof binaries; tests verify actual native operations
and actual typed native validation through FFI.

## Still gated

This is an executable specification, not production Python/Node IPC. Native
host should combine the state machine with picker and system event loop in
privileged process; one-shot consent closure must be unforgeable from
renderer/webview/MCP; no raw handle/export APIs exposed. Production must
prove actual OS-known-folder resolver, private ACL/permissions, actual
picker cancellation/focus/owner and modal sequencing, settings durable private
store with protected grant authority, native lifetime/concurrency and crash
recovery. No profile/credential migration, no actual settings writes or pin
migration. Source file selection and attachment/card/image export adapters
must bind exact validated source identities and current reply revision before
this output ticket. Batch recipes require bounded ordered immutable outputs
and a single shared pinned target created once after approval, with per-file
receipts and partial-success report (not independent tickets for an absent
target). In-place project write still disabled in native host.
