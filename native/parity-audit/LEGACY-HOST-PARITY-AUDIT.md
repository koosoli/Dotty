# Dotty Blood.16 legacy host versus native Preview 2.2.1 audit

Baseline `e43a28d:app/main.cjs`, exact compiled hotfix source `dist/agent-preview221-hotfix` (host SHA6A315CC7FE4D638388FFA53FD44291459BC779C0AC61FD3C0052B552EADDFDEA, 91 exports). This is a conservative function-by-function host audit, not a percent-complete claim. `exact` is only a bounded verified counterpart, `partial` has actual host wiring but not full old semantics/live acceptance, `missing` includes safely disabled or synthetic-only, `regressed` is known behavioral/privacy change. No account data read; no live preview launched. Scene/UI agents separately own detailed protocol and render audit.

Function counts: 4 exact, 46 missing, 25 partial, 5 regressed.

| Blood.16 line / function | Status | Native counterpart | Evidence / gap |
|---|---|---|---|
| 19 `readPrefs` | missing | preview-main:248 initialize_local reads fixed display seed; native-settings validator exists; Preview23 private store staged separately | No recovery/migration or durable normal prefs in 22.1. |
| 20 `savePrefs` | missing | preview-main:268 accept_approval/resize_avatar changes CosmeticSettings in memory | No durable write in tested 22.1; private settings next. |
| 21 `trySave` | missing | none in 22.1 | No verified persistence/error handling. |
| 22 `debounceSave` | missing | none in 22.1 | Geometry save debounce absent. |
| 24 `snapshot` | regressed | local-panel:102 PanelState / :134 synchronize | Raw reply despite showText=false; no unread/read lifecycle; streaming seq increments, old history retained; fix before broader release. |
| 26 `publish` | partial | preview-main:255 synchronize_local; local-preview-port publish | Exact bound local JSON channel synthetic; presentation semantics incomplete. |
| 27 `change` | missing | PanelState seed state; runtime transition ABI exists | Production host does not apply old transition/pose lifecycle. |
| 28 `clearBadge` | missing | local-ui-bridge:90 markRead=noop | Unread/newReply remain zero; no verified read action. |
| 29 `clamp` | partial | preview-placement clampAnchor/outerAtAnchor, preview-main:205 move_avatar | Synthetic monitor/anchor checks; actual multi-monitor and external windows unverified. |
| 30 `baseSize` | exact | preview-placement base(size,dpi), native avatar geometry ABI | Logical sizing/source exact idle135+hover PBGRA at 96/144; arbitrary unsupported visual keys fallback. |
| 31 `panelZoom` | partial | local-preview-port bounds + native monitor DPI | Source 135 geometry hidden pass; all zoom/DPI states not proven. |
| 32 `anchor` | partial | preview-main:248 initialize_local docks from monitor; :205 move_avatar | Default dock/anchor; stored x/y not retained across launch. |
| 33 `effectivePanelDimensions` | partial | preview-placement logicalPanel; preview-main:221 resize_panel | Manual sizes session only; no adaptive fitBubble parity. |
| 34 `avatarBounds` | partial | preview-main:126 place_local / :317 collapse | Source exact collapsed/chat dimensions, owner transition hidden; live monitors/edge behavior unverified. |
| 36 `layout` | partial | preview-main:230 layout, :126 place_local/:148 poll_layout | 22.1 bounded prearm/epoch hotfix actual hidden reuse; no original animated resize/fade behavior. |
| 39 `rememberAnchor` | missing | collapsed_pos_ in process memory | No durable coordinates. |
| 40 `drag` | partial | preview-main:205 move_avatar; native tap WndProc capture after movement; local typed drag | Negative-coordinate fixture; actual pointer/monitor move user validation pending. |
| 41 `resizePanel` | partial | preview-main:221 resize_panel; source hit plan | Session-only overrides; no durable manualBubble/adaptive behavior. |
| 42 `resizeAvatar` | partial | preview-main:213 resize_avatar Blood resize policy | Size clamps and right anchor; no durable in 22.1; arbitrary native key fallback DComp. |
| 43 `beside` | partial | preview-placement outerAtAnchor; setup_surface separate official | Official side placement/chatSizes not faithful; compact panels source geometry verified. |
| 44 `localOptions` | exact | local-preview-port install/permission hooks, closed 9 mapped UI assets | WebView2 no Node/host objects, default-deny, main-frame local scope; synthetic passed; package shape fixed 22.1. |
| 45 `lockLocal` | exact | local-preview-port local_resource/navigation/frame/newwindow/download policy | Only explicit top-level local origin and exact closed resources; no remote UI content; hidden test passed. |
| 47 `protectedDialog` | partial | preview-main:266 inline_approval/:268 accept_approval; ApprovalStripGate | Owned button one-use; old dialog lifecycle/focus/protected file/export flows not complete. |
| 51 `onAvatarBlur` | missing | composition-surface focus/capture handlers; no old dismiss policy | No blur-based dismissal respecting draft/hover/modal. |
| 62 `createAvatar` | partial | preview-main:248 initialize_local/:317 collapse; PreviewVisualHost | Native exact German135 idle/hover; actual 22.1 hidden taps and real same-controller DComp panels; live transparency/user visual pending. |
| 63 `setPanel` | partial | preview-main:291 local_panel/:179 show_ready_local | Native actual hidden Chat→Settings→Brain→Coding→Chat passes. Original timeout, unread, focus, history scope incomplete. |
| 64 `external` | missing | preview-policy allowed_official_navigation denies arbitrary external | No explicit vetted external browser handoff; old supported user links; do not broaden arbitrary navigation silently. |
| 65 `guardRemote` | partial | preview-main:382 attach_controller; preview-policy:14 | Top-level direct ChatGPT/auth only, denied popups/permissions/download; stricter, federated login compatibility untested. |
| 66 `chatBounds` | partial | setup_surface separate host window, fixed dimensions | Small/medium/large official chat placement not implemented. |
| 67 `sameTarget` | partial | preview-main:91 exact; coordinator:89 source_matches; preview-policy selected_route | Verified canonical selected ID and actual bound URL/owner generation, stronger than legacy; actual account route still not proven. |
| 68 `createChat` | partial | preview-main:404 open_controller/:382 attach_controller | Named dedicated normal official profile, lazy user Connect only; no imported cookies. Actual login/federated flows untested. |
| 78 `showChat` | partial | preview-main:235 show_official/:109 setup_surface | Explicit official setup view; focus policy and external preference missing; no actual account test. |
| 79 `toggle` | regressed | preview-main:329 visual_intent Chat opens chat; close path local panel none | Original unread→reply, peek→reply and same-toggle behavior absent. |
| 80 `armReplyTimeout` | missing | local-ui-bridge panelActivity noop, no timeout controller | Need exact editing/hover/attachment/call/dictation-aware fade timers. |
| 81 `localDraftPresent` | partial | local-panel draft_status + preview-main local_draft_ | Typed presence only; close guard partial, no old per-panel blur/fade semantics. |
| 82 `showBubble` | missing | PanelState current reply text; original local renderer | No lifecycle for accepted new reply, explicit/auto/peek/force/hint/timeout. |
| 83 `dismissBubble` | missing | local-ui-bridge dismiss=noop | No original dismiss lifecycle. |
| 84 `preview` | missing | local-ui-bridge preview no-op/denied; synthetic source fixtures only | No actual preview speech bubble control. |
| 85 `addCodeLog` | missing | coding UI exists, state seed empty | No live coding log. |
| 142 `chooseFolder` | missing | LocalOp project_folder denied; synthetic service-dispatch policy only | No actual native folder picker/workspace permission. |
| 143 `attachmentList` | missing | LocalOp unsupported_attachment; empty state | No actual selected local list in 22.1. Typed 92 adapter separately proved. |
| 144 `chooseAttachments` | missing | local-ui-bridge unsupported-file | Native picker/export host gated; no paths exposed. |
| 167 `removeAttachment` | missing | local-ui-bridge attachment no-op/denied | No actual chip lifecycle. |
| 168 `uploadSelected` | missing | coordinator:142 selection/:146 transfer, transport:178 Transfer synthetic only | Actual official upload/CDP not wired; no retry allowed. |
| 169 `sendText` | partial | preview-main:340 process_local/:268 accept_approval/:421 start, coordinator:154/:226 | Actual hidden send fixture; live account unverified. Extra native approval max1000 visible chars vs old 8000, no attachments/coding mode. |
| 197 `saveBrain` | missing | brain_state returns presets; brain_save denied | No persisted user Brain/system prompt integration. |
| 198 `handoffBrain` | missing | brain_share denied | No explicit share/handoff. |
| 199 `tryVoice` | missing | voice permission/mic coordinator pure proof only; preview denied | No actual OpenAI voice call. |
| 202 `stopSpeech` | missing | native platform audio modules synthetic only | No live playback stop. |
| 207 `localRead` | missing | native TTS session/WASAPI source separately tested synthetic | No physical playback backend in host. |
| 221 `openVoice` | missing | visual Voice opens chat; LocalOp voice denied | No actual call or mic; preserve deny until explicit real device approval. |
| 222 `voiceSettings` | missing | LocalOp voice_settings denied | No actual official voice settings navigation. |
| 223 `readAloud` | missing | local read-aloud denied; platform pure/audio fixtures | No auto/manual read aloud actual. |
| 230 `stopVision` | missing | vision bridge denied | No active capture to stop. |
| 231 `openVision` | missing | visual Vision opens chat, renderer vision denied | No capture chooser. |
| 232 `listSources` | missing | none in actual host | No source listing; privacy preserved. |
| 233 `chooseSource` | missing | none | No approved capture scope. |
| 234 `visionPermissions` | missing | WebView permission default deny | Native capture denied; do not weaken actual permission policy. |
| 236 `readyCapture` | missing | none | No capture state. |
| 237 `shareCapture` | missing | none | No actual explicit still upload/clipboard. |
| 242 `eligibleMic` | partial | permission_policy default deny, native mic gate source | Verified synthetic exact trust; actual privilege disabled, not parity. |
| 249 `permissions` | partial | preview-main:382 attach_controller + local permission hooks | Actual named profile audit/deny default; remembered call consent and physical calls missing. |
| 281 `sleepNow` | missing | shell pure sleep gate fixture; local-ui-bridge sleepNow=deny | Production explicit safe release/reconnect not wired. |
| 282 `schedulePoll` | partial | preview-main:426 timer 200ms owner timer; 3s read / 20s idle | Original configured active/idle adaptive schedule and observer activation absent. |
| 283 `ensureObserver` | missing | coordinator:282 signal & observe synthetic fixture only | Production host does not register/consume exact observer; polling only. |
| 285 `openShortcutChat` | missing | shell/hotkey pure fixtures; owner second instance wake only | No actual global chat shortcut. |
| 286 `activateShortcuts` | missing | platform native shortcut/chord policy synthetic | No actual registration/conflict/voice shortcut. |
| 287 `applyPrefs` | partial | preview-cosmetic CosmeticSettings + owner approval only | 23 cosmetic allowlist session only; startup/audio/shortcut/timeout/root/Brain excluded; no durable save. |
| 289 `checkReplies` | regressed | preview-main:367 render_status; local-panel:134 synchronize | Privacy/showText, dedupe/baseline/new reply, busy/working pose, unread/card gating, auto bubble/auto-read history incomplete. |
| 330 `readReplyImage` | missing | LocalImageDelivery exact bounded fixture; production LocalOp reply_image returns null | Read-only current image adapter staged next, capture remains denied. |
| 348 `viewReplyImage` | missing | original image UI + hidden PNG modal fixture | No live current reply image wired. |
| 353 `exportAction` | missing | native bound batch/export service synthetic verified; actual menu absent | No actual native document/image recipe export or live output permission. |
| 441 `pinAction` | missing | no actual pinboard native host | No persisted pinned outputs. |
| 481 `outputMenu` | missing | native visual Menu maps Settings only | No original export/pin menu. |
| 503 `menu` | regressed | preview-main:329 Menu opens settings | Old menu version, full actions, preview/sleep/hide/quit unavailable as menu. 22.1 seed version fixed. |
| 506 `stopRecording` | missing | mic/dictation default deny | No active recording. |
| 508 `dictate` | missing | LocalOp dictate returns engine unavailable | No physical Windows dictation; draft-only platform fixture not actual. |
| 532 `fitBubble` | missing | local-ui-bridge:90 fitBubble=noop | No adaptive measured height/sequence/source guard in actual host. |
| 534 `refreshHistory` | regressed | preview-main:257 finish_local panel history; local-panel:154 set_history | Read fixture passes, but history retained outside panel and route/gen. Need clear/reject stale on scope transition. |
| 535 `own` | exact | local-panel:18 LocalBoundary/:41 receive; exact local top source/controller/owner/gen | Strict owner-only local message boundary actual hidden tested; no page-supplied trusted identities. |

## IPC and event surface (every production legacy binding)

| Legacy line / binding | Status | Native path / limitation |
|---|---|---|
| 89 `dotty:cancel-local` | missing | coding UI exists, state seed empty |
| 90 `dotty:local-check` | missing | LocalOp project_folder denied; synthetic service-dispatch policy only |
| 146 `dotty:png-preview` | missing | local-ui-bridge unsupported-file |
| 547 `dotty:mark-read` | missing | local-ui-bridge:90 markRead=noop |
| 547 `dotty:fit-bubble` | missing | local-ui-bridge:90 fitBubble=noop |
| 547 `dotty:panel-activity` | missing | local-ui-bridge panelActivity noop, no timeout controller |
| 547 `dotty:panel` | partial | preview-main:291 local_panel/:179 show_ready_local |
| 547 `dotty:send-text` | partial | preview-main:340 process_local/:268 accept_approval/:421 start, coordinator:154/:226 |
| 547 `dotty:choose-attachments` | missing | local-ui-bridge unsupported-file |
| 547 `dotty:remove-attachment` | missing | local-ui-bridge attachment no-op/denied |
| 547 `dotty:choose-folder` | missing | LocalOp project_folder denied; synthetic service-dispatch policy only |
| 547 `dotty:drag` | partial | preview-main:205 move_avatar; native tap WndProc capture after movement; local typed drag |
| 547 `dotty:resize-panel` | partial | preview-main:221 resize_panel; source hit plan |
| 547 `dotty:resize-avatar` | partial | preview-main:213 resize_avatar Blood resize policy |
| 547 `dotty:sleep-now` | missing | shell pure sleep gate fixture; local-ui-bridge sleepNow=deny |
| 547 `dotty:close` | partial | preview-main:436 WM_CLOSE guarded review; no tray close/reopen parity |
| 548 `dotty:brain-state` | partial | Actual preset/Brain UI read bounded; text editing/storage denied |
| 548 `dotty:save-brain` | missing | brain_state returns presets; brain_save denied |
| 548 `dotty:share-brain` | missing | brain_share denied |
| 548 `dotty:voice-settings` | missing | LocalOp voice_settings denied |
| 549 `dotty:language` | partial | LocalOp choice strict exact card ID/label + one-use approval, hidden proof; live choice unverified |
| 560 `dotty:sample` | missing | native TTS session/WASAPI source separately tested synthetic |
| 566 `dotty:voices` | missing | native TTS session/WASAPI source separately tested synthetic |
| 567 `dotty:toggle-auto` | missing | local read-aloud denied; platform pure/audio fixtures |
| 574 `dotty:stop-speech` | missing | native platform audio modules synthetic only |
| 578 `dotty:read-aloud` | missing | local read-aloud denied; platform pure/audio fixtures |
| 578 `dotty:voice` | missing | visual Voice opens chat; LocalOp voice denied |
| 578 `dotty:connect` | partial | preview-main:404 open_controller/:382 attach_controller |
| 583 `dotty:open-full` | partial | preview-main:235 show_official/:109 setup_surface |
| 584 `dotty:reply-image` | missing | LocalImageDelivery exact bounded fixture; production LocalOp reply_image returns null |
| 585 `dotty:vision` | missing | visual Vision opens chat, renderer vision denied |
| 585 `dotty:sources` | missing | none in actual host |
| 585 `dotty:select-source` | missing | none |
| 585 `dotty:capture-ready` | missing | none |
| 585 `dotty:share-capture` | missing | none |
| 585 `dotty:cancel-capture` | missing | vision bridge denied |
| 586 `dotty:menu` | regressed | preview-main:329 Menu opens settings |
| 586 `dotty:external` | missing | preview-policy allowed_official_navigation denies arbitrary external |
| 586 `dotty:dismiss` | missing | local-ui-bridge dismiss=noop |
| 586 `dotty:copy-reply` | missing | No actual owner-approved clipboard copy in production |
| 586 `dotty:preview` | missing | local-ui-bridge preview no-op/denied; synthetic source fixtures only |
| 586 `dotty:save` | partial | preview-cosmetic CosmeticSettings + owner approval only |
| 586 `dotty:stop-recording` | missing | mic/dictation default deny |
| 587 `dotty:dictate` | missing | LocalOp dictate returns engine unavailable |
| 587 `dotty:state` | regressed | PanelState actual UI snapshot, privacy/sequence/history gaps above |
| 588 `dotty:scene-raster` | missing | Separate native scene protocol/renderer synthetic; local UI nil |

## App lifetime and non-function bindings

| Legacy line / behavior | Status | Native counterpart / gap |
|---|---|---|
| 507 before-quit recording cancellation | missing | Native mic/capture not actual; shutdown controller only. |
| 536 web-contents-created partition remote guard | partial | attach_controller installs exact default-deny WebView hooks before navigation; external auth popups denied, no real login validation. |
| 537–546 app.whenReady, configured prefs/theme, permissions, createAvatar, shortcuts, tray, optional live diagnostics | partial | preview-main:467 run owner single instance and native visual; no durable prefs (22.1), native theme listener, tray/global shortcuts or genuine live diagnostics; no remote account automatically opened. |
| 1033 second-instance, will-quit, before-quit | partial | OwnerInstance acquire/request_primary, timer consumes wake; explicit quit with draft/active warning and owner handle close; lacks shortcuts/tray and full old settings flush. |
| 589 onward legacy smoke/selftests | proof only | Existing legacy synthetic tests remain oracle; 22.1 adds true hidden WndProc→actual host→same DComp lifecycle, not live presentation acceptance. |

## Priorities for the next preview

1. P0: panel opening hotfix already compiled, 14 actual hidden taps + two cancel tests; `--fixture` exit0 with 5 panel transitions through exact same controller. Actual user click/visibility still needs acceptance. Packager maps exact 9 files, licenses/resources outside.
2. P0: snapshot privacy (`showText=false`, reply image/card), history generation/panel scope, exact baseline/dedupe/new/stream/read state, correctly map actual busy/working/calling status; no animation claims from missing status.
3. P0: secure durable cosmetics and explicit exact selected-route hint after actual verified user Connect; no auto-connect, no copied cookies/profile. Validate actual official login and user-approved named account separately.
4. P1: preserve focus/toggle, actual idle/working/laptop/phone states, adaptive bubble/timeout/manual layout and durable x/y/panel sizes; test source geometry and exact actual host route.
5. P1: actual global shortcuts and tray/startup/hide/reopen, user-approved settings, multi-monitor/DPI tests. Native noactivate event/focus boundaries must remain explicit.
6. P1: connect read-only actual reply images, attachment/export typed gates, picker/IO explicitly user-approved; never mark synthetic policy success as actual file success.
7. P2: actual voice/dictation/TTS/vision, coding/terminal, workspace and export; preserve consent and no model/quota bypass. Independent fixtures do not establish live parity.

Critical distinction: the verified hotfix establishes hidden panel opening and source guard, not claim that every legacy capability is present. Current user-visible functional parity remains substantially incomplete.
