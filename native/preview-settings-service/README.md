# Native preview durable cosmetic settings service

Source-only integration seam; no changes to preview-main, installed app,
browser profile or actual user settings made in this experiment.

Copy only preview-app-root.c, preview-settings-service.hpp,
preview-settings-service-fixture.cpp, run-tests.ps1 and README.md. Reuse
the earlier private-settings-static.hpp direct declaration helper,
canonical native/private-settings, native/settings-lifecycle, native/settings-host,
native/atomic-io/prototype, native/bound-batch and native/export-service,
current generated runtime-core, and bridge's existing preview-cosmetic.hpp.
Do not duplicate IO functions, generated binary headers, fixtures or logs.

## Exact isolated storage namespace

Production caller resolves trusted OS LocalAppData ancestor with
SHGetKnownFolderPath, independently validates canonical path and process
owner, and supplies that exact path from privileged local host only.
Model/renderer/user message never supplies ancestor. The new native C TU
holds its exact identity and exclusively probes or creates a *fixed*
DottyNativePreviewPreferences child with protected owner+LocalSystem
ACL (exact inherited ACE flags, exact owner, no extra principals).
This is a distinct sibling from existing DottyNativePreview (which holds
OfficialWebView2NamedV2 and LocalPanelWebView2V2), and never opens or changes
those directories. No cookies, credentials, login state, browser files,
DPAPI pins, actual microphone grant, private instructions or old profile
migration. Within the new root use existing DottyPreviewSettings folder,
exclusive writer lock and immutable numbered JSON records. No symlink/
reparse, ACL repair, recursive create, arbitrary child, or overwrite.
Only exact absent status permits FILE_CREATE with trusted activation;
collision or weak existing ACL refuse, never open raced replacement.
Held ancestor+app root identities plus canonical path and app ACL verified
before/after persistence, and prior child/record ACL/identity validation
continues on each operation. This is not a sandbox against malicious
same-account admin or arbitrary ancestor substitution; trusted known-folder
anchor, no external path control, explicit native root lifecycle and
separate profile namespace are essential.

## Static linkage and narrow owner-thread API

Compile preview-app-root.c as the ONLY adapter TU: it includes private-settings.c,
which includes adapter.c. Add native/private-settings and native/atomic-io/prototype
include paths. Guard original adapter.c API definition with #ifndef API,
compile /DAPI= and same CRT as host (/MD tested). Link this object with existing
runtime-core.lib, windowsapp.lib, bcrypt.lib, kernel32.lib, ntdll.lib and advapi32.lib.
No separate settings/atomic DLL or PE exports, never expose raw C APIs as IPC.
Bridge uses exact native UI thread and owner; runtime Blood thread must be
entered before startup. Use monotonic GetTickCount64 time consistently.

    PreviewSettingsService(trustedLocalAppData, owner, now,
        validated_selected_route_predicate, trusted_display_seed,
        storage_activation, approved_rolling_retention=false)

Trusted seed is local built-in appearance data from native host, never old
profile or model-generated text. Filter with existing 23-key preview
cosmetics whitelist and safe_preview_snapshot first, normalize with existing
DPS1 Blood validator. Only first genuinely empty store with no interrupted
stage seeds one durable generation. Existing latest valid overrides seed;
corrupt/unknown/interrupted storage must not be automatically overwritten.
If activation or root fails, caller may retain session-only cosmetics, but
must explicitly disclose persistence disabled; never silently claim saved.

- cosmetics(owner): exact existing safe 23-key display values only; can
  restore existing CosmeticSettings view, but service is authoritative owner
  state after successful save. No device grant or protected fields returned.
- apply_cosmetics(owner,now,request,displayed,exact_native_approval): checks
  displayed values against current exact cosmetic model, applies original
  bridge's CosmeticSettings guard and existing protected normalization, then
  durable immutable write. Call only after native approval strip accepts exact
  approved request/current generation/source; no renderer grant authority.
  Failure keeps old current snapshot; never pretend persistence succeeded.
- route_hint(owner): validated route metadata for setup input label only.
  No navigation, auto Connect, account authority or remembered mic permission.
  connected_route(owner) is session-only and initially empty on restart.
- record_connection(owner,now,route,explicit_connect,remember): only after
  actual official bridge verified explicit Connect and validated exact selected
  route. No actual connection initiated by this service. If storage is blocked,
  official Connect result remains independent; mark settings not saved rather
  than block/repeat login or treat remembered hint as authorization.
- remember(owner,now,checked,exact_checkbox): explicit local checkbox action;
  checked requires current validated connected route; unchecked clears saved
  hint on successful generation write. No old hint recovery.
- disconnect/context_changed: revoke local generation context; disconnect
  doesn't implicitly delete remembered hint. generation() must synchronise
  native approval strip and pending local requests after any revision.
- storage_state(): ready, blocked, empty_seed_failed or needs_recovery.
  Outcome carries existing typed Transition changed/persisted/
  persistence_failed/uncertain/generation/native_status, storage status and
  explicit retention result. If root ACL changes after publication, mark
  uncertain/no saved claim. close(owner,now) disposes all owned state/handles.

set_rolling_retention(owner,enabled,exact_native_checkbox) establishes the
explicit local policy for this session; no deletion occurs when toggled.
The policy is session-local unless host can independently establish persisted
trusted approval. rolling_retention(owner) returns current explicit policy.
Approved rolling retention keeps newest three verified generations by pruning
only exact oldest after independently verified successful publish. It is
opt-in trusted local policy, not renderer setting, and disabled by default.
Without this policy bounded store stops at 8 records; expose explicit
maintenance UI rather than deleting silently. Corrupt oldest or interrupted
records may prevent pruning; never bypass. repair_older requires separately
explicit local choice of available older sequence, preserves corrupt newest,
never restores old hint. No arbitrary legacy allowlist in this service.

Service generation is private to settings/session, **not an export workspace
designation**. Root identity here describes the preference storage boundary
only. Future bound output services require independently selected workspace
owner ticket, not this internal settings directory.

## Reproduce

    ./run-tests.ps1 -Native <canonical-native-directory> -Runtime <compiled-current-runtime-core> -StaticHeader <private-settings-static.hpp> -CosmeticHeader <preview-cosmetic.hpp> -BuildDirectory <new-ignored-dist>

Single C + C++ fixture build with local pinned Blood 0.0.26 runtime, SDK
10.0.26100.0, clang-cl / MD and BLOOD_JOBS=1, Python only hidden fixture
launcher. All filesystem roots test-owned under new build directory. No real
profile, user settings, browser/cookie, device or live UI access.

Final build2 on current canonical 92-ABI runtime passed 46 actual assertions:
activation denial/absence, weak inherited app-root rejection, wrong root ID,
trusted seed values and decoded protected-field stripping, single writer,
root pin prevents rename, wrong owner/thread, exact displayed form + native
approval, protected input rejection, durable form update/generation, explicit
validated route remember, 10 successive durable updates with opt-in newest3
retention, restart prefs/route hint without auto connection, clear hint,
context invalidation, explicit retention checkbox/owner denial, actual ACL
downgrade refusal, and verified connection metadata remains live while blocked
storage never persists. Final namespace is
separate DottyNativePreviewPreferences to avoid existing WebView parent.
