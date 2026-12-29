# POSIX atomic publication candidate (experimental, UNVERIFIED)

Source-only staging manifest:
- README.md
- posix_atomic.c
- test_atomic_posix.py
- run-tests.sh

No generated binaries, fixture outputs, SDKs, logs or credentials. This
candidate was authored on Windows; **no Linux/macOS compiler/runtime tests
have been run**. Local WSL status command returned access denied; no install,
access workaround, cloud, or OS changes were attempted. Do not mark complete
or deploy. Python source syntax can be checked locally, not the POSIX ABI.

On an already-authorised actual Linux or macOS machine, use a fresh disposable
ignored build directory on a local filesystem:
    sh run-tests.sh /absolute/path/to/new/disposable/build-dir

Compiler cc and Python3 only; no dependencies to install. Linux builds a
shared object, macOS a dylib. On Linux test exit 77 means native unnamed-file
publication unavailable (e.g. unsupported filesystem/procfs); this is NOT a
passing publication test. On macOS publication remains explicitly refused.

## Intended implementation

The trusted native host owns opaque descriptors (never accept descriptors or
consent flags from renderer/model/MCP). Bind selected root canonical absolute
UTF8 path, dev/inode and one-shot frozen byte/name/kind approval just as in
Windows host reference. Root path walk starts at filesystem root, rejects
root itself, relative/empty/dot/dotdot components, symlink/ADS-like/control/
bidi/noncanonical input; 32 components, 4096 bytes, 255/component. Every
component opens relative to already-open dir with O_NOFOLLOW|O_DIRECTORY|
O_CLOEXEC and compares exact entry bytes plus fstatat identity; root and child
must be current effective uid owned and not group/world writable. Exact
entry enumeration is only for matching the selected component (never expose
or persist directory contents). This is more conservative than old JS for
group-writable roots and unusual filenames; note POSIX UTF8/path case
constraints, ownership/ACL refinements, macOS canonical /private/var paths,
case-insensitive filesystems and filesystem-specific restrictions.

Only internally generated ASCII Dotty-YYYY-MM-DD-8hex.ext names and existing
format allowlist (7 output formats or workflow JSON). Nonempty <=16 MiB.
Consent checked before mkdir; child fixed outputs/workflows. mkdirat 0700,
openat nofollow and exact directory identity, reverify root canonical object.
No arbitrary mkdir, recursive writes, shell, replacement or named-temp
fallback.

Linux: O_TMPFILE (no O_EXCL) creates unnamed file inside pinned child, 0600,
nlink=0, uid and no group/world access. Write exact bytes to the held descriptor,
fsync, check size and full dev/inode still identical. Publish the exact held
inode using linkat(filefd,"",childfd,name,AT_EMPTY_PATH), which can need
CAP_DAC_READ_SEARCH; if unavailable, the only fallback is a verified procfs
/proc/self/fd descriptor magic link, fstatfs PROC_SUPER_MAGIC and fstatat
identity matching open unnamed inode, followed by linkat with
AT_SYMLINK_FOLLOW on this *kernel fd link only*. No source pathname or
reopening by filename. Existing target failure never replaces. No named
staging entry, no cleanup by path. If unnamed file unsupported, fail closed.
Directory fsync after successful publication; error means committed but
durability uncertain, not retry. Revalidate exact visible identity/membership
and root path after publication; if mismatched, committed/uncertain, never
delete or retry based on path.

macOS: open/read-only selected directory capability can be exercised when
actual platform available. No equivalent verified fd-origin nonreplace link
primitive in this candidate. renameatx_np with RENAME_EXCL can prevent
replacement but takes named source, not exclusive held open descriptor.
Named private temp dirs reduce unrelated-user interference but do not protect
against malicious same-account replacement. No insecure linkat/renameatx_np
fallback; return unsupported BEFORE creating child directory/output.

## Important limits versus Windows

Windows proof pins handles without delete sharing, whereas POSIX open
directory fds do not stop rename of directory/ancestor. Rechecking pathname
before/after cannot provide a general atomic condition "directory still at
this pathname"; the actual operation remains relative to the approved pinned
object identity. An external rename may move the approved object. If a
post-publication path disagreement occurs report committed/uncertain without
auto-repeat/delete. Full namespace parity requires a stronger supported OS
isolation/ownership contract or a user-approved identity-bound semantics
change; don't claim it. Directory ACLs (especially macOS ACLs, Linux extended
ACLs and mount/network/device types), filesystem support, same-account
mutation, macOS Unicode normalization, local vs remote FS, directory fsync
and power-loss durable recovery must be verified before shipping.
The current Windows-safe output adapter remains unchanged. This source is
not integrated, is not a new permission, and does not expose a production ABI.

## Synthetic test coverage to run

Root path/identity refusal, symlink/case canonical checks, wrong ID, malformed
name, size, consent before mkdir, same-path root substitution, group/world
writable root/child rejection, symlink/file child, existing hardlink/symlink
target, no overwrite, exact content/0600, workflow JSON, no named temp,
same-name concurrent writes only one succeeds. macOS only guard/refusal
checks. Additional real OS tests needed: no descriptor leaks, failure
injection/disk-full, interruption/crash/fsync, direct vs procfs Linux path,
actual NPFS/SMB/NFS rejection, directory movement races and kernel API
availability. No POSIX runtime results are claimed from Windows.
