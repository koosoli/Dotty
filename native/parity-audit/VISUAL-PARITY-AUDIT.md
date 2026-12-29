# Dotty visual/interaction parity — e43a28d Blood.16 → canonical Preview22 5f27c1c

The original app/avatar.html, avatar.css, avatar.js, main.cjs and preload.cjs are byte-identical in Git (git diff e43a28d against these paths is empty). However the native host replaces Electron window/IPC/state behavior. Source preserved is NOT live feature parity. Preview22 was rejected by the user. Hidden/offscreen proofs never constitute visible acceptance. No user account/profile/desktop capture/live-window launch was used for this audit.

## Immediate blockers and regressions

| Issue | Legacy evidence | Native live cause | Status/fix |
|---|---|---|---|
| All chat/settings/brain windows refuse to open | main.cjs:62–63 createAvatar/setPanel | Final package mapped 12 UI files; local-preview-port.hpp:23 closed local_assets_ok accepts exactly 9. open():92 returns false before WebView initialization. Earlier hidden test used a filtered 9-file directory, hiding production packaging failure. | REGRESSED deterministic. Stage exactly 9 mapped UI files; place license/print/icon/other files outside virtual host mapping; test actual final distribution directory through LocalPreviewPort::open. |
| Native tap may be lost even after package fix | avatar.js:333–344 pointerdown/up | preview_visual.cpp unconditional SetCapture/GetCapture for every tap on WS_EX_NOACTIVATE surface, failure sends UnsupportedInput → owner default opens none. | Secondary regression risk: only best-effort capture after actual drag threshold; body/tool tap does not require foreground capture. Candidate agent-preview-native-tap-fix, actual production-WndProc hidden synthetic 14 taps + 2 canceled leaves prepared; not yet compiled. |
| Local panel initialization/resize race | main.cjs:36 layout / ready-to-show | preview-main.cpp:134–159 layout gate deadline; hidden composition viewport may not resize promptly, acknowledged by prior fixture which creates fresh pre-positioned chat WebView. Production reuses a controller and depends on async DOM viewport readiness. | PARTIAL, live unverified. Bridge/scene investigating real first-open owner lifecycle fixture, readiness latch + visible feedback rather than silent timeout. |
| Hearts gone / pet no longer animated | avatar.css:87–102, source hover pseudo-class, 3 original pixel hearts with 1.15s ease-out and 170/340ms delayed starts | preview_visual.cpp:125–175 swaps a single source frozen 300ms hover frame. Cannot reproduce rising/fading heart sequence, eye/ear motion, repeated leave/re-enter. | REGRESSED. Actual user hover/petting → same original DComp local source with real pointer relay, no invented icon; native exact idle only after actual source settled. |
| Busy laptop/call/joy/unread don't drive native collapsed | avatar.js:125–157, main.cjs:24/289–328, avatar.css:190–216/303/329+ | local-panel.cpp:134 sets busy/calling only; activityMode remains seed idle, pose seed0, no unread or hop update. preview-main.cpp:226 synchronizes local if opened, no native→DComp activity transition. | MISSING. Verified busy/working/pending facts → original activityMode, actual unread/hop epoch, call precedence, DComp while active. Source scheduler proof is test-only. |
| Original connected idle is animated, not pose0 | main.cjs:checkReplies assigns state=connected?(busy?1:2):0; Blood host-controller pose() maps state2→4; avatar.css:67/105–107 | exact_native_config requires pose0; model never updates state2/pose4. Source pose4 fixture shows infinite pixelBreathe 2.8s steps(2) and current t0 image differs from pose0 (first raw RGBA comparison: 2000 pixels at 96dpi / 3010 at 144dpi); 300ms hover matches pose0. | REGRESSED semantics. Do not alias pose4 to pose0. Keep connected idle DComp until exact 4 stepped plateaus plus real phase clock proven. New connected source fixture test-only. |
| No auto-expanded reply or correct unread | main.cjs:82, checkReplies new ID/first requested text, clearBadge:28 | local-panel sequence increments every changed text/image; never newReplyPending/unread/hop. No markRead IPC (bridge noop), no original autoPopup/source owner policy. | MISSING. Historical baseline not new; same-ID streaming never retriggers; actual new reply and trusted local read clear unread. Source renderer already has UI. |
| Original context menu gone | main.cjs:503 menu() (mini chat, last reply, voice, coding, brain, vision, official, choose dot, export/pin, preferences, preview, sleep, hide, quit) | preview_visual native right-click sends Menu → local_panel(settings); DComp bridge menu noop. | REGRESSED. Restore host-owned menu actions with explicitly unavailable entries for unported services. |
| Keyboard focus and typing | main.cjs:63 focus=true shows/focuses avatar, chatFocusEpoch; avatar.js:146–223, 270, 344 keyboard | preview-main.cpp:134–152 clears focus intent, DComp popup WM_MOUSEACTIVATE and mouse relay call MoveFocus on actual click. Hidden own-window probes do not prove real keyboard routing. | PARTIAL. Trusted click in source textarea must focus WebView; unsolicited bubble must not. Native tap opens compose with explicit focus intent, not arbitrary focus transfer. |
| Adaptive sizing/fade/peek timeout | main.cjs:33/80/82/533, avatar.js:55/346–347 | local-ui-bridge.js:90 fitBubble/panelActivity/markRead noop; preview-placement fixed defaults + manual sizes only; no original timeout state. | MISSING. Scene agent owns pure sizing; owner must wire measured source content, manual override and safe fade/timeout. |

## Full legacy visual function crosswalk (avatar.js)

Rows include source-preserved UI functions and host dependency. Data/remote implementation detail belongs to other agents, marked cross-scope. Source preserved means no UI code port needed, not live parity.

| Old file:line / function or handler | Current source / owner | Status |
|---|---|---|
| avatar.js:1–13 DOM helpers, EN/DE words, initial state | Original JS unchanged; local port fixed window.dotty facade | Source exact; live package mapping regressed until hotfix |
| :14 translate, :15 header, :16 currentLanguage | Original DOM, PanelState locale/preferences and CosmeticSettings | Source exact; DE hidden source verified; EN default |
| :17 messageFor, :18 status | Original feedback nodes; bridge reports denied capabilities | Source exact, behavior partial because operations unavailable |
| :19 openHistory | LocalOp::panel(history) owner approval guarded; original source history UI | Partial: authorized route, data proof separate; no live user confirmation |
| :19 openFromMascot | Original navigation.js for DComp; native HiddenFixtureHost::click calls Blood dotty_click_panel | Partial/regressed: native input.pending/hasReply never populated in actual presentCollapsed, so unread/last reply path can choose chat incorrectly; tap capture issue secondary |
| :19 switchPanel | LocalBoundary panel allowlist, preview-main local_panel/show_ready_local/place_local/poll_layout | Partial/regressed: production map whitelist and async hidden controller readiness |
| :20 loadBrain | Original presets UI; PanelState::brain returns preset labels/text and empty brain text | Partial: custom persisted brain text/save/share denied; source opening artwork available only DComp |
| :22 showShortcutStatus | Original UI + seed shortcutStatus empty | Missing live shortcut status/conflict/registration parity |
| :23 updateAvatarGallery, :25 sampleState | Original gallery and CSS preview; theme, visual style, avatar selectors | Source exact; DComp local only, native limited pinned subset |
| :34 loadVoices | LocalOp::voices returns empty array in Preview22 | Missing voice inventory/preview selection actual UI; backend proof separate |
| :45 populateSettings | Original form, preview-cosmetic.hpp 23 explicitly permitted fields | Partial: visual cosmetics accepted via native strip; other settings denied/seed-only; startup false; no private persistence in Preview22 (bridge candidate separately) |
| :47 playReplySound, :48 replyAudio | Original audio JS; local port mutes WebView; sound/clippySound forced false | Missing live sound/preview/volume/style behavior intentionally disabled; user wanted quiet default not permanent inability |
| :55 queueBubbleFit | Original measured Range/scrollHeight; bridge fitBubble:noop | Missing adaptive measured bubble geometry |
| :57 updateHistory | Original DOM; PanelState::set_history after approved route | Partial; data semantics separately audited |
| :77 renderLanguages | Original choices UI; owner exact card/request approval route | Partial; actual user choice not validated, explicit consent kept |
| :98 renderReplyMedia | Original image element; reply-image bridge bounded and sequence gate; Preview22 production default returns null | Partial/missing live image; image agent owns current candidate |
| :125 updateUnreadLabel | Original timer source, newReplyPending and unread remain false/0 in host | Regressed source label never gets genuine unread state |
| :134 animateHop | Original WAAPI 220–420ms, offsets based on scale; host hop null | Missing actual owner hop; 20 synthetic frame proofs and pure scheduler not live |
| :146–223 updateUI | Same original DOM/CSS, includes language, SVG variants, theme/scale, props, panels, visibility, cards, focus epoch, audio, history | Source exact; host state incomplete (busy/working/calling/unread/hop/pose/system dark, focus); real DComp source display blocked in Preview22 package |
| :224 formatSize, :233 addPreview, :248 renderAttachments | Original chips/previews; attachment bridge denied or synthetic fixture only | Source exact; data service live incomplete, cross-scope |
| :249 refreshSend, :250 attach, :252 send | Original compose event; owner approval text path; attachment/coding disabled | Partial; typing/focus, real personal Dot send still unaccepted |
| :253 explainSelection | Original selection help; bridge no actual service | Missing owner implementation |
| :270 connectForm, :271 event wiring | Original Enter/Shift+Enter/IME handling | Source exact; real WebView focus and keyboard acceptance pending |
| :272 history, latest reply, sleep, expandPeek | Original buttons; history route guarded, sleepNow denied | Partial/missing, original bubble and sleep lifecycle not wired |
| :273 peek interaction/listen handlers | Original click/keyboard and read-aloud layout; host read-aloud denied | Partial, no genuine automatic peek/timeout |
| :274–309 mic dictation and draft safety | Original UI mic gesture, field snapshot, no auto-send | Source exact; Preview22 dictate returns engine unavailable, no onListening/stopRecording |
| :310 attach/full chat handlers | Original UI; native official view explicit connect; attachments unavailable | Partial, cross-scope |
| :311 write/voice/vision/brain/code/settings/collapse/close/full/read-aloud handlers | Native intent routing for tools + local source requests; voice/vision denied, settings panel route blocked by package; Close request exists | Partial/regressed |
| :312–314 brain presets/save/share | Original editor UI; presets allowed; save/share refused | Missing persistence/share functionality |
| :315–329 local coding check/patch/undo/cancel | Original project controls; native owner explicit refusal | Missing actual coding services, cross-scope |
| :330 choose-folder UI | Original; project_folder denied or synthetic fixture | Missing actual live folder selection |
| :331 visual settings preview/gallery/theme/scale/sound | Original DOM immediate preview; native cosmetic save approval; sound muted | Partial; source exact, persisted and audio behavior incomplete |
| :332 settings save and close (except shortcut conflict) | Original success response then switchPanel(none); native local save approval/cosmetics | Partial: private persistence, conflicts, noncosmetic values differ |
| :333–336 dragHandler | Original DComp pointer capture/4px threshold; native HiddenFixtureHost motion/drag | Partial: gesture logic preserved, native capture fix; actual cross-monitor/foreground interaction unproven |
| :337–342 resizeHandler | Original panel/avatar grips and keyboard arrow resize | Partial: native body resize grip supported on exact hover; DComp resize messages coalesced; keyboard native collapsed unavailable; actual persistence/resize lifecycle unproven |
| :343 grips wiring | Original HTML controls | Source exact; runtime target mapping depends on source state, hidden masks verified |
| :344 mascot context menu/double tap/keyboard | Original context menu and double-tap detection in DComp; native input.lastTap resets on hide, first tap immediately hands off; native right click settings only | Regressed: double-tap across owner handoff lost, full menu missing, native keyboard activation unavailable |
| :345 Escape collapse | Original DComp keyboard handler | Source exact; actual keyboard acceptance pending |
| :346 panel activity event timer | Original pointer/keyboard/input/wheel/hover events; bridge panelActivity noop | Missing owner fade timer restart |
| :347 resize/updateUnread/markRead/onState | Original source; owner fit/mark read no-op, current state fields incomplete | Partial/regressed |

## Owner-side legacy geometry, presentation and interaction functions (main.cjs)

| Old file:line / function | Native replacement/evidence | Status |
|---|---|---|
| :19 readPrefs, :20 savePrefs, :21 trySave, :22 debounceSave | native-settings normalizer, preview-cosmetic 23 field gate; Preview23 private settings candidate not installed | Partial; Preview22 settings reset, position/panel sizes not persisted |
| :24 snapshot, :26 publish, :27 change | PanelState::snapshot/synchronize + exact local publish; native controller generation | Partial: missing state/pose/hop/unread/fading/voice, real activity mapping |
| :28 clearBadge | No native markRead handler; bridge no-op | Missing |
| :29 clamp, :30 baseSize, :31 panelZoom | preview-placement.hpp scale/base/clampAnchor, native monitor physical bounds | Mathematical fixtures pass, actual monitor placement not yet accepted |
| :32 anchor | Preview22 starts docked 12 DPI from bottom-right; no persisted x/y | Partial/regressed: old remembered exact position not restored |
| :33 effectivePanelDimensions | preview-placement logicalPanel fixed/manual dimensions | Missing adaptive image/text fitting, scene agent work separately |
| :34 avatarBounds | outerAtAnchor physical geometry | Partial: independent geometry fixtures; no real desktop end-to-end acceptance |
| :36–38 layout | place_local and native present/move; no owner WAAPI hop offset calculation | Partial/regressed: source size stable but local hidden geometry/transition issue; no move/open-bubble hop |
| :39 rememberAnchor | collapsed_pos_ updated in memory only | Missing disk persistence in Preview22 |
| :40 drag | move_avatar, DComp coalesced deltas, native HiddenFixtureHost | Partial: legacy picks monitor nearest actual cursor; native picks proposed avatar anchor; boundary crossing/negative coords only synthetic. Native DPI unsupported fallback, no real proof |
| :41 resizePanel | preview-main resize_panel + panel_overrides | Partial: manual local sizes current session only, old persisted panel dimensions/manual reply fit override missing |
| :42 resizeAvatar | native dotty_avatar_resize + resizeTopRight; source keyboard/drag grip | Partial: 50–150 range and math verified, actual user resize and persistence unaccepted |
| :43 beside | official setup/full browser placement now setup bounds; DComp compact anchor separate | Partial: original full chat beside mascot behavior not exact |
| :44 localOptions, :45 lockLocal | local app-owned named InPrivate WebView2, virtual host allowlist, default deny permission guards | Security boundary stronger; visual mapping package error caused all windows to fail |
| :47 protectedDialog | native owner approval strip separate, explicit permit gate | Partial: functional approvals synthetic only; no same look/placement of original modal |
| :51 onAvatarBlur | no equivalent protected blur/dismiss policy | Missing |
| :62 createAvatar | exact source-derived layered HWND native idle and DComp local fallback | Partial/regressed: user accepted appearance idle but cannot open windows; native key coverage limited, no visual acceptance DComp |
| :63 setPanel | local_panel/show_ready_local/place_local/poll_layout; owner single-surface | Partial: original clearBadge, focus epoch, timeout, auto history refresh, move hop omitted; actual package bug |
| :64 external | local bridge external noop, explicit official view available | Missing legacy external-browser preference action |
| :65 guardRemote, :66 chatBounds, :67 sameTarget, :68 createChat | official separate WebView2 route coordinator | Cross-scope: stronger route binding but setup/placement differs, bridge audits lifecycle |
| :78 showChat | show_official(true) setup; explicit route | Partial: official window user-facing chrome differs intentionally, old alwaysExternal pref not wired |
| :79 toggle | native visual_intent always specific chat or reply; no full toggle on panel state | Partial/regressed: old same-click close/reopen/read semantics not preserved across ownership |
| :80 armReplyTimeout | no equivalent; bridge panelActivity noop | Missing |
| :81 localDraftPresent | DComp draft-status bridge (reads chat-input/reply-input/coding-task; old actual coding field id code-input so coding draft not detected) | Partial/regressed: fix wrong selector and verify dialog/attachment/dictation safety before auto close |
| :82 showBubble | no native owner autoPopup/adaptive/peek flow | Missing |
| :83 dismissBubble | bridge dismiss noop, panel(none) collapse does not clearBadge | Missing |
| :84 preview | bridge preview noop, context menu unavailable | Missing speech-bubble demo |
| :85 addCodeLog | source coding log UI, no real service | Cross-scope missing live coding |
| :197 saveBrain/:198 handoffBrain | native Brain state presets only, save/share deny | Partial/missing |
| :199 tryVoice/:202 stopSpeech/:207 localRead/:221 openVoice/:222 voiceSettings/:223 readAloud | native source voice/read-aloud buttons; owner denied in Preview22; separate voice backend candidates | Missing live interaction; explicitly unavailable rather than pretend |
| :230 stopVision/:231 openVision/:232 listSources/:233 chooseSource/:234 visionPermissions/:236 readyCapture/:237 shareCapture | source vision control present but native requests denied | Missing real screen opt-in UI; privacy boundary preserved |
| :249 permissions | original mic/device policy vs native named deny-only profiles | Cross-scope security; no actual mic permission flow in Preview22 |
| :281 sleepNow | bridge deny, no actual native eco/sleep lifecycle | Missing |
| :282 schedulePoll/:283 ensureObserver | coordinator status poll 20s, source observer lifecycle separate | Partial: original adaptive idle/pending cadence and wake behavior differs |
| :285 openShortcutChat/:286 activateShortcuts | native owner single-instance/shortcut fixture(s); current Preview22 live shortcuts absent or no source status | Partial/missing, bridge owns |
| :287 applyPrefs | preview-cosmetic normalized subset and approval strip | Partial, many actual settings ignored/denied; persistence candidate separate |
| :289 checkReplies | coordinator verified status; no real state/pose/unread/hop/bubble flow | Major regression, owner motion model pending |
| :330 readReplyImage/:348 viewReplyImage | source image dialog present; native image service candidate | Cross-scope partial |
| :353 exportAction/:441 pinAction/:481 outputMenu | source context menu output actions not wired | Missing native menu/service integration, other agent owns |
| :503 menu | native right-click settings only; DComp menu noop | Regressed, restore menu actions and explicit unavailable labels |
| :506 stopRecording/:508 dictate | original mic draft flow source; actual native engine deny | Missing live dictation |
| :533 fitBubble | bridge noop | Missing adaptive source sizing |
| :534 refreshHistory | authorized local history operation | Partial, separate data evidence |
| :535 own / IPC registrations | typed LocalBoundary and exact source/generation | Security boundary preserved; many UI facade noops/denials |

## HTML/CSS and all avatar source families

- avatar.html:5–90 original panel, chat, history, peek, reply, brain, coding, settings, gallery and dialog. Exact source shipped only when closed mapping works. Source gallery displays all seven avatars.
- avatar.html:91–149 original mascot body, soft/pixel Bunny, Blob, Robot, Cat, Ghost, Clippy, HAL, props, greeting, tools, nameplate, close, resize, hearts. Original files unchanged; native raster only closed exact source keys. No native equivalent for arbitrary soft/other palette/scale yet; DComp required, never substitute 75%.
- avatar.css:1–7 theme variables (lilac/ocean/mint/rose/amber/slate), :8–10 soft art, head/brain and poses; :17,20 motion-off/reduced motion and blink; :24,29 mascot scale/bubble tail sizing; :55–69 pixel variants and breathing; :87–102 pet hearts/ears/eyes/steps; :105–107 true pose0 idle animation suppression. Source exact, but owner pose4 and petting phases missing.
- avatar.css:132–140 Clippy/resize; :172–183 gallery/soft and pixel/HAL; :190–216 working-indicator, thinking, robot/clippy/HAL animation; :225+ original pixel font / chat settings; :232 fade; :238+ manga bubble; :303 call phone prop; :329+ hover-only controls and source laptop/typing. All source CSS remains exact on source renderer. Native exact body proof does not cover continuously changing visual states.
- Original avatar.js:146–223 CSS dataset assignments, all actual source artwork and preview settings values depend on correct owner state. Must map real system theme (systemDark currently seed false), current language, all configured avatar sizes, sound/animation preferences, visibility, local call/work and real new reply. No coordinate or trait substitution.

## Proof inventory / release gate

1. Existing offscreen exact DE135 idle/hover proofs: 96/144 DPI, same source pixel PBGRA + semantic hit; these are only pinned idle/static hover frames. Connected idle source differs, active 20 exact frames test-only. No full live phase scheduler/raster.
2. Actual hidden DComp controller fixture proved DE135 collapsed + fresh pre-positioned chat, source hit rects, explicit Connect IPC, stale/source rejection; hidden popup fixture typed hit/drag/wheel/close/wake/DPI. Production owner integration was compiled, but the closed-map mismatch made actual user click fail before WebView. Prior hidden fixture staged different assets from final release, hence inadequate.
3. Before any next install: validate exact final mapped directory through actual LocalPreviewPort::open, actual native WndProc hidden click and all tool intents, full owner handoff to source local ready callback, stable ownership with no visible duplicate; then user-visible acceptance for original transparent appearance, heart animation, keyboard typing, main chat/settings/brain/coding, scaling/drag/close. Use actual user opt-in for visible test, no backup destruction.
4. Honest status: keep previous working Blood.16 until new release candidate proves same visible behavior. Native preview is not feature-complete; original assets being byte-identical is not enough. Missing user-facing capabilities require implementation or explicit unavailable state, not silent no-op.
