# Bound ordered batch publication: native host synthetic proof

Source-only manifest:
- README.md
- bound-batch.hpp
- batch-fixture.cpp
- run-tests.ps1

No DLL/EXE/LIB/OBJ/generated headers, fixture outputs, SDKs, logs or keys
included. No real user folders, installed app, UI, picker/browser, profile,
personal data, external network or Codex/Work. All test files were created
only inside a fresh ignored synthetic directory.

## Verified dependencies and reproduction

Requires local verified unified native runtime-core (generated header/DLL/LIB,
single Blood state runtime), unified native-export-service.hpp (existing shared
Batch/manifest/hash, no codec duplication), and actual standalone bound
atomic adapter.dll (from verified native/atomic-io build). Only load known
locally built verified artifact, never arbitrary untrusted paths. Source-only
test runner takes those exact local paths.

Windows x64, LLVM clang-cl, MSVC 14.44.35207 C++20, Windows SDK 10.0.26100.0,
Python for launching fixture hidden only:
    ./run-tests.ps1 -Runtime <verified-runtime-core-build-folder> -ExportHeader <unified-native-export-service.hpp> -AtomicAdapter <verified-bound-atomic-adapter.dll> -BuildDirectory <new-ignored-build-dir>

Optional -Vc and -SdkVersion when toolchain locations differ. BLOOD_JOBS=1,
no new compiler-runtime build, same verified direct Blood service API linked
from runtime-core.lib. C++ fixture loads only the fixed local standalone C
adapter beside executable; no second Blood DLL, no real UI, no Python API or
runtime bridge. Native batch view is C++.

**63 actual synthetic checks passed** using unified runtime-core, native
export header and Windows bound atomic adapter; final reproducible run
agent-docs-bound-batch-build3. Tests verify actual output bytes and preserved
files in synthetic fixture roots, not merely mocked filesystem. The uncertain
postcommit status test is deliberately simulated by wrapper returning native
code9 **after a real successful item publication**; this tests host receipt
reconciliation, not a claim that real namespace race induced code9. The
post-grant child race is deterministic injection immediately before actual
native strict create; actual native refusal is verified.

## Contract

Publisher owns trusted native UI owner/thread context, pure Blood service
state, selected canonical path/full root ID, and a single private pending
batch. Context generation starts 1 and advances exactly once per revise/reset;
must match actual Blood state. Actual native UI still checks exact HWND and
trusted local gesture, not only caller-provided identity. Constructor accepts
only trusted canonical root (custom or known-folder default), opens via OS
adapter and records full identity. Every prepare reopens and compares it.
At prepare, pin existing default Dotty child and exact outputs/workflows
child; missing marked absent with zero ID. No directory creation. Actual
native picker metadata/selection remains a separate validated host action.

Batch uses existing native export service structures and bounds: 1..4 ordered
outputs, 1..16 MiB aggregate, allowed per-kind format, exact generated unique
ASCII output names, immutable frozen bytes. Digest evidence is existing
shared ordered manifest binding (including per-item filename/format/length/
SHA-256, source hashes and context) plus domain-separated exact canonical
UTF16 root/workspace path + mode + trusted metadata digest. No opaque
manifest alone is authority. Call prepare(Batch,now_ms,nonce_a,nonce_b);
host supplies secure unique nonce. It copies/moves owned bytes and directory
RAII into pending private host record; returned token is not an IPC grant.
Call review(Context,Token) from actual trusted native UI before accepted
approval; returns independent ordered manifest summary: exact destination
directory path, token, manifest hash, item names/byte lengths/digests.
Display exact filename/path/format and source/reply/recipe context in protected
native dialog; content preview stays with validated export adapter. Approval
without trusted review is consumed/refused. Host timer/tick expires tickets;
never show review as authorization from remote renderer or background event.

approve(Context,Token,accepted,current_sources,current_metadata,now_ms)
recomputes actual directory evidence by fresh native probe, comparing full
root/workspace/target identities and absent/present state. Current source/
manifest revision must come from trusted validated source/reply, not simply
repeat old modal. Calls native Blood once: exact token, generation, owner,
thread, expiry and frozen digest/length. Status1 consumes privilege, then
moves private batch out of pending before any file operation. Any other
status no publication; cancellation/expiry/evidence mismatch revokes. Root
or settings/session/source revision cancels via revise/reset and closes
RAII. Pure state traps poison service and release pending, no implicit retry.

After accepted grant, missing default Dotty and missing outputs/workflows
are each exclusively created just once, through native fixed child create;
unexpected canonical child created by another process (even non-reparse)
causes failure, no re-open fallback. Existing child pinned and retained.
Prepare/approval recheck plus actual bound native publication revalidates
full exact root/child IDs/path per item. One destination for entire ordered
batch. Each output uses actual native exclusive held temporary file, exact
bytes, flush, same-handle nonreplace rename. No overwrite, no recursive
operation, no named source reopening.

Receipt has approval_status, setup_failed, setup_native_status (known native
child error, 0 unknown), and ordered item receipts {filename,status,
native_status}. After setup failure all items not_attempted. On each actual
publication status0 saved; code9 uncertain (already committed, destination
postcheck failed); all other failures failed. Stop on first failed/uncertain
item: successful prefix remains, suffix explicitly not_attempted. Never
automatically delete, roll back, regenerate, continue/skip failed item or
retry. Existing file collision fails with status7 and preserves external
file. To continue, user sees exact successful/failed/uncertain item list,
per-item destination review, and a new explicit approval for new outputs.
Uncertain does not mean unsaved; verify separately with trusted host if
possible, do not overwrite or duplicate. No replay possible after any grant
even if creation/write fails. Return receipts rather than guessing success.

## Actual synthetic test coverage

Cancellation before mkdir, unreviewed approval denied, exact ordered review
destination/name/length/hash, mutate caller copy after prepare (frozen prior
bytes published), all three ordered outputs exact/no named staging debris,
one permit and no replay; actual partial item2 existing-target collision,
successful prefix and untouched external sentinel and suffix unattempted;
simulated code9 after real successful item2 commit (item2 exists, suffix
unattempted, no replay/deletion); absent existing-output substitution before
approval, deterministic new child collision after grant before strict create;
workflow JSON/default creation, default root substitution, replaced selected
root identity, source/manifest substitution, session revision, expiry, pinned
existing child rename refusal, duplicate filenames/count/aggregate limits.
No synthetic generated media is real user content. The separate image agent
is integrating real generated synthetic card/image output bytes through this
shared contract; not needed to validate atomic service itself.

## Remaining production gates

This is production-shaped but only synthetic: native shell must integrate
trusted actual picker, native dialog/modal ownership, current context/source
identity, owner-thread timer teardown and source/UI preview. A review summary
copy is not an independently forgeable authorization; no remote/webview/MCP
raw token, handle or boolean authority. Actual receipts must be routed to
current local UI without revealing private source paths elsewhere. No
automatic recovery journal/power-loss metadata or external ACL/race claims.
Native bound adapter code9 actual adversarial conditions remain unverified;
disk-full and IO failure/crash recovery, real OneDrive/ACL and POSIX parity
remain required. Existing installed Electron app and user data unchanged.
No native in-place project modification; bound export only.
