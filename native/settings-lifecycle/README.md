# Native preview owner-thread settings lifecycle

Experimental source-only integration seam, no actual profile or app changes.
Manifest:
- README.md
- settings-lifecycle.hpp
- lifecycle-fixture.cpp
- run-tests.ps1

No DLL/EXE/LIB/OBJ/generated header, real profile/source settings, fixture
outputs, credentials, logs or SDKs. All test files were created only inside
fresh ignored synthetic roots; no real user folders, legacy app/profile
lookup, actual native picker, connection/browser, visible windows, installs
or Work/Codex. Node/Python are not runtime dependencies.

## Reproduction / tested

Windows x64, LLVM clang-cl, MSVC 14.44.35207, Windows SDK 10.0.26100.0
(C++/WinRT and Win32), verified unified runtime-core, native C++ settings,
private preview settings store and bound-batch/export headers. Dedicated
private-settings.dll compiled from verified atomic adapter source and
private native store, as in previous native/private-preview-settings proof.
Command:
    ./run-tests.ps1 -Runtime <verified-runtime-core-build-folder> -PrivateStoreSource <private-preview-settings-source-dir> -PrivateAdapter <verified-private-settings.dll> -NativeSettingsSource <native-settings-native-cpp-source-dir> -ExportHeader <unified-native-export-service.hpp> -BatchHeader <bound-batch.hpp> -BuildDirectory <new-ignored-build-dir>

Optional -Vc/-SdkVersion. Use only locally built verified dependencies.
BLOOD_JOBS=1, fresh build folder. Python only launches standalone compiled
native fixture hidden. No Python/Node bridge in runtime. **47 actual
synthetic tests passed** in lifecycle-build2: source allowlist, explicit
cosmetic migration, original bytes unchanged, same-byte source replacement
and altered-byte refusal, wrong owner/thread, forged/replay/expiry and
revision invalidation, route opt-in and no automatic connection, private
generation save/reopen, corrupt latest blocking transaction, validated live
session still revokes pending when hint save fails, explicit earlier repair
preserves corrupt record and bounded retention. No production preview
integration verified here.

## Preview integration seam

Lifecycle(owner, now_ms, mode, root Id, RouteValidator, LegacyReadApi,
vector<Text> trusted_legacy_roots, unique_ptr<PreviewSettingsStore> store={}).
One caller-owned privileged unified Blood ServiceState, owner/current
thread, monotonic generation, safe in-memory Snapshot. Initial state safe
English defaults or latest valid private normalized preview prefs. Remembered
route hint is separate metadata only; current URL default DOT_HOME and
connected_route none at every startup. Never auto-Connect from disk, even
valid hint. Pass empty legacy allowlist for ordinary preview; no legacy
source operations available. Store optional; safe in-memory preview works
without any file storage. Actual trusted app-owned root/store activation
as previously documented, not legacy profile.

- snapshot(owner), route_hint(owner), connected_route(owner),
  recovery_status(owner), generation(), migration_pending(). Observers get
  copies. No raw state exposed to renderer/webview/MCP.
- form(owner,now,raw_form_json,persist=true) uses native C++ exact protected
  normalization. If store active, persistence uses existing native
  PreviewSettingsStore.save, which performs pure Blood revise exactly once;
  generation sync via returned Transition (do not double-revise dispatcher).
  If save fails, current cosmetics remain prior; report persistence failed
  and uncertainty explicitly. Explicit volatile mode uses direct Blood
  revision and no store. No raw disk mic permission/grant.
- record_explicit_connection(owner,now,validated_route,explicit_connect,
  remember) is called only AFTER actual native bridge confirms exact
  explicit user Connect. It does not navigate. RouteValidator is trusted
  bridge selected_route gate; reject invalid or nonexplicit. Scope change
  revokes pending work and raw micApproved; record separately remembered
  route metadata only if explicit opt-in (or clear if unchecked). If actual
  connection already changed and hint persistence fails, still revise once
  (unless store already revised) and synchronize actual in-memory scope,
  retain previous persisted hint and report failure. This avoids stale
  export consent from old session. record_disconnect revokes and clears
  live route, does not auto-connect or discard previous hint.
- remember_route(owner,now,checked,explicit_checkbox) native local explicit
  checkbox; checked requires already validated explicitly connected route.
  Unchecked clears persisted hint if save succeeds; otherwise report failure,
  don't claim disk hint cleared. Hint on restart never authority.
- workspace(owner,now,validated_selected_path,mode,full_root_Id) only after
  trusted actual picker/known-folder validation; direct Blood reset_root,
  in-memory outputRoot only, no persistent arbitrary filesystem authority.
  Default mode1 resets outputRoot empty. context_changed(owner,now) revokes
  pending context/migration for route/reply/source/nav/focus revision.
- generations(owner) returns bounded metadata; repair_older(owner,now,seq,
  explicit_recovery) writes new immutable safe record via previous store
  preserving corrupt latest, clears route hint, restores benign state but
  preserves actual current connected route and currently authorized root/
  private brain/voice/geometry; never restores old mic grant. prune_oldest
  only under explicit retention choice; private store verifies newest and
  exact oldest read-bound identity and keeps at least latest three. No
  automatic deletion. close revokes and releases store on native owner
  thread.
- Transition {changed,persisted,persistence_failed,uncertain,generation,
  native_status}; report distinction instead of silently claiming success.
  Service state is owned by lifecycle. trusted_state(owner) only for
  actual privileged dispatch; inaccessible during migration modal.
  Native UI must synchronize generation and release its pending output/
  picker handles after any revision; no remote handle/boolean/nonce API.
  Actual HWND, gesture, OS permission and connection validation stay in
  trusted native bridge. Real modal timer/close cleanup remains required.

## Explicit cosmetic migration only

No legacy profile discovery, no automatic import. Trusted host may supply
at most two exact canonical **allowlisted legacy app roots** derived from
approved product path, not arbitrary renderer/model-selected directories.
Normal preview passes empty allowlist. prepare_migration(owner,now,source,
explicit_local_source,nonce128) accepts only the exact root + literal
dotty-settings.json at an allowlisted root, explicit trusted native gesture
and no other pending picker/export. Host cryptographic nonzero nonce, serial,
generation and expiry bound to immutable migration review. Uses dedicated
existing read-only native project capability: no mkdir/writes, root
canonical full identity, relative fixed leaf only, nofollow/single-link
regular file and <=256KiB strict UTF8, full file identity. Refuses malformed
JSON, oversized/unsupported input or source lacking known cosmetic fields.
Original bytes only in private bounded in-memory snapshot; no file content
or secret logging. No other old files, cookies, browser/auth store or
encrypted pins accessed.

Preview review contains known cosmetic candidate and source identity/digest
metadata; never show/raw-copy legacy private instructions, URL, workspace,
machine voice, mic grant, cookies or pins. Only explicit approved legacy
cosmetic fields can transfer: name, language, UI/character/theme/chat size,
bubble/sound options, size/volume/bubble timeouts, animation/hover/greeting/
topmost/popups/badge/sound and display control visibility. No imported old
coordinates/panel dimensions/global shortcut registration/startup,
alwaysExternal, vision/attachment, speech auto-read, rememberMic or actual
mic grant, localVoice, brainText, URL/outputRoot. Current trusted session and
private state remain unaffected. Normalized defaults apply to absent
cosmetic fields and exact proposed values shown before approval.

approve_migration exact token + owner/thread/current generation/time,
accepted only from trusted native local dialog; consumes before any apply.
Reopens canonical allowlisted root and compares full root/source identity
and hash/exact bytes via held read-only root. Changed bytes, same-byte
replacement, expired/forged/replayed or revoked context refuses; no writes to
legacy source ever. Current settings revision and same private immutable
store apply gate commit safe cosmetic candidate, no route hint imported;
existing remembered route metadata preserved only under its previously
trusted opt-in. User sees explicit preview/recovery/failed save, no silent
migration. Never opt into actual legacy source path until native UI presents
explicit migration approval, path/ACL and rollback policy verified.

## Canonical staging dependencies

- native/atomic-io: verified bound output/read-only project adapter and
  tests; existing C helper source reused by private preview settings DLL.
- native/settings: pure Blood DPS1 validator + old JS reference/oracle; native
  C++ adapter under native/settings/native-cpp to avoid file collisions.
- native/service-blood: pure state compiled into single unified runtime-core.
- native/export-service: unified export header; native/bound-batch: shared
  bound publication header and verified native batch fixture.
- native/private-preview-settings: dedicated ACL/lock/generation module
  depends on those native runtime/source modules.
- native/preview-settings-lifecycle: this owner-thread seam depends on
  private store and same unified runtime/native settings headers, not
  previous Python fixture or Node at runtime. Actual preview integration
  separately staged; pixel-first preview and genuine Connect verification
  should not be delayed by optional persistence/migration.
