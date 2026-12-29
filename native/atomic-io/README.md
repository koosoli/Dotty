# Atomic publication: staged experimental native host

This is a Windows proof, not integrated in the installed application. Copy only
the exact files below into native-host/atomic-io in the experimental native-host
branch. Run the tests on Windows x64 with local Blood 0.0.26, LLVM clang-cl and
lld-link, Python 3.11, Node.js (pure preview test only) and Windows SDK 10.0.26100.0. No external dependencies,
user/account/profile data, network access or visible windows required.

Source-only manifest:
- README.md
- AUDIT.md
- run-tests.ps1
- prototype/adapter.c
- prototype/package.blood
- prototype/main.blood
- test_atomic.py
- test_atomic_blood.py
- trusted_host_reference.py
- test_trusted_host.py
- default_host_reference.py
- test_default_host.py
- test_default_blood.py
- project_read_reference.py
- test_project_read.py
- test_project_blood.py
- project-preview-reference.cjs
- test_project_preview.cjs
- test_project_preview.py
- test_bound_output.py
- test_bound_blood.py

Do NOT stage DLL, LIB, OBJ, generated headers, compiler DB, fixture directories,
test-results*.json, logs, SDKs/toolchains, credentials, or output documents.
All build and test outputs must remain in a fresh ignored dist folder. The
script refuses to overwrite an existing build directory and uses BLOOD_JOBS=1.

From this module directory:

    ./run-tests.ps1 -Blood <absolute-path-to-local-Blood-0.0.26>/blood.exe -BuildDirectory <absolute-path-to-new-ignored-dist-folder>

SDK version can be passed explicitly as -SdkVersion if installed elsewhere.
The tested SDK is 10.0.26100.0. The script compiles standalone C, runs both actual
filesystem test sets, then runs Blood check / native test / lint / native cdylib
release build and repeats the atomic tests through Blood FFI. It tests against
synthetic scratch fixtures only.

## Host approval lifecycle

Current app/main.cjs exportAction snapshots replyText / current image bytes /
frame before the final native protectedDialog. It previews first 180 characters
or chosen filename, selected format and destination, defaults to Cancel, and
rechecks that the response has not changed. Actual format conversion runs after
approval. Current recipe.cjs has an independent validated recipe and batch copy
confirmation listing chosen source files and destination. Native host must
retain those semantics (including original refusal if reply changed and final
success reveal only after publish). For exact frozen output approval, generate
the same byte conversion in memory before the final confirmation, with no
filesystem output. Freeze each bounded output, SHA-256, kind, generated name,
selected base identity, request nonce and an expiry. The default path uses the proven fixed-child protocol below.
Never auto-create arbitrary selected custom roots.

The host owns the one-use per-request state. A trusted OS-native modal click
consumes the exact pending closure; renderer/model/remote MCP may propose a
request but cannot submit consent, override bytes/path, supply handle or replay
a callback. Keep native ABI private within the host and never surface probe
symbols as IPC. Atomic consume happens before filesystem publication; failures
require fresh approval, no retry fallback. Cancellation, timeout, setting
change, reply/session change or window destruction revokes and closes the
handle. Use a short-lived single pending operation or bounded pending batch;
timer-expiry cleanup and global memory limits required for native integration.

Synthetic reference (not production Python service) binds immutable bytes,
SHA-256, native handle, 64-bit volume serial + 128-bit directory file ID,
generated output name/type, request nonce, exact preview object and 120-second
expiry. It reopens the currently selected canonical path before publication
and compares full ID with the pinned handle, consumes under lock and refuses
replay, forged preview, cancellation, expiration, workspace switch or path
replacement. The private callback accepts no path or payload input. Tests use
the actual standalone C adapter against fixture roots; no real user UI.

For batch recipe reuse, freeze the immutable ordered list and aggregate size
before one explicit batch approval; claim each item exactly once, preserve
unique names and existing per-file publication behaviour, report partial
success accurately. No integration until native UI consent, default-root and
Windows/Linux/macOS safety parity tests are in place. See AUDIT.md.

## Fixed default workspace proof

The new adapter accepts the already-pinned trusted OS Downloads directory,
its exact approved canonical path and full 24-byte volume + file identity.
The only permitted child literal is Dotty. Before approval, Native
NtCreateFile with FILE_OPEN probes this child relative to the parent
directory handle; only STATUS_OBJECT_NAME_NOT_FOUND is treated as genuinely
absent. Reparse, wrong-case, regular file, access/sharing errors or unexpected
status are refused. For an existing exact canonical child, keep its returned
handle through the protected native dialog; its full ID is pinned and checked
against a second relative probe when the ticket is consumed. For an absent
child, keep the parent handle, then after the exact one-shot native dialog
approval create Dotty through relative NtCreateFile FILE_CREATE. Never use
FILE_OPEN_IF here or retry with an open after collision. Any new child
created by another actor between probe and approval requires a fresh
preview/consent. This is intentionally more conservative than existing
JavaScript mkdir with EEXIST handling. No arbitrary names nor recursive mkdir.

Both operations use OBJ_DONT_REPARSE, FILE_OPEN_REPARSE_POINT, validate
directory attributes and exact complete canonical child path; parent
canonical path and full identity checked before and after. The pinned child
has no delete sharing and subsequent output publication uses it directly.
The proof preserves default Downloads/Dotty/outputs and
Downloads/Dotty/workflows layout and format/refusal contracts; existing files
remain intact. Parent path must come from the trusted OS known-folder
resolver: the synthetic test supplies only scratch parent paths.

Existing full default folder creation after consent but an output-write failure
may leave an empty approved directory, as before; no cleanup by untrusted name
or recursive deletion. If an ancestor is moved/reparsed and exact path checks
fail during creation, adapter refuses output; a just-created empty Dotty may
remain under the pinned parent identity. No promise of power-loss durability.
The separate project capability, full known-folder validation, production
trusted UI lifecycle, secure privilege boundary, Windows ACLs and POSIX
platform parity remain prerequisites. Native ABI is experimental only.

Verified: source-only Windows native proof, existing 32 standalone + 32 Blood
atomic assertions and frozen-ticket suite passed; 23 real synthetic default
workspace assertions cover exact name, before-consent read-only probe,
cancellation/expiry/replay, frozen bytes, parent ID/path mismatch, replaced
root, wrong case/type, existing and injected junction, existing child
pinning, same-ticket and two-ticket races, workflow JSON. Blood native
check/test (2/2)/lint/build and direct native ABI default smoke passed.
No actual user Downloads/profile/installed app access.

Copy only listed source files from this isolated directory. The test runner
now includes default_host_reference.py, test_default_host.py and
test_default_blood.py. It creates all test outputs strictly in a new ignored
build directory and never starts a visible application.

## Read-only project capability and authoritative preview

This experimental addition is deliberately **read-only**. The project root is
separate from export roots: FILE_LIST_DIRECTORY, FILE_READ_ATTRIBUTES,
SYNCHRONIZE only, no FILE_ADD_SUBDIRECTORY. Select canonical absolute project
root and exactly one source file through trusted native UI, convert the file
path to slash relative, bind selected root identity and request. Never expose
the generic reader, native handles or raw project bytes to renderer/model/MCP
without corresponding authorisation. User-visible selected-file preview may
use the read result; actual parsing/compilation is separate and syntax-only.

Native verifies exact canonical root + 64-bit volume serial / 128-bit file
ID, validates the entire relative request before opening anything, max 32
components, each <=128 UTF16 units, total canonical path <=480 UTF16.
Component traversal uses held ancestor directory handles, nofollow,
OBJ_DONT_REPARSE, FILE_OPEN_REPARSE_POINT, no delete sharing and full
canonical path at each step. No dot-prefixed components, node_modules (all
ASCII case variants conservatively blocked), ADS, controls/bidi, separators
or unsafe extension; .js/.cjs/.mjs/.ts/.json case-insensitive.
Source opens read-data/attributes only, FILE_SHARE_READ only, regular
nonreparse and nlink=1, size <=262144 bytes. Before/after verify exact file
identity, size, path and ancestors, strict Unicode UTF-8 (reject malformed,
overlong, surrogate scalars, >U+10FFFF), reject NUL, preserve exact BOM/CRLF
and bytes. Returns bounded bytes, exact file identity and length only.
Interpret data only after success, never execute a selected script/import.
Unlike old Node fs code, same-byte file replacement is detectable by identity.
Conservative path length, folder case alias and depth limits still need
cross-platform compatibility review; no Windows mode/ACL rewrite since no
write is enabled.

Reference host snapshot stores file ID, SHA-256, immutable exact bytes and
relative name. Existing pure patch-preview-reference.cjs retained verbatim
as a test-only source (not code from a selected project). The actual
project-actions.cjs guards must remain: 12k raw patch frame and 900-codeunit
before/after; exact schema v1 and selected relative filename; deny ambiguous
matches, partial line, mixed line endings, invisible controls; 262144 output
byte bound and UTF8 roundtrip; authoritative rederive next bytes and complete
displayed diff from original text/proof, compare exact output and diff,
freeze plan, display existing native confirmation, recheck current root ID,
file ID and hash/bytes, no code execution or arbitrary shell. The synthetic
Node test invokes only the pure reference transform on frozen fixture text,
checks BOM/CRLF output and complete textual diff, and verifies native read
detects changed bytes or same-byte replacement. Native preview is not write
authority. Existing syntax checker uses exact fixed args, bounded stderr/
stdout, timeout/abort and no shell; remains a separate retained adapter.

### Why in-place native replacement is not enabled

The previous output writer never replaces existing entries; project patching
is different. In app/project-actions.cjs apply currently rereads original
text before path-based fs.rename. There is a TOCTOU gap between last read and
rename. This native host proof does not claim to fix that by changing language.
On Windows SDK 10.0.26100.0 FILE_RENAME_INFO/FILE_RENAME_INFO_EX accepts root,
destination name and replacement flags, not an expected target file ID.
ReplaceFileW accepts names and optional backup, not an expected target
identity. Keeping original file handle open without FILE_SHARE_DELETE blocks
replacement; opening with delete sharing or closing permits other actors to
substitute that destination. Synthetic test proved on OliTower: os.replace
fails while no-delete-sharing handle held; after close another file can take
the name. The proof does not then overwrite that substituted file. A fileref
CAS primitive or an independently proven exclusivity mechanism valid against
external noncooperating processes is required. Do not rely on an advisory lock
or a final reread as a race-free guarantee. No in-place overwrite, undo or
recovery write is included in this stage. Safe alternative for explicit user
approved request: separate no-overwrite export of proposed content, clearly
labelled copy, not modification of original.

### Required replacement transaction/undo design before enabling

1. Retain the read capability and authoritative reference preview, bind fresh
   trusted consent to selected root/parent/file identities, complete shown
   diff, old/new bytes and SHA-256, file attributes/ACL requirements, exact
   target name, operation type and one-shot nonce; cancel or context change
   invalidates. Bound file <=256KiB, approved patch limits unchanged.
2. Stage new bytes in exclusive same-directory temp (held handle), flush and
   verify full ID/nlink/size/hash, never auto-follow reparse. Keep approved
   original snapshot backup via exclusive nonreplace publication of immutable
   bounded bytes, full old ID/hash and metadata. No backup outside individually
   approved storage; user must know retention/removal. Existing undo memory
   stack stores at most five, resets on root switch; no permanent backup of
   private project content by default without consent.
3. Before any mutation, prepare a durable transaction record in trusted local
   approved storage containing IDs, canonical root-relative target, backup
   nonce/ID/hash, staged ID/hash, status and recovery constraints. Flush backup
   and journal before any commit; if durable metadata cannot be guaranteed
   report it. Do not enable until an actual atomic compare-existing-ID-and-
   replace primitive or enforceable writer isolation is verified. Windows
   path-based ReplaceFileW or rename alone is not that primitive. Never live
   truncate/write original as alternative; loses crash-safe atomicity.
4. Conditional commit only if current target still equals approved original
   identity/bytes and approved directory identities; complete staged file
   becomes visible as one operation, with ACL/mode/attributes appropriate to
   the original and documented platform. Verify new file ID/hash and mark
   transaction committed. Never retry/roll back if state ambiguous; retain
   backup, mark recovery needed and ask for fresh decision.
5. Crash recovery: inspect durable journal and actual identities/hash, do not
   silently modify any source file. If original still matches, uncommitted
   stages may be cleared by held identity and explicit retention policy. If
   target equals committed new identity, restore undo record only when policy
   permits. Unknown identity or bytes: refuse automatic recovery, expose
   backup and conflict details. No path-based recursive delete.
6. Undo is separately approved inverse operation against exact committed new
   identity+hash+bytes (not merely name/text), old snapshot/backup verified by
   identity/hash; same conditional replacement contract; LIFO max five and
   clear on project change. Never apply stale undo over externally modified
   file. Only pop undo after verified commit, retain recovery on failure.

Proof results: 38 actual synthetic project read assertions; authoritative
preview, stale bytes/identity test and Windows lock tradeoff pass; Blood
native nested FFI exact bytes, fatal NUL and traversal rejection pass. All
previous atomic/default/ticket tests and Blood check, 2/2 tests, lint, native
release build pass. No actual user projects or installed app touched.

## Audit follow-up: bind actual output/workflow directory identity

The original probe-only dotty_os_publish opened outputs/workflows with
FILE_OPEN_IF after approval. That binds root ID but accepts an unexpected
canonical child created/substituted between preview and commit. The updated
trusted host reference no longer uses that API. It probes the exact output
child through dotty_os_output_probe with FILE_OPEN under pinned base, exact
canonical full path, nofollow and full base 24-byte identity. Only precise
STATUS_OBJECT_NAME_NOT_FOUND means absent. Existing output child handle
and full identity pinned before dialog: no delete sharing, no replacement.
For absent child, dotty_os_output_create uses FILE_CREATE only after trusted
approval; any new entry (even ordinary correctly named folder) requires
fresh preview/approval. Applies equally to outputs, workflows and nested
default Downloads/Dotty child. No folder creation before approval. An entirely
missing Dotty root naturally has no output child; strict creation after
approval first Dotty then output child, with collision refusal at each step.

dotty_os_publish_bound requires held base and child, intended exact root path,
full root and destination ID, kind and exact frozen bounded bytes/name. Derived
child path is exactly base/outputs or base/workflows, not caller-selected.
Revalidates both bound directories before staging, directly before rename,
and after successful publication. Existing common exclusive staging writer
now shared rather than duplicated. No re-open/source pathname replacement,
same held temp handle, no overwrite. New code 9 signals publication crossed
but postcheck cannot prove destination; never retry or automatically delete.
Output receipt must surface uncertainty, not report a definite failed save.
No fallback to old unbound probe API; retain that only to exercise historical
synthetic tests, remove/hide from production ABI.

22 new actual Windows synthetic tests passed: read-only absent preview,
denial, absent output/workflow substitution (regular directory and junction),
existing pinned child rename refusal, exact new/fresh output, wrong case,
nested default existing-root output substitution, direct raw-test wrong
root path and both identity gates, consent and nonreplacement. New Blood
ABI smoke passed direct native output-probe/create/bound-publish, mismatch,
consent and no overwrite. All prior 64 atomic, 23 default, 38 read-only project,
ticket/reference preview and native Blood check/2 native tests/lint/build
remain green. No installed app or actual user files touched.

Production still requires native OS picker/trusted protected dialog, bounded
private one-shot ticket service with timer teardown and protected state
revision checks, ACL/cloud-synced filesystem policy, genuine UI interaction
and crash/disk-full adversarial test coverage. Do not expose handles or
consent booleans. Existing path verification does not claim atomic protection
against all ancestor namespace transitions; postcommit discrepancy is handled
as uncertain. Batch output approval must pin the whole target once and
create it once after approval, then use same held target for all approved
item bytes; do not model batch as several independent absent-target tickets.
