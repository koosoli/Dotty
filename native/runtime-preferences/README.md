# Native additional runtime preference capability and persistence seam

Source only, no user settings/profile/UI touched. Do not mark any capability
supported simply because this module or a fake fixture exists. Preview23
current integration remains 23 appearance fields + durable size/route hint;
the bridge explicitly reported no actual poll/eco/alwaysExternal/shortcut/
startup runtime integration or verified geometry persistence, timer/fade
host work underway. This module is the next narrow host seam only.

Copy runtime-preferences.hpp, runtime-geometry-shortcuts.hpp,
runtime-update.fragment.hpp, service-runtime.fragment.hpp, runtime-preferences-fixture.cpp, run-tests.ps1
and README.md. Reuse existing canonical native settings/lifecycle/private
storage/static adapter and preview-placement.hpp; do not duplicate data model,
protected storage or geometry engine. Insert small fragment method inside
Lifecycle immediately before record_explicit_connection, in trusted host
class (never exposed as IPC). Existing Lifecycle.form and private storage
methods remain unchanged. The new method preserves actual route, Brain,
voice identifier, workspace and mic consent fields; geometry only changes
coordinates/panels; regular form never changes geometry.

## 51-field capability state

Every normalized old field enumerated exactly once (25 bool + 7 numeric +
9 enum + 7 text + panelSizes,x,y). startup separately listed unavailable.
Default all actual effect bits false. Host may explicitly set nonprotected
field as durable only after its actual effect implementation has been
verified; session-only possible when effect exists but persistence unavailable.
Do not enable using schema/core/kernel/fixture evidence alone. Protected
url, brainText, outputRoot, localVoice, micApproved, rememberMic are separate
authority: route verified bridge, encrypted own Brain, trusted picker/root,
provider selection / exact protected microphone consent, not generic raw
form. Geometry x/y/panelSizes are trusted geometry-owned values only, never
renderer absolute coords. describe() returns metadata for all 51 and
startup (durable/session-only/geometry-owned/separate-authority/unavailable);
use actual UI to disable/label unsupported controls instead of pretend save.
Actual enableVision, audio, auto-read etc become capability bits only
after actual provider/effect and revocation path verified. Do not copy old
legacy grants, URL, Brain or local path to generic settings.

exposed(snapshot) removes protected texts and false mic flags from generic
settings response. plan_form checks displayed/current exact value of each
requested field, rejects changed unsupported/protected/geometry/unknown
fields, and uses existing exact form_update normalization. Unchanged
read-only fields may be accepted; startup=false tolerated as unsupported
fixed checkbox, startup=true denied. Existing preview cosmetic validator
must continue until actual extended capability UI deployed. apply_form
requires explicit exact native approval and two trusted actual host effect
callbacks: apply/verify entire candidate and rollback to prior state.
Storage commits only after verified effect. Failure rejects/rolls back;
if rollback cannot be verified mark effect_diverged, disable affected
controls and reconcile, no false save success. No actual OS effect
callbacks supplied by renderer. Fixture uses explicit fake effect callbacks
only to test transactional lifecycle against actual synthetic immutable
settings storage; not evidence of live timer/hotkey or other effects.

## Native geometry persistence seam

Use actual privileged host observed collapsed native physical coordinates
and logical raw panel size overrides after verified drag/resize gesture.
Native process DPI-aware screen coordinates may differ from old Electron
logical position, so no automatic migration of legacy x/y. On restart
restore saved anchor on currently nearest monitor work area, clamp via
existing native placement helper; otherwise primary dock fallback. Panel
raw logical overrides use exact original PANEL_SIZES and minima, max1100;
body/footer adds avatar height exactly once. resize_override clamps
deltas like old (100 units max), monitor work area/DPI and size. Native old
source had 1400 max panel height vs old persisted max1100; use canonical
1100 for persistence. GeometryDebounce 350ms old delay, latest observed
full geometry snapshot and current generation only, discard on revision.
persist_geometry only when actual geometry capability, trusted exact
native gesture and observed verified effect. No raw file path or coordinates
from model. If save fails, existing visible user drag remains session-only,
show unsaved state, no unexpected motion/rollback. Actual host must call
after verified geometry and restore panel overrides/start position on reopen;
fixture verifies real synthetic save/reopen only, no actual native window.

## Runtime policy and shortcut registration seam

- Direct existing unified Blood dotty_panel_seconds/can_fade/can_dismiss
  preserve all old panel timer/close blockers, actual owner timer lifecycle
  still handled by scene/bridge. No independent competing timer. Host maps
  actual editing/hover/attachments/send/dict/focus/dialog/call/review flags.
- next_poll exact old 750ms latestPending hidden, 1000ms working/request/
  call/auto-read, else bounded 2â€“5s user cadence; disabled if closed/sleep/
  quitting, allow explicit trusted internal delay. minimum_poll_interval
  mirrors old guard. Actual bridge scheduling needs adoption/test; no active
  status polling performed by this module.
- eco_sleep exact old >8min collapsed inactive checks plus conservative
  current exact official route/ready/verified-idle/no pending sends/draft/
  attachments/calls/reads/modal. Return eligibility only; actual bridge must
  close/pause official controller safely without losing user login or
  draft, and wake on user interaction. Do not enable eco until effect verified.
- shortcut_plan/pair reuse exact normalized old multi-modifier grammar,
  no single typing key, no Win+D, distinct chat/voice, modifier-only
  Control+Alt+Shift permitted only chat; key plans Windows MOD_NOREPEAT
  mapped to known VKs. ShortcutRegistry stage exact two fixed owned IDs,
  host must use verified native HWND/thread RegisterHotKey/
  UnregisterHotKey plus actual modifier-chord implementation. win32_shortcut_api() provides same-process/same-owner-thread RegisterHotKey and UnregisterHotKey wrappers restricted to two fixed IDs, with explicit close() cleanup; actual global calls never exercised by fixture. Roll back
  known registrations if new conflicts, mark unknown/diverged on uncertain
  remove/rollback. Fake callback fixture only; no actual global hook/key
  registration, focus or user shortcuts touched. Do not enable actual
  shortcut persistence until registrations and conflict/rollback verified.
  Startup/alwaysExternal are unavailable until independently actual native
  OS action implementations, not simulated by settings save.

## Integration API

Use trusted native host's single existing Lifecycle instance, not a second
settings snapshot service. Capabilities is per host reviewed effect set;
apply_form(lifecycle,...,request,displayed,approved,apply,rollback) and
persist_geometry(lifecycle,...observed,gesture,effectVerified) only from
privileged local host after exact current approval/owner generation, never
general renderer calls or old profile auto-migration. Existing
PreviewSettingsService may expose a narrowly scoped internal method that
invokes these helpers while keeping its app-root ACL health guard and single
lifecycle private; do not expose raw Lifecycle pointer as IPC. All
persistence should stay under existing verified preferences root and exact
protected record mechanism. On restore apply only values with actual
capabilities and explicitly verified current OS/security conditions, never
stored Boolean mic grant.

## Explicit legacy preference candidate

plan_legacy accepts only already explicitly approved bounded local source
contents. Import only present allowlisted cosmetic/timer keys that actual
capability marks durable; absent legacy fields preserve current values.
Exclude geometry/shortcuts/profile/route/Brain/root/mic/device authority.
Actual source file read, frozen root/file identity and digest, exact review
and verified host effects remain existing trusted native workflow.
No automatic user profile read or migration.

## Reproduce

    ./run-tests.ps1 -Native <canonical native dir> -Runtime <compiled current runtime-core> -StaticHeader <private-settings-static.hpp> -PlacementHeader <preview-placement.hpp> -BuildDirectory <new-ignored-dist>

Single C+C++ hidden synthetic fixture, pinned current Blood runtime,
Windows SDK 10.0.26100.0, clang-cl /MD, BLOOD_JOBS=1, no actual global
hotkeys, timer events, WebView, device, registry, user profile or installed
app. Runner inserts trusted runtime-update fragment into isolated copy of
canonical lifecycle, never edits shared source. Source-only integration
candidate; do not confuse test assertions with live feature support.

Optional bridge combined integration fragment service-runtime.fragment.hpp
adds only runtime_view/apply_runtime_form/restore_geometry/save_geometry
inside existing PreviewSettingsService with its existing private Lifecycle,
exact owner and before/after app-root ACL health guard. Include
runtime-geometry-shortcuts.hpp before the class and existing lifecycle
runtime_update method. The fragment exposes capability/render metadata, not
a raw Lifecycle pointer. It has not yet been compiled in the live bridge
combined host; separate fixture verifies the lower-level exact state/storage
seam. If app-root health changes after an otherwise committed setting
transition, existing service finish reports uncertain/no persisted claim;
UI must display this rather than trusting lower-level effect result alone.

Strict reviewed native form: changed scalar must be correct type, exact allowed enum/shortcut, integer in declared bounds. Legacy migration accepts valid scalar normalization, refuses malformed present allowlisted values and excludes all protected/unsupported fields. Persisted uncertain receipt after actual write is reported as divergence even after live rollback; subsequent runtime mutations suspended until trusted explicit reopen/reconciliation. Host must disable all related settings mutation paths while uncertain; legacy form adapter is not unified with this candidate yet.

Verified hidden fixture: PASS: 1,799 checks on pinned unified 92-export runtime, clang-cl /MD, hidden synthetic private settings root including actual save/reopen, real write with status-9 injected receipt, and typed invalid/legacy normalized parity. No actual provider, global hotkey, OS window, or account tests. Combined host service uncertainty fragment not exercised by this fixture.
