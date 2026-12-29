# Pure Blood native approval/service lifecycle (source-only proof)

The pure state machine is directly usable by a privileged native C/C++ shell
without Python. All actual UI ownership, OS handles/path validation, durable
settings, protected grant authority, filesystem publication and receipt
handling remain outside this pure module. No user files, settings, profile,
actual picker or UI, account access, installs or network. Not production
integrated.

Source-only manifest:
- README.md
- prototype/main.blood
- prototype/package.blood
- pure_reference.py
- native_state.py
- test_service_blood.py
- test_existing_service_parity.py
- c_abi_smoke.c
- run-tests.ps1

Copy only these files. Never commit generated DLL/LIB/OBJ/EXE/header/compiler
DB, logs or fixture output. Generated native header is built reproducibly by
Blood; direct C consumer should use that exact generated header, not a local
duplicated layout. Pinned Blood 0.0.26, Python 3.11 for tests only, Windows x64
LLVM clang-cl/lld-link and SDK 10.0.26100.0 for direct C smoke. Command:
    ./run-tests.ps1 -Blood <absolute-pinned-Blood.exe> -Reference <existing-service-contract-source-folder> -BuildDirectory <new-ignored-build-dir>

BLOOD_JOBS=1, fresh isolated build/DB required. -SdkVersion if different SDK.
This runs pure Blood check/native tests/lint/release cdylib and generated header,
Python differential tests, direct native C compile/link and hidden smoke.
Reference argument points to prior verified synthetic service_contract.py
source (the fake Fs never reads/writes project or user files).
Native consumer runs C ABI directly; Python is only a validation fixture.

## Verified

- Blood check/native tests (2/2)/lint 0 findings/release build.
- 18,683 deterministic native vs independent Python state/status transitions
  across randomized and explicit boundaries (whole state comparison), incl
  wrong owner/thread, stale/forged tokens, expiry, root/session revisions,
  one pending modal/output, mismatch, invalid IDs/tags/length, generation/
  serial/time overflow and clock rewind.
- 29 actual prior LocalService pure fake-Fs reference transitions via direct
  native Blood; verifies custom/default selection/revision, modal overlap,
  no new filesystem operations, expiry/close, LIFO closure and exact approval.
- Generated C ABI sizes Identity 24, Digest 32, Token 40, Binding 168,
  ServiceState 336 bytes, all 8-byte alignment (verified generated static
  assertions and ctypes). Direct compiled C host smoke passed no Python API
  bridge, single-use grant and replay refusal.
- Latest tested compiled scratch build5 (generated header and direct C smoke);
  no performance claims, no native UI/OS integration claimed.

## Direct native contract

Allocate zeroed serviceprobe_ServiceState in private privileged host memory.
Call init once with trusted exact owner identity, actual UI thread identity,
monotonic milliseconds, selected root mode (0 custom, 1 default) and full
platform root identity. Windows 24-byte volume + 128-bit file ID maps three
little-endian uint64 words; native host must perform actual canonical path,
held handle and identity checks. POSIX alternative requires independently
validated platform binding and explicit descriptor identity mapping; this
pure layer does not prove OS parity. For actual C ABI use generated header
from exact compiler. Check blood_last_trap_code on same entered thread
immediately after every call, treat trap as failure; host owns exclusive
access for whole call. No concurrent reads/writes/aliasing of state, do not
take pointers to nested state fields as ABI arguments (copy token/evidence
into independent local structs). No mutable global state. Never persist or
restore this capability record; no raw IPC, renderer/model/MCP or arbitrary
caller access. Host creates it only from trusted local UI control and keeps
ownership/lifetime exclusive, not merely a caller-supplied owner or boolean.

- Begin picker: local owner/thread, purpose 0 workspace only, distinct
  cryptographic nonzero nonce supplied by host, one picker pending. Ticket
  contains current generation, increasing serial, nonce words, expiry
  (120000 ms). Actual picker never opens from pure state. Host uses exact
  native HWND/owner thread, trusted gesture and protected modal; copies token.
- Finish picker: exact token, same owner/thread/generation/time, trusted
  accepted flag and validated new custom root ID. Consumes ticket; cancel
  leaves selection unchanged. Accepted root invalidates all pending tickets
  and increments generation. Invalid result consumes/refuses; retain
  previous state. Actual settings/root update must be staged/validated before
  accepted finish; then commit state and native selected path consistently.
- Prepare output: one active output and no picker; pass bound Binding with
  selected root ID, workspace_present and target_present tags (0/1) and full
  identity of existing approved directory or all-zero sentinel if absent;
  custom workspace must equal root identity, existing default child must be
  distinct from parent, target distinct from root/workspace. Kind 0 outputs,
  1 workflow. Byte length 1..16 MiB. Two 256-bit digests, exact bytes and
  canonical manifest. Host creates random 128-bit nonce and freezes exact
  request bytes, generated name, canonical identity/path and source metadata;
  native stores only typed evidence, not actual bytes or paths.
- Approve: exact pending token, current generation, same actual owner/thread,
  monotonic now, no picker pending; provide independently verified exact
  current evidence matching frozen Binding. Consumes first. Only status 1
  authorizes one subsequent bound filesystem publication using the prior
  frozen bytes and held identities; never retry implicitly. Caller must
  preserve approved snapshot/handles long enough to finish the one commit,
  but immediately remove ticket from pending map. If workspace/output child
  absent at preview, evidence remains the absent tag/zero ID; after successful
  grant native IO may exclusively create fixed child with fresh identity,
  never substitute existing. Root and child path/identity checked again by
  actual bound IO. No native file operations in this module.
- Revise for every accepted settings/session/active reply/selected
  attachment/source revision. Reset_root for explicit trusted default/custom
  selection; requires validated identity and actual known-folder/canonical
  selected path outside. Close is terminal and revokes.
- Tick periodically from actual native UI host timer; monotonic ms cannot
  move backward, expiry strict > expiry as previous fixture. Reconcile
  revoked/expired tokens after **every** call, even status 0/2, by inspecting
  state active output/picker serials and generation. Release associated OS
  handles and immutable frozen byte buffers immediately, close on teardown.
  If picker is pending, approval is blocked without consuming output, until
  picker resolves or generation revokes old output.

Status 0 invalid/no grant; 1 success (only approve status1 is one-use publish
grant); 2 busy/stale/modal-blocked; 3 canceled/consumed; 4 matching token but
bound evidence invalid/changed, consumed without grant. Exact serial ensures
replay denied even if nonce accidentally repeats, and clock/serial/generation
overflow fail closed. Compared to Python previous fixture, explicit serial,
strict monotonic time and structural ID invariants are conservative added
defenses; host never accepts externally constructed token objects. Copy
state fields needed by C callback to independent local records; C FFI
struct pointer alias rules apply.

## Manifest binding guidance

Native host computes SHA-256 over exact frozen output bytes and over a
versioned, domain-separated canonical manifest containing selected root mode
and canonical path, workspace/destination path, generated output basename,
format/kind, full frozen root/workspace/target identities and presence flags,
exact relevant source identities/digest, active reply/official session
revision, requested conversion parameters and order for batches. Use a
single documented binary framing (fixed field order, explicit LE lengths,
exact UTF16 code units on Windows, no string concatenation ambiguity),
shared by trusted preview and approval recomputation. Never hash untrusted
request text alone as authority. State only compares digests; actual host
must compute from immutable snapshots and display exact proposal in native
protected dialog. Cryptographic nonce/hash supplied by trusted host (no
RNG or hashing performed in pure state). No SHA-256 of secrets logged or
persisted; capability state and digests private in memory.

Native bound filesystem receipt code0 success, code9 committed but uncertain
destination (never repeat/delete automatically) stays host-level; state
consumed before call, so any filesystem failure requires fresh review. Batch
still requires explicit bounded ordered manifest and one shared pinned target,
per-file receipts and partial-success report, not modeled as multiple
independent absent-child tokens. Actual native UI state, filesystem adapters,
protected settings/encrypted pins and official browser stores remain distinct
and unmodified. No real data migration or installation.
