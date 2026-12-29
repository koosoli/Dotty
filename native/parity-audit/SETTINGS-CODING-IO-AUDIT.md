# Blood.16 e43a28d → native-host function audit: settings / Brain / local IO / coding / diagnostics

Owner: docs slice. Read-only source comparison, no active user state/profile or
installed app inspected. Old baseline exact Git commit e43a28d ("Port typed
bounded media policy to Blood"). Native staged branch HEAD 5f27c1c at audit
start. Current functional comparison is Preview22 plus the Preview221 hotfix
source (panel-opening change, not feature parity); Preview23 persistence is
a separately prepared integration, NOT evidence of current installed
capability. No hidden fixture is counted as a user-facing feature.

Status: **EXACT-KERNEL** = verified exact/bounded computational parity only;
**PARTIAL** = functionality narrower/live or trusted adapter candidate;
**MISSING** = no actual runtime implementation; **REGRESSED** = old working
user-visible action denied or absent in native preview. Safety improvements
do not equal user functionality parity. Old line numbers below are from Git
show e43a28d:<file>, new line numbers from named native source (may shift after
current merges). The source paths are repository-relative unless labelled
Preview221/23 or scratch. No claim that every old feature had an actual live
test; distinguish old code and its tests from current operational evidence.

## 1. Settings, state, persistent appearance and local preferences

| Old file / line / function | Old behaviour | Native mapping / proof | Status + gap |
|---|---|---|---|
| app/preferences-reference.cjs:4–12 defaults, n, choice, clean; app/preferences.cjs:4–17 defaults/clean | 51 preference fields, exact clamps/enums/legacy defaults, shortcut normalization, persisted route/brain/root fields | native/settings-host/native-settings.hpp:17–44 Snapshot fields, 138–171 normalized/normalize, 178–185 DPS1 frame, 247–251 canonical JSON; native/settings/prototype typed validator and number kernels; 4,180 exact synthetic normalization/frame/JSON fixtures | EXACT-KERNEL only. Native UI currently exposes fewer fields; raw route/root/brain/legacy mic boolean deliberately no authority |
| app/main.cjs:14–19 separateProfile/configPath/readPrefs | Current app profile settings JSON, UTF8 BOM, legacy German default, size100→75 with missing language, old top→chatTop | native/settings-host/native-settings.hpp:138–171 legacy rules; native/settings-lifecycle/settings-lifecycle.hpp:174–205 bounded allowlisted explicit cosmetic migration, identity/hash recheck; 47 actual synthetic lifecycle tests | PARTIAL candidate. No automatic real old-profile migration, no actual existing prefs transferred. Native preview startup uses trusted seed, not old file |
| app/main.cjs:20–22 savePrefs/trySave/debounceSave; 1033 before-quit | Writes persisted preferences atomically via tmp rename, 350ms debounce, before-quit save | native/private-settings/private-settings.c and preview-settings-store.hpp:151 recover_latest, 169–193 save_impl/save; immutable versioned ACL-protected/no-overwrite storage, 26 C ACL+25 C++ recovery checks. native/private-settings-static direct link 47 checks. native/preview-settings-service/preview-settings-service.hpp:76–100 startup, 105–115 apply_cosmetics, 156 retention opt-in; 46 actual synthetic checks | REGRESSED in Preview221: session only. Preview23 candidate durable cosmetics + route hint only, separate preferences namespace. Existing real settings not proven persisted or migrated. Explicit latest-three retention only under approved policy; otherwise 8-record limit |
| app/main.cjs:24–26 snapshot/publish; app/avatar.js:45 populateSettings | State exposes all allowed 51 prefs except protected url/brain/root; startup availability; settings UI exact persisted values | Preview221 local-panel.cpp:112–116, 159–185; preview-cosmetic.hpp:6 23 fields, 17–27 normalize/apply; preview-main.cpp:222 startup seed, 243 local save | PARTIAL: 23 cosmetic fields only, actual physical sound/auto-read/grants forced off. UI still shows controls for unsupported fields; should explicitly disable/label, not pretend save |
| app/main.cjs:287–288 applyPrefs; app/settings.js:2–4; app/avatar.js:331–332 | Validates shortcuts/conflicts, protects current URL/brain/root/geometry/micApproved, stops audio on change, sets topmost, layout, startup, vision shut, unread, timers/eco/polling, saves full state | native/settings-host/native-settings.hpp:262–282 protected_form/form_update exact core; Preview221 preview-main.cpp:243, 312 native approval then CosmeticSettings 23-key merge. Preview23 settings service adapter transactional save and generation | PARTIAL/REGRESSED. Side-effect application incomplete; non-cosmetic settings refused; no full prefs parity. Cosmetic state tests not proof of actual operating behaviours |
| app/main.cjs:30–42 anchor/rememberAnchor/drag/resizePanel/resizeAvatar | Persistent x/y and per-panel width/height, display clamp, resize, 350ms debounce | Native placement/interaction, previous Blood geometry kernels, Preview221 preview-main.cpp:188 resizeAvatar session state; current prefs whitelist excludes coordinates/panelSizes | PARTIAL runtime geometry, REGRESSED durability. No persisted screen anchor or manual panel sizes. Preview23 only 23 cosmetics, still no position/panel persistence |
| app/main.cjs:286 activateShortcuts; app/shortcuts.cjs and chord-process.cjs | Default Ctrl+Alt+Shift chord after customization, configurable chat/voice shortcuts, conflict display, release/quit | Native gesture/host-controller/interaction candidates (UI slice details); settings-host shortcut grammar exact, neither shortcut field in preview-cosmetic whitelist | PARTIAL typed grammar/runtime hotkey candidates, REGRESSED customizable persisted hotkeys and conflict/UI parity |
| app/main.cjs:288 startup get/set, 25 canStartup/startup; app/avatar.js:45/332 | Windows login item enable/disable and persisted result UI | Preview221 preview-cosmetic.hpp:24 refuses startup=true; local-panel.cpp:182 unchanged only | REGRESSED: no actual native startup toggle |
| app/main.cjs:14–16 profile separate; 65–78 createChat/showChat; 1032 createOnRestart | Persistent dedicated Electron user session; previously selected verified Dot route stored in prefs and attempted on restart | Native separate named WebView profile user_data_folder(), Preview221 preview-main.cpp:24–31, 371–373 explicit Connect and session-only hint. Preview23 :212 remember next launch, :225 fill route hint, :235 checkbox, :395 begin; verified new private preferences service | PARTIAL/safety intentional. Old one-time login session depends on dedicated WebView's own cookies (not migrated). Hint must not auto Connect or authorize account/device. Preview23 integration/real reopen not yet installed verified |
| app/main.cjs:197 saveBrain and protected brainText | Saves own 8k editable instruction independently of public settings state | Native settings typed field exists but non_sensitive strips brainText, preview-cosmetic excludes | REGRESSED, no native private Brain draft store |
| app/main.cjs:569–572 toggleAuto; 560–566 sample/voices; app/avatar.js:331 sound preview | Persist auto-read; local selected voice, sampling/sound adjustment | Native audio/device agents own implementations; Preview221 local-panel.cpp:162 forces autoReadAloud/sound/clippySound false; preview-main.cpp:314 voices empty; 320 other ops deny | REGRESSED in live preview, typed preferences not actual audio. See platform audit |

### All 51 old preference fields accounted for (not just JSON keys)

23 live cosmetic whitelist (preview-cosmetic.hpp:6): theme, language, uiStyle,
avatarStyle, size, chatSize, bubbleTone, animations, hideToolsOnIdle, greeting,
avatarTop, chatTop, replyBubbles, adaptiveBubbles, autoPopup, showWhileOpen,
showText, badge, showVoice, showWrite, showBrain, showCoding, name.
Status: normalized/allowed appearance state; individual effects still require
actual visual/UI test (do not mark 23 live effects exact). Preview221 session
only; Preview23 persistence candidate.

28 residual fields:
- 10 bools: sound, clippySound, ecoMode, alwaysExternal, enableVision,
  attachScreenshot, readAloudButton, micApproved, rememberMic, autoReadAloud.
  Old settings/behaviour present; native typed schema yes, not approved
  live cosmetic fields. Device/speech/vision proofs separate, actual
  permission and audio operations denied. Legacy micApproved intentionally
  must not be migrated as a grant; exact protected consent pending.
- 6 numbers: replyVolume, timeout, peekTimeout, chatTimeout, pollSeconds,
  captureMax. Typed core normalization yes; no full live setting update or
  persistence. Some timer/geometry algorithms are native candidate, verify
  actual side effects separately.
- 3 enums: soundStyle, selectionHelp, speechEngine. Typed schema yes;
  non-cosmetic denied. Actual provider/selection behaviour missing/partial.
- 6 text fields: shortcutChat, shortcutVoice, url, brainText, localVoice,
  outputRoot. Only trusted explicit selected-route hint in Preview23;
  others not persisted/owned UI. No generic raw form authority.
- panelSizes, x, y (3): normalized/bounded in native schema; no preview
  persistence. Session geometry is not durable settings parity.
- startup (not a preference record field): old OS login-item control;
  currently rejected.
Exact semantic difference: old legacy default mic flag and URL restored by
prefs clean; native intentionally separates authority and must preserve
usability via explicit safe approvals, not blindly copy permission booleans.

## 2. Brain / presets

| Old file / line / function | Old behaviour | Native mapping / proof | Status + gap |
|---|---|---|---|
| app/presets.cjs:2–24 presets, englishPresets, instruction | Local DE/EN named templates including normal-chat protocols, trim/max8k instruction | Preview221 local-panel.cpp:117–122 typed preset table max16 entries, names/text bounds; local assets generated from original presets | PARTIAL display exact original table when generated from correct source; no independent live preset action test |
| app/avatar.js:20 loadBrain; 312 preset onchange/input; app/brain.js:1; app/brain.html:1 | Load own saved text and presets, select preset fills editable draft, edits clear preset | Preview221 local-ui-bridge.js:98 brainState, local-panel.cpp:117–122 brain returns presets and **empty text**; preview-main.cpp:313 only Brain-state admitted | PARTIAL editable UI/preset display; REGRESSED restoring saved instruction |
| app/main.cjs:197 saveBrain; 548 IPC save; app/avatar.js:313 | Local draft persisted, explicit user Save, no automatic send | native preview-settings-store.hpp:41–46 non_sensitive strips brainText; settings lifecycle excludes raw Brain; Preview221 preview-main.cpp:320 default denies brain_save | REGRESSED actual Save, no durable Brain store. Need separate private user-owned instruction record (not internal system prompt) and native exact Save/recovery |
| app/main.cjs:198 handoffBrain; 548 IPC share; app/avatar.js:314 | Prefix own instruction in ordinary chat and submit via same verified Dot path, no hidden system change | local-ui-bridge.js:98 native brain-share request, local-panel.cpp:66 validates 8k; Preview221 preview-main.cpp:320 default deny | REGRESSED real handoff. Implement separate exact reviewed ordinary message; old 8k limit differs from preview text send 1000 visible chars, do not silently truncate |
| app/brain.html:1 / brain.js:1 rules button | Explains original Dot Custom Rules and open official chat (separate UI path) | Preview official open supported; no evidence current Brain rule shortcut | PARTIAL. Keep distinction own draft vs internal prompt; no hidden instruction access |

## 3. Project folder, coding request, local patch / undo / check

| Old file / line / function | Old behaviour | Native mapping / proof | Status + gap |
|---|---|---|---|
| app/main.cjs:142 chooseFolder; 547 IPC; app/avatar.js:330 | User-selected actual directory, update folder label, clear undo when changed | native/picker Win32 COM branch compile-only (real branch never loaded), disabled ABI 4,800 tests; native/service-blood one-shot root selection; Preview221 local-panel.cpp:124–128 fixture_project synthetic label, preview-main.cpp:320 denies project_folder | REGRESSED. Actual native folder picker not installed/tested, no coding root |
| app/project-check.cjs:7–34 readSource | Absolute local root/file, no remote/ADS/nlink/path traversals, exact realpath, ≤256KiB strict UTF8/BOM/NUL, regular selected JS/CJS/MJS/TS/JSON source | native/atomic-io/prototype/adapter.c:301 project_open /352 project_read, held root+ancestors during read, full 24-byte IDs, strict bounded UTF8, no hardlink/reparse. 38 actual synthetic tests + FFI. native/patch-review/patch-review.hpp Root+held immediate parent, root/parent-relative reread | EXACT-ish bounded read semantics + stronger identity checks, deliberately more conservative path length/case/depth. PARTIAL not connected to actual picker/user-selected source |
| app/project-check.cjs:35–39 check | Node vm.Script syntax parse only, no execution/import | No native actual JS parser check; fixed synthetic coding worker and diagnostics fixture merely test lifecycle | MISSING parser/check parity. Do not equate synthetic exit0 with real syntax validation |
| app/coding-request.cjs:2–7 prepareCodingRequest | Default normal-chat bounded one dotty-patch request with explicit no Work/Codex/tool instruction; Work optional, folder path only opt-in | Preview221 local-ui-bridge.js:91 request coding-send; local-panel.cpp:68 schema; preview-main.cpp:320 deny. No trusted request builder/live equivalent yet | REGRESSED normal chat coding route and optional Work handoff. Old was not a quota bypass or autonomous command execution |
| app/main.cjs:169–179 sendText guard; 179–188 coding consent; 190–196 send/status | Exact official route/editor readiness; separate confirmation Work allowance or regular patch; folder disclosure checkbox default off; no repeated send; codingSession/log | Native regular text controller and approval only chat/reply, preview-main.cpp:309–310; coding-send default deny :320 | REGRESSED coding mode handoff/status, normal text alone not parity. Need bounded explicit folder consent and same original prompt generation |
| app/main.cjs:85 addCodeLog; 192 codingSession/codingStatus; app/avatar.js:219–222 | Up to20 timestamped updates, visible last12, status/log from actual Dot work | Panel fields/fixture only; preview-main text status not coding job/log. No live coding log | REGRESSED |
| app/project-actions.cjs:9–17 patchSpec | Parses exact dotty-patch object, raw max12k, schema v1 file, before/after <=900, no controls/bidi, target filename | native/patch-review/patch-review.hpp typed Spec validation (trusted parser must establish raw frame/key set), shared Blood dotty_patch_preview; scene parser owned elsewhere | PARTIAL kernel/typed validation. No actual current reply→typed patch host/selection dispatch |
| app/project-actions.cjs:18–26 review | readSource, exact file, immutable old/next/diff, private proof | native/patch-review/patch-review.hpp:66–95 reference+checked, 112–146 Gate select/prepare; direct Blood + independent exact UTF8 reference; full old/new digests, pinned parent/file, 243 synthetic checks | EXACT-KERNEL / PARTIAL real synthetic review, not live UI. Native fixes stale identity missed by JS |
| app/project-actions.cjs:27–47 apply | Independent original transform recompute; compare next/diff and reread current; temp same directory wx, fsync, rename over source, cleanup; old TOCTOU gap | native/patch-review/patch-review.hpp:161 apply returns apply_unsupported; 147 approve_copy returns bytes only, separate bound export approval required. Verified Windows exclusive handle blocks rename; in-place interruption exposes partial source NEWginal | REGRESSED actual original write. No Windows expected-file-ID CAS primitive established, don't call compare/read/ReplaceFileW atomic. Must design safe replacement/recovery or retain explicitly reviewed legacy semantics; proposed copy is not equivalent |
| app/project-actions.cjs:58–74 undoStack | LIFO max5, changes clear root change, separately reviewed inverse apply, pop on success | native/patch-review/patch-review.hpp:165 undo_unsupported, no actual committed source mutation | REGRESSED actual undo. Future inverse must bind exact committed new ID/hash/bytes, no stale overwrite |
| app/project-actions.cjs:48–57 argumentsFor; app/parse-input.cjs | Fixed native Node/JS engine args: JS/CJS --check, MJS --input-type=module --check, TS/JSON parse-input; 64MiB limit, no imports/execution | native/coding-job/coding-job.hpp:75–163 Runner only six **synthetic fixed worker** args, hash-pinned sibling, no user source input; 63 synthetic checks. Native core no actual JS/TS parser | MISSING actual language check or compile equivalent; not general terminal |
| app/project-actions.cjs:75–97 runCheck | exact selected bytes via stdin, approved executable/args/cwd, minimal env, 12s timeout, 2048 output each, cancel, sanitize controls, no shell | native/coding-job Runner approve:116, poll:145, cancel:157; actual Job Object tree reaping/limits/hash+identity, two 2048-byte streams; synthetic only | PARTIAL process primitive; no real source parse. Output-byte cap conservative vs old 2048 JS code units; production sanitizer/UTF8 parity pending |
| app/main.cjs:89–140 local-check/cancel-local IPC | actual selected file picker + protected default Cancel, reviewed check/patch/undo, cancellation, stale reply/target, actual progress/result | Preview221 local-ui-bridge.js:96 localCheck, cancelLocal denied; local-panel.cpp:67 action validation; preview-main.cpp:320 deny; native Gate/Runner synthetic only | REGRESSED entire functional local coding action surface. Restore separate local UI approval and exact selected file/route lifecycle, not fake success |

### Scope correction for future coding roadmap

Blood.16 did **not** implement arbitrary terminal/cargo/npm execution or full
autonomous compilation; local check was syntax-only with fixed arguments,
normal-chat patch proposal and user-approved write/undo. Native controlled
worker is feasibility for safe process ownership, not actual production
coding completion. A general build runner must separately review trusted
descriptor, argv/root/dependencies/environment/sandbox, side effects,
timeout/cancel and user consent; no arbitrary shell, no quota-bypass promise.
Do not report old/unsupported functionality as shipped.

## 4. File workspace, output and pins storage (format proof owned by image/scene)

| Old file / line / function | Old behaviour | Native mapping / proof | Status + gap |
|---|---|---|---|
| app/main.cjs:353–381 exportAction choose/reset; app/outputs.cjs:7–17 destination/directory | Select actual output workspace, default Downloads/Dotty, persist custom root, explicit reset, reject unsafe dir | native/atomic-io/prototype/adapter.c:285/289 default probe/create exact fixed child; native/service-blood 18,683 differential transitions; native/service-contract 42 synthetic; native/settings-lifecycle workspace metadata (not persisted); native/picker compile-only | PARTIAL secure synthetic root primitive; REGRESSED actual choose/reset and persisted custom root. Preference storage root is not export workspace and must not be reused |
| app/outputs.cjs:18–42 store/saveRecipe/publish | Publish uniquely named non-overwrite outputs/workflows to approved selected root | native/atomic-io/prototype/adapter.c:457/461 output probe/create, 478 publish_bound; same-directory held no-overwrite rename, exact IDs, partial/uncertain handling. native/bound-batch/bound-batch.hpp:103 Publisher/153 review/159 approve; 63 actual synthetic checks. | PARTIAL actual synthetic IO proof, no live export action/menu. Native stronger absent-vs-existing identity race refusal; not actual user Downloads demonstrated |
| app/main.cjs:382–437 exportAction frame/image/PDF/TXT/PPTX/XLSX/CSV | UI picks reply/source/formats, reviews selected target, transforms and publishes, then reveals saved file only verified | native/export-service/native-export-service.hpp + native/typed-export-host, shared Blood document/CSV/worksheet/slide/archive kernels, separate WebView2 PDF print, WIC/Skia image adapters + bound batch. Image/scene audit gives format specifics | PARTIAL source/proof; live Preview221 file actions denied (default). No actual user output, wrong to count codec existence as export parity |
| app/recipe.cjs:7–14 validate, 14–28 load, 28–76 workflow | validated local recipe, source selection, approved batch image processing, save/reuse and reveal | native export typed adapter + bound batch proof; actual synthetic generated doc/image batches tested | PARTIAL candidate only. No live recipe selection/reuse/workflow panel, no user files |
| app/main.cjs:441–479 pinAction; app/pins.cjs:6–46 createBoard/requireStorage/list/save/add/remove | Private encrypted Electron v1 pins, 12 unique ≤12k strings, exact remove, owner UI confirms | native/pins-dpapi prototype Windows DPAPI v2 kernel tested, **incompatible with Electron v1**; migration explicitly designed, no real old key/profile access. | REGRESSED actual board. Native protected storage candidate does not read or migrate existing v1, no live pin/add/delete UI. Must perform explicit authorised migration via old trusted host or leave locked v1, never silent empty board |
| app/main.cjs:481–502 outputMenu; 503 menu | Local files submenu, pin, exports, image/recipe, workspace choose/reset, sleep/hide/exit | Preview221 preview-main.cpp:292 menu maps directly to settings panel; no equivalent full menu entries/live actions | REGRESSED local file submenu and all actions. UI agent owns exact visual menu integration |
| app/main.cjs:535 own(e,windows), protectedDialog | Exact IPC sender main frame, modal context, workspace/root/file guards | Native local-panel.cpp request schema + isolated WebView local origin, ApprovalStripGate, service-blood private owner/generation; bound adapters only privileged host. | PARTIAL security boundary candidate; real picker modal, full feature-specific exact owner/route reviewed requests still not connected |

## 5. MCP diagnostics / live state / local automation

| Old file / line / function | Old behaviour | Native mapping / proof | Status + gap |
|---|---|---|---|
| tools/diagnostics.cjs:8–17 valid/server/stop; 18–38 dispatch auth/methods | Private stdio parent 64hex timing-safe auth, initialize+notification, ping/list/call only, optional tools list, no listener/network/file args | native/diagnostics -> diagnostics-unicode -> diagnostics-host Blood parser/kernel, Unicode/binary64 exact differential 14,955 semantic replies, CNG HMAC/CSPRNG, 32 fresh tokens | EXACT-KERNEL/protocol feasibility; PARTIAL candidate not released connected MCP endpoint. Parent-owned real bootstrap/channel lifecycle required |
| tools/diagnostics.cjs:40–42 dotty_info | Public version/platform, fixed Nano integrity + redacted actual live state | native/diagnostics-host typed synthetic heartbeat and fixed synthetic pack check, no real pack/user state; native audio pack agent separate | PARTIAL/REGRESSED actual public live diagnostics retrieval. No real user profile touched in fixtures |
| tools/diagnostics.cjs:43–46 dotty_fixture | Fixed German text segmentation test, no audio/network | native/diagnostics synthetic core exact fixed fixture 5 eligible parts, shared native speech kernel | EXACT-KERNEL fixed fixture. Not actual MCP deployment |
| tools/diagnostics.cjs:48–58 optional dotty_tests | Explicit trusted allow-offline-tests; actual fixed Node regression tests dot-bridge/project-check/protocol, one job, 15s, ignored output, exit/duration/ok and matching request cancellation | native/diagnostics-job synthetic pinned worker and native Job lifecycle (24 mixed reps, timeout, process reaping), host parser fake runner differential; NO actual app regression suite execution | PARTIAL job ownership, REGRESSED actual MCP test command. Test runner currently synthetic result only, never expose as real |
| tools/diagnostics.cjs:63–86 actual stdio process | authenticates env token then removes; bounded line stream, invalid JSON error, EOF cancel | native diagnostics pure transport/host prototypes, exact Unicode invalid stream/ID tests; no actual parent MCP launch/client wiring and no production package endpoint | REGRESSED actual diagnostic tool availability. Native runtime libraries not equivalent to MCP server |
| app/live.cjs:10–21 classify | Native Blood bits route/reason mapping, fallback pure | runtime-core dotty_live_classify; diagnostics-host typed synthetic heartbeat enum/age checks | EXACT-KERNEL; no production heartbeat writing/reading |
| app/live.cjs:22–35 read; 37–53 start; app/main.cjs:537–545 | Opt-in --live-diagnostics actual bounded 512-byte private heartbeat file dotty-live-v1.json, 4s publish, 12s expiry, cleanup on quit; no chat text | native/diagnostics-host fixture typed heartbeat 11999/12000ms boundary, no actual heartbeat file I/O. Preview221 package no actual MCP/diagnostic startup | REGRESSED real redacted heartbeat/status observability |
| Old tools surface overall | Diagnostics only, no arbitrary terminal/shell, no user profile/data extraction, explicit test opt-in | Native controlled coding job synthetic not exposed to MCP; no arbitrary commands accepted | Preserve old constraints. Any actual new automation/workspace execution separately user-authorized, no arbitrary model shell or implicit quota bypass |

## Prioritized restoration recommendation

1. Stabilise actual panel opening hotfix and verify full old visual UI controls,
   then **native preview persistence integration** (23 cosmetics + route
   hint) before adding more visible scope. Restore remaining safe prefs and
   actual effects (geometry, panel sizes, shortcuts, startup, timers) in
   bounded steps. Keep protected device/brain/root state separate.
2. Brain drafts and ordinary user-approved Brain handoff are next inexpensive
   UI parity slices. Create dedicated protected local instruction record;
   preserve old explicit save/send, do not read/internal rules or silently
   migrate private text. Keep exact 8k review semantics or explain limit.
3. Native trusted folder/file picker + normal-chat/optional Work coding
   handoff (review + disclosure checkbox) + real coding progress/log; this
   restores user-visible setup without enabling unsafe execution. Integrate
   verified patch review; explicitly label "proposed copy" until original
   atomic/undo design accepted. Actual syntax check still requires a genuine
   parser/worker, no synthetic success.
4. Integrate real selected workspace export pipeline and tests, pins separate
   migration. Then actual redacted live heartbeat and private diagnostic MCP
   process using real approved offline suite, not fixture response.
5. Native safety omissions are explicit blockers, not completed features.
   Do not default/promote native branch as replacement until old functional
   parity acceptance (or documented user-approved changes) and actual
   owner/device/profile checks have been performed. Preserve old Blood.16
   runnable baseline and all user data. No hidden test opening live windows.
