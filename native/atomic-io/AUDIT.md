# Windows native-host atomic publication proof (2026-12-29)

Status: synthetic isolated proof only; **not wired into Dotty's installed output or
coding paths**. Tested the C DLL and the native Blood cdylib that links it.

## Existing contracts and risk review

- app/outputs.cjs destination accepts an absolute canonical nonroot local path;
  rejects control and bidi chars, UNC and alternate-stream syntax; default
  Downloads/Dotty may be created; custom selected base must exist. directory
  checks lstat says directory and realpath equals requested path. Store accepts
  7 file extensions and nonempty Buffer <=16 MiB. Recipes use a separately
  validated JSON schema and workflows directory. Publication uses a generated
  random exclusive staging name, writes all bytes and flushes data, closes it,
  verifies output directory again then hard-links the staging name to the
  generated final name without replacement, deleting temp name afterwards.
  No overwrite and file completeness are good. Separate name-based lstat,
  realpath, close, link and unlink operations leave a potential TOCTOU window
  if another process can replace a directory or staging name between checks.
- app/project-check.cjs validates an absolute selected file under approved root,
  permits .js/.cjs/.mjs/.ts/.json, prohibits path traversal, dot-prefixed
  components, node_modules and control/bidi chars, verifies realpath exact,
  requires regular file <=256 KiB and lstat nlink=1, compares dev/ino/size with
  the open handle, reads bytes and fatal UTF-8/no NUL; syntax checking only
  (no imports or execution). Native analogue retains those checks, pins the
  approved root and opens each component without reparse. Re-read nlink and
  128-bit file identity on held file handle, not merely lstat path comparison.
  Current low dev/ino compare and pre-open nlink check are not the complete
  ReFS/concurrent-link identity guarantee.

## Pinned Blood 0.0.26 evidence

Local compiler inspection:
- std.sys.Stat includes nlink, inode_hi, dev and file_id; std.sys.Fs supports
  lstat, stat_fd, resolve, CreateNew, nofollow, sync and bounded regular reads.
- std.sys.Fs.write_atomic and AtomicFile.commit replace existing targets;
  AtomicCommitError explicitly distinguishes sync failure before/after rename.
- std.sys.Fs.CopyOptions.FailIfExists is a no-replacement file copy, not
  publication of a caller-owned already-written staging handle.
- std.rt.win_open_at actually uses handle-relative NtCreateFile, nofollow
  and exclusive create options in Windows.
- std.os.DirFd.link_at_bytes calls std.rt.win_link_at on Windows, which obtains
  wide paths then invokes CreateHardLinkW by name; not the source-handle commit
  needed here.
- std.rt.win_rename_at_noreplace uses pinned directory handle and NT file rename
  with ReplaceIfExists FALSE, but reopens the source leaf with DELETE access by
  name. For this export path we require rename of the existing exclusive temp
  handle, which these public facilities do not expose. No weaker replace-path
  fallback.

## Narrow proof adapter

Prototype paths: prototype/adapter.c, prototype/main.blood, prototype/package.blood.
Generated native ABI: atomicprobe.h. C build also validated standalone adapter.dll.
The native Blood build links C via Ffi windows Link only; public probe ABI is
atomic_base_open / atomic_base_close / atomic_publish / atomic_read_leaf.
No filesystem FFI in current WASM core. Production native shell must own the ABI.

- Trusted host opens an already-existing approved base with lexical validation,
  rejects root/UNC/ADS/control/bidi/ambiguous path components, opens final
  directory without following reparse, verifies full canonical DOS name,
  holds its handle with no delete sharing. A relative child (only outputs or
  workflows) is opened/created using NtCreateFile RootDirectory with
  OBJ_DONT_REPARSE and FILE_OPEN_REPARSE_POINT, no delete sharing. Verify
  directory metadata/no junction and exact leaf casing.
- Generated final basename accepts only fixed Dotty-YYYY-MM-DD-8hex.ext
  convention with the existing output whitelist; workflows require JSON.
  Fixed sibling temporary basename derived from this own token. Use exclusive
  FILE_CREATE relative to pinned child, fail on any existing entry (including
  hardlink/reparse); file share mode 0, reject nonregular/reparse, require
  nlink=1 and full 128-bit file ID. Write bytes and FlushFileBuffers, re-check
  exact size, nlink and same ID; hold that same open temp handle and rename it
  with NtSetInformationFile(FileRenameInformation) RootDirectory=child,
  ReplaceIfExists FALSE. No separate reopening by path or fallback replacing
  target, and no path-based cleanup. On failure mark the open staging handle
  for deletion via FileDispositionInfo; report cleanup fail distinctly.
  Success is the rename publication boundary. Atomic visibility plus data
  flush is proven here, not full power-loss directory-metadata durability.
- Narrow read-only synthetic leaf opens relative handle, nofollow, no
  write/delete sharing, checks full 128-bit ID/length/nlink=1 before and
  after exact bounded read. No syntax compilation or file execution.

## Verified

Pinned Blood check/test/lint/build and standalone C compile/link clean.
test_atomic.py and test_atomic_blood.py each passed 32 assertions in fresh
randomly named subfolders of this ignored scratch. No real user folders or
live app/profile touched; all "outside" sentinels are outside approved fixture
base but still within the one synthetic scratch. Native C and Blood ABI tests:
- denial before mkdir (missing approval), invalid names/kinds/extensions,
  zero and oversized byte size;
- normal exact byte publication, no remaining temp, existing-target refusal,
  workflows JSON;
- existing target hardlink and pre-existing staging hardlink refusal, untouched
  outside sentinel, two concurrent same-name calls only one succeeds;
- regular bounded source bytes, hardlinked source and oversize/traversal/case
  alias refusal;
- junction outputs, junction base, existing child through junction ancestor,
  noncanonical outputs casing, root/relative/UNC/dot path refusal.
- Every Blood FFI call entered/leaved foreign-thread runtime and verified zero
  trap record. Actual native tests are not mere mocked filesystem behavior.

## Production prerequisites, not a shipping change

- The probe consent argument is a trusted-host test gate, **not an authorization
  token**. The official UI host must maintain a one-shot approval capability
  bound to descriptor identity, generated basename/type, frozen bytes/hash and
  request ID; no renderer/model/remote MCP raw handle or consent flag can
  invoke privileged ABI. Open/pin the approved object before approval or
  re-verify its identity when executing. Cancel/revocation closes handle.
  Keep handles within a privileged native service; never accept arbitrary
  integer handles from external input. Use separate read-only capabilities for
  project preview. Hide C symbols from the production external boundary.
- Current proof accepts an existing approved base only; production default
  Downloads/Dotty creation requires one restricted, fixed-name relative mkdir
  under individually approved Downloads handle. No general arbitrary recursive
  mkdir. Random output naming must be cryptographically generated by host;
  proof names deterministic only for tests.
- Scope only ASCII generated leaf names and 480 UTF-16 codeunit approved path,
  with conservative invalid form refusals. Long-path Unicode/local filesystem
  parity, case-insensitive allowed read extensions, nested selected project
  path model, fatal UTF-8/NUL and permission/consent lifecycle still required.
- Existing official host remains unchanged: root-level integration must test
  synthetic race conditions, path/handle pin lifecycle, cancellation, genuine
  user consent, filesystem ACLs (Windows ACL inheritance vs POSIX 0600/0700),
  local OneDrive behavior, network/device path refusal, crash durability and
  disk-full/IO errors. Add POSIX adapter using pinned directory/openat,
  O_NOFOLLOW + O_EXCL, fstat device/inode/nlink, fd-based publication or
  carefully proven non-replacing rename/linkat; independently test on Linux/mac.
  Avoid path-based cleanup/replacement fallback.
- No throughput or overall RAM claim. Disk flush/OS APIs dominate; this is a
  security/portability contract proof, not justification for weakening current
  application safeguards. Use the existing JS publishing path until native
  host integration, explicit approval and cross-platform parity are complete.


## Follow-up: fixed default root creation

See README fixed default workspace proof for audited implementation and
native tests. The earlier existing-base-only limitation is now addressed in
this experimental source branch by dotty_os_default_probe and
dotty_os_default_create. Production remains explicitly blocked on trusted
native UI/OS known-folder resolver, ACL/platform parity and a bounded private
one-shot ticket service. No generic recursive directory creation. Existing
exact child is pinned before approval; a genuinely missing child is
exclusively created only after approval. No overwrite or race-reuse fallback.

## Follow-up: read-only project file boundary

Separate read-only nested capability verified: full root/file ID and canonical
path, held ancestors, nofollow, bounded 256KiB regular single-link source,
case-insensitive allowed source formats, fatal Unicode/NUL validation, exact
BOM/CRLF. See README project section and test manifest. Pure original patch
reference tested against snapshot, changed content and same-content replaced
ID rejected. No mutation exposed: Windows replacement-by-name API cannot
atomically compare expected destination ID; synthetic lock proof demonstrates
holding original without delete sharing blocks replace, releasing allows
substitution. README gives transaction/backup/undo/recovery prerequisites and
copy-only alternative. Current app authority/guards not altered.

## Independent audit correction

Bound outputs/workflows destination at preview, not just base identity.
See README follow-up and verified synthetic tests. Existing child pinned,
absent-at-preview strict FILE_CREATE after trusted callback, wrong root or
child ID/canonical path refused. Legacy unbound public probe export is
synthetic regression only; do not expose in native production. Shared C temp
writer now supports a private guard before/at/after publish. Bound return 9
means committed/uncertain and must never trigger automatic repeat/delete.
