# Native development changelog and release audit

Unreleased Windows preview on lightweight-webview2. Do not install over the stable application.

* Blood renders the gallery, conversation, preferences and history. Chat and history use the official personal Dot through an isolated WebView2 profile.
* The tray, shortcuts, speech provider selection, explicit Windows dictation and attachment handoff are available for evaluation. Attachments are selected and sent manually in the official composer.
* Auto an / Auto aus in settings and in the reply panel share one per-user preference. First launch defaults to off. Vorlesen reads one reply. Stopp cancels local playback and checks for an exact official stop control in official mode. Auto-reading is limited to subsequent observed assistant IDs on the bound route. Opening history does not play it. Polling may miss intermediate replies. There is no promise of exactly-once delivery.
* System voice selection and official provider selection are preserved in the preview profile. A future eligible neural provider must honor explicit selections. No neural model has passed the release gates yet.

## Reviewed and fixed

* The send queue owns a copy. Confirming a submission only clears a matching draft. Non-send actions no longer pass draft bytes. Official playback checks the message ID, not just the current route.
* Unknown call status previously caused a JSON conversion failure. A fixture reproduced this. The memory policy now treats unknown as protected. A detected live call also protects the Blood panel. Microphone eligibility is limited by origin, route, explicit arm, permission type, foreground gesture and OS policy. No authentication data is copied.
* A delayed Windows synthesis result cannot start after cancellation. Only in-memory IDs are used for auto-reading. Rebinding establishes a new baseline. Duplicate IDs, historical reads and disabled periods are covered by pure tests. The bounded ID guard stops accepting new IDs after 256 KiB in a session.
* No disconnected idle timer. Tray activation was verified by sending the notification callback to the isolated preview's own hidden window and checking the resulting UI controls. SDK, executables, generated bridge header and profiles are excluded from the branch. The pre-existing untracked package lock remains untouched.
* The Windows build uses the pinned Blood repository (MIT plus applicable Unicode notices), Microsoft WebView2 SDK and Windows runtime libraries. Keep the Blood license, Unicode notice and Microsoft license/notice with future packages. See ../NOTICE for rights caveats on nostalgic characters. Obtain publication clearance or substitute original artwork before binary distribution. No game source or extra speech assets were imported.

## Not cleared for release

Test the real signed-in personal route, actual send/confirmation and history with consent, call and mic privacy including OS denial, dictation focus, real voice playback and stop, attachment handling and long-running memory usage. Test upgrade and rollback, safe draft handling when closing a web window or revoking permission, startup preferences and notification behavior. Review the upstream ui.app.guide.main test refusal. No Linux or macOS desktop binary was tested. See PERFORMANCE.md and PORTING.md.
## Verification record

The Windows Blood build, check and lint passed (zero lint findings). The combined test run reported 11 application tests passed, 0 failed, 7 cached, plus one upstream guide refusal. After changing the playback flags to a typed phase, the three isolated policy tests passed again. The offline WebView2 fixture covered local bind, status with unknown call state, unavailable official playback, synthetic submission, history, saved speech settings and microphone reset. Windows accessibility showed the same Auto aus default in both views. No live speech, microphone capture or user message was needed for these checks.

The follow-up Windows smoke fixture verified an unbound attachment request is refused, a single recognized button receives one click, and duplicate controls suppress action. No file picker was opened or file transferred. The fixture now uses explicit result lengths to prevent stale bytes affecting assertions. The additional voice-typing focus check compiled but has not been exercised with a microphone. The Nano probe is standalone benchmark tooling and is excluded from shipped code counts.
