# Native local coding review (no original-file replacement)

Source-only experimental native host stage. Copy only patch-review.hpp,
patch-fixture.cpp, run-tests.ps1 and README.md. Do not copy build folders,
binaries, fixture project files, backups, logs, SDKs or credentials.

The adapter consumes the existing trusted typed protocol validator's exact v1
shape (before/after/file/v only, raw patch frame <=12000 JS code units). It
independently checks version, selected relative path, selected extension,
900 UTF16 code-unit bound per replacement, forbidden controls/bidi/BOM,
nonblank before and unequal replacement; strict UTF8 is deliberate native
host safety. The native OS adapter additionally rejects reparse/hardlink,
NUL, invalid UTF8, path aliases, unsafe path components and oversize sources.
No arbitrary source/file discovery, commands or project scripts execute.

The trusted owner-thread Gate shares a private direct Blood ServiceState and
monotonic generation with the privileged dispatcher. Selection requires native
trusted picker consent, exact selected root/file and native identity; it
revises the generation. The host must refuse any other modal/service prepare
while Gate.busy is true, and call Gate.close on destruction. Any concurrent
typed picker/output or context/settings generation revision revokes the
review. The gate holds canonical selected root plus immediate parent directory
handles for the entire pending review and binds full 24-byte identities;
root-relative read and held parent-relative read must agree in ID, exact
bytes and digest. Root/parent handles stay separate from export destination
capabilities. A one-shot review has exact canonical root + relative filename,
complete diff, old/new bytes lengths and SHA256, owner/thread, generation,
monotonic serial, nonzero unique random 128-bit nonce (host generated), and
120-second expiry. Source bytes and proposed bytes are private frozen host
state. No raw IPC exposure.

Direct generated unified Blood dotty_patch_preview receives the same bounded
UTF8 frame as app/patch-preview.cjs. Independently rederive output and shown
diff with the existing JavaScript algorithm, adapted to valid UTF8 byte
boundaries. CRLF, mixed endings, BOM, tabs, overlap/ambiguous-match and
complete-line behaviour preserved; compare both exact outputs before review
and before any approved proposed copy. The native source reader returns file
ID and exact bytes from one read handle. At approval re-open exact root and
parent, compare their identities to pinned handles and read both relative
views again; stale source bytes or same-byte file substitution refuse.
Consume exact token even on failure. No implicit retries.

## Important: actual original-file modification not enabled

The earlier atomic-io project read proof demonstrated Windows path-based
replacement cannot atomically compare the expected previous file identity:
the original non-delete-share lock prevents replacement; releasing it
permits substitution; Windows rename and ReplaceFileW have no expected ID
parameter. Moving original to a backup name then placing the new file with
nonreplace leaves a visibility/crash interval with the original name absent.

A same-file exclusive read/write handle with no shares prevents competing
open-for-write/rename while held, and permits byte compare, actual bounded
writes, flush and reread against the same file ID. However, the new synthetic
fixture deliberately interrupts after the first three bytes, flushes, and
closes; the source reads NEWginal instead of original or complete next.
The immutable separate backup remains intact and explicit same-handle
recovery restores the original in this toy test. This establishes that an
exclusive lock plus backup, even with flush, is NOT an atomic transaction.
Abrupt process/power failure between writes/truncate/rollback can expose
partial contents, and mapped writers/security changes require further
platform-specific proof. Do not use this sample code in a production writer.

A future *explicit non-atomic* editing mode would need separate user
understanding/approval of crash semantics, durable private transaction journal
and per-version backup with metadata/ACL/identity/hash, strict exclusive
handle and no writable mapped/views policy, complete write/truncate/flush/
reread, bounded rollback on known in-process failures, recovery never auto
overwriting an unknown/substituted file, and LIFO undo (max five) separately
approved against exact committed current identity+bytes. Decline if sharing,
metadata/ACL, journal durability, recovery or uncertainty checks fail. This
would not be parity with the prior rename-based editing workflow. Native host
must not silently lower safety or claim this is an atomic patch/undo.

Gate.apply and Gate.undo explicitly return unsupported, with no writes, and
consume the applicable review ticket. Gate.approve_copy returns exact frozen
proposed bytes IN MEMORY ONLY after trusted one-shot review and fresh recheck.
It does not modify any source, publish, or silently create a backup. A separate
explicitly approved bound-batch output export can save the proposed copy
under a distinct nonoverwriting output filename, never into original project
by this gate. No native undo record is created because no original was edited.
The actual Electron editing feature is not changed by this experiment.

## Reproduction / evidence

Use a fresh ignored dist build and existing direct compiled runtime-core
header/DLL/LIB from pinned Blood 0.0.26, verified bound-output native adapter,
and unified export header (only SHA and native ABI support used).

    ./run-tests.ps1 -Runtime <runtime-core-build> -Adapter <adapter.dll> -ExportHeader <native-export-service.hpp> -BuildDirectory <new-ignored-dist>

LLVM clang-cl with VS BuildTools and Windows SDK 10.0.26100.0; Python is only
the hidden synthetic fixture launcher. Production code has no Node/Python
runtime dependency. No actual user source/settings/browser data accessed.
No visible windows or installed app changes. BLOOD_JOBS=1.

Verified build3: 243 assertions incl 200 deterministic exact reference vs
Blood output cases, Unicode, BOM, CRLF, mixed/ambiguous/partial-line cases,
one-shot copy/cancel/replay/forgery/wrong thread/owner, schema/path constraints,
changed and same-byte-replaced file, parent pin blocks rename, expiry and
generation revocation, unsupported apply/undo and original untouched, actual
exclusive-handle denial of competing opens/rename and interrupted in-place
write exposes partial content. No claimed production integration.
