# Private native preview settings store (synthetic production-shaped proof)

Source-only manifest:
- README.md
- private-settings.c
- preview-settings-store.hpp
- test_private_settings.py
- preview-store-fixture.cpp
- run-tests.ps1

No DLL/EXE/LIB/OBJ/generated header, profile, fixture data, SDK, logs or keys.
No existing user settings, real application/profile directory, actual
picker/browser/UI, cookie/credential/encrypted-pin access or migration.
All write tests confined to explicit new ignored fixture roots.

## Reproduction and verification

Windows x64, LLVM clang-cl, MSVC 14.44.35207, Windows SDK 10.0.26100.0
(C++/WinRT and Win32 ACL APIs), direct unified runtime-core, verified native
bound-output adapter source (to reuse existing static nofollow/identity
helpers), existing native settings, unified export and bound-batch headers.
No Electron/Node/Python runtime in native C/C++ implementation. Python only
test harness and hidden launch; no Node in this test. Source-only test
command:

    ./run-tests.ps1 -Runtime <verified-runtime-core-build-folder> -AtomicSource <verified-bound-atomic-io/prototype/adapter.c> -NativeSettingsSource <verified-native-settings-source-dir> -ExportHeader <unified-native-export-service.hpp> -BatchHeader <bound-batch.hpp> -BuildDirectory <new-ignored-build-dir>

Optional -Vc/-SdkVersion for local versions. Verified build4: 26 actual
native Windows ACL/namespace/lock/generation/prune cases; 25 direct C++
unified Blood private settings store cases. Build/test isolated, all
synthetic. Latest generation recovery, explicit older repair and retention,
not actual user profile migration. Native ACL downgrade exercised with
Win32 Get/SetNamedSecurityInfo only on one synthetic generated file
(local PowerShell security module unavailable). No real user ACL accessed.

## Dedicated storage boundary

Trusted native host owns exact canonical **app-owned preview parent**, not
legacy profile, not Downloads/output workspace, and never path supplied by
renderer/model/MCP. This candidate does not locate/create any actual parent:
the host supplies an existing trusted private app-specific parent after
explicit local storage enablement, actual native path/owner policy and
rollback plan. Only fixed DottyPreviewSettings folder is probed relative
to pinned parent with existing Windows nofollow, exact canonical full
path and 24-byte volume/file ID helpers. Missing folder strictly FILE_CREATE
after trusted storage activation; collision after absence refuses. Existing
folder must have exact protected DACL, owner and canonical identity; no
ACL repair of untrusted preexisting object.

ACL: process TokenUser current user SID and LocalSystem SID only, explicit
FILE_ALL_ACCESS allow ACEs, protected DACL (inheritance disabled), owner
must match process user. Directory ACEs inheritable to children, generated
files separately created with own protected explicit ACEs, no group/world/
other principals or callback ACE. DACL owner/security verified by held
handle through GetSecurityInfo on directory, fixed lock, every generated
file and each write/read/prune boundary. System/user only, not a promise
against same-account malicious processes, administrator/kernel privileges
or external ACL modification. Explicit ACL mismatch fails closed without
changing existing ACL. Native scope no reparse/junction/remote/ADS, exact
path, full ID, regular nlink=1 files, bounded bytes. Same path substitution
and ancestor namespace limitations remain as underlying Windows adapter;
postcommit uncertainty reported as such, never assume rollback.

Single writer: fixed zero-length .writer.lock regular private file, open
with share=0, protected DACL/nlink/type/path verified and held for lifetime,
same process another instance refused. Existing lock after crash may be
opened again only if exact private zero-length file and no outstanding
handle. Writer lock serializes cooperating native instances, not all
malicious same-user code. Root/namespace/lock handles are private
non-copyable RAII; release on host teardown. Do not expose raw C exports,
handles, boolean consent, settings generations or filesystem capability
as public IPC. For shared native build, use existing adapter helpers and
hide probe-only unrelated legacy exports; test DLL includes adapter.c
to reuse verified helper logic, not duplicate in production.

## Immutable generation, recovery, bounded retention

Only fixed internal PreviewSettings-16-lowercase-hex-seq.json names, sequence
u64>0; internal writer builds from seq, no arbitrary names. Namespace
enumeration via pinned directory handle, validates exact regular private
generation entries and staged names, bounded 16 total entries, max8 committed
records, ascending sorted sequence, stale/unknown entries fail. Recognized
private interrupted temp separate, never considered committed and not
automatically deleted; no recursive operation. Writer creates private
exclusive temp, validates identity/ACL/nlink, writes exact <=256 KiB,
flushes data, same held handle nonreplace rename; postcheck status9 means
committed but uncertain, no automatic retry/delete. Never overwrite or
publish lower/duplicate sequence. Data flush verified, power-loss directory
metadata durability/fault injection remain unverified.

v2 immutable envelope contains exact canonical safe prefs JSON bytes
(encoded hex), u64 sequence string, SHA256 domain+sequence+length-prefixed
prefs/optional separate route hint. Record strict schema/digest, all 51
prefs fields and exact safe canonical normalized JSON rechecked. Digest
detects corruption only, not authentication/permission. Native list
validates ACL/identity/bounds; C++ recover_latest reads exact highest valid
record, reports empty/latest_ok/latest_corrupt/blocked, separate interrupted
stages count. Does not silently restore stale older state. Latest corruption
blocks normal append; explicit older generation recovery restores only safe
benign prefs, never old route hint. Explicit repair writes new immutable
highest+1, preserves corrupt original and older record, Blood service
revision gate before publication. ACL/namespace enumeration corruption
blocks rather than scanning arbitrary files. No old grants from any record.

Retention max8 protects memory/disk. No automatic deletion by this adapter.
Explicit trusted retention policy/user decision may prune only oldest of
>3 records, never latest three, after newest record content and exact
oldest record content verify. Native read_bound returns full file ID from
same held read, prune compares expected ID with same held DELETE file handle
plus private ACL/nlink, verifies oldest position, applies disposition through
that handle only. No path-based unlink. Failure preserves record; corrupt
oldest/latest refuses pruning; manual recovery remains gated. Test 8 limit,
explicit prune wrong ID/consent/newest refusal, preserve latest3 and new
generation after oldest prune. Preview may choose a transparent keep-last-3
policy only under explicit local app-owned storage policy, not delete
arbitrary legacy/user files. If limit reached without allowed retention,
report no save rather than overwrite.

## C++ API and protected state

PreviewSettingsStore(PrivateApi, trusted_app_root UTF16, owner uint64,
local_storage_activation bool, RouteValidator trusted canonical-route
validator). Constructor only on actual trusted native UI thread and explicit
app-owned storage activation, not remotely exposed. Uses pinned private
namespace and writer lock. Real preview host must validate policy and
Win32 actual HWND/thread; synthetic owner/thread checks in wrapper.
Libraries: unified runtime-core + Windows.Data.Json/windowsapp.lib + CNG
bcrypt.lib, actual dedicated Windows C/Win32 adapter. No Electron runtime.

migrate_non_sensitive(raw approved legacy UTF16) normalizes exact former
prefs then strips URL, outputRoot, brainText, localVoice, micApproved.
Never auto-read legacy profile; caller would need explicit user-approved
bounded legacy input and migration/rollback. Keeps benign appearance/
language/geometry/control preferences, rememberMic is a preference only
not grant. Stable-safe normalizes and strips again at save/read; reject
unsafe noncanonical payload even with recomputed checksum.

save(service_state, owner, monotonic_ms, snapshot, optional<Text> route_hint,
explicit_remember_route). Route hint is separate metadata only, generated
from current validated native route after explicit user checkbox consent,
never imported from old prefs/legacy and never used to authorize auto
Connect. When hint supplied, requires validator and explicit opt-in; when
no hint, record intentionally contains none. Actual bridge selected_route
validation and explicit native Connect still mandatory. Invalid hint on
read is ignored/flagged, benign preferences remain recoverable. Older
recovery always discards hint. No URL/route in persisted prefs itself
except default DOT_HOME, no cookie/credential/pin/browser state. Actual
mic grant always separate protected service and not restored from any disk
data. Preview-safe native prefs and native service revision alternatives
remain in earlier source. Save calls dotty_service_revise itself before
I/O, cancels pending outputs; native dispatcher must synchronize resulting
generation context and not separately revise same transaction. Failed
save leaves current record untouched; service generation may conservatively
advance, caller reports error. Save returns gate, native_status, sequence,
published, uncertain; no implicit retry even after code9.

recover_latest(owner) returns status, seq, interrupted, optional Record
{prefs,route_hint,route_hint_invalid}. recover_older(owner,seq,true)
requires explicit recovery selection; repair_from_older creates immutable
new record, no old route hint; prune_oldest requires explicit retention
policy and owner. No real profile migration, settings or browser access;
production safe app-owned root creation, display/actual storage enablement,
ACL/platform parity, crash/disk-full adversarial tests and exact preview
dispatch wiring remain required.
