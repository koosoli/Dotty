# Native private Brain draft (source-only)

Implements original user's editable Brain draft, not internal system prompt,
stored custom rules, or automatic sending. The native preview currently
renders original presets but brain-state always blank and brain-save/share
default deny. This store is an integration seam, not a claim that full
native workflow is installed or user tested. No actual user profile,
old Brain text, browser/account data, settings or microphone touched.

Source manifest: brain-root.fragment.c, brain-root.c, private-record-log.hpp,
brain-draft.hpp, brain-fixture.cpp, run-tests.ps1, README.md. Reuse earlier
private-settings-static.hpp, preview-app-root.c, canonical native private/
atomic/settings/bound-batch/export/runtime-core. No generated runtime,
binary, ciphertext, fixture, logs, SDK or private data in source package.

## Static private storage

Trusted OS LocalAppData ancestor supplied by privileged native host; never
raw model-selected path. Fixed ACL-protected DottyNativePreviewBrain child
is independent sibling of existing DottyNativePreview WebView data,
DottyNativePreviewPreferences and DottyNativePreviewConsent. No access to
those directories. Uses existing private atomic immutable journal primitive
inside the unique root's fixed child DottyPreviewSettings and record names,
but payload here is Brain DPAPI binary, not preferences JSON. No automatic
old draft or profile migration. Exact user/LocalSystem protected ACL, owner,
full path/identity, no reparse/hardlink, exclusive single writer, held
directory/root handles, native no-overwrite publication, strict bounds.
Generic private-record-log.hpp factors these already proven raw-record
primitives for future other fixed scoped stores; RootPolicy comes only from
compile-time trusted C++ fixed API, never external arbitrary tree/filename.

One static C adapter TU: brain-root.c includes preview-app-root.c which
includes private-settings.c and adapter.c, then brain-root.fragment.c.
Future combined consent build includes consent-root.c (already includes
preview-app-root.c) and brain-root.fragment.c once, not duplicate adapter
objects. Guard original adapter API macro #ifndef API, compile /DAPI=
and same CRT flag as host (/MD tested in prior stages). Link kernel32,
ntdll, advapi32, crypt32, bcrypt, windowsapp and runtime-core. No separate
private DLL or public generic file/DPAPI API.

Current-user CryptProtectData/CryptUnprotectData, UI forbidden, fixed Brain
domain plus held root identity as optional entropy, strict magic/sequence/
length/frame, exact UTF16 code-unit bytes inside authenticated DPAPI.
Temporary plaintext byte buffers wiped, draft Text wiped on close/replace
best effort; do not log or transmit text by this store. Same-user/admin
malicious code and whole namespace rollback outside boundary, not a system
secret vault. No plaintext fallback. As old app/presets.cjs instruction(),
trim ECMAScript whitespace and slice at 8000 UTF16 units, preserve exact
lone surrogate units in local draft. Local request validator max8000; direct
save rejects overlong transport instead of silently truncating.

## Privileged owner-only API

    dotty_brain::Store(knownLocalAppData, localOwner, storageActivated)

Read status: inactive, empty, ready, corrupt, blocked, closed. New genuinely
empty store returns a blank draft, never writes text until explicit Save.
No seed from old profile or current assistant messages.

    auto draft = store.read(owner, exactVisibleBrainPane);
    auto result = store.save(owner, exactReviewedText, draft.sequence,
                             exactNativeApproval, approvedRetainThree);

Read only when actual local origin/controller + exact owner/thread +
visible Brain pane verified by host. Draft text returned solely in
Brain-state response, never generic preferences or snapshot, UI logs,
diagnostics, clipboard or remote chat. Host tracks displayed sequence when
capturing exact local request and revalidates approval strip's full current
local/remote generation, request, pane and owner. Save independently
requires expected immutable sequence and one exact native approval;
wrong owner/thread/pane/sequence rejects. Native local trusted request must
freeze text throughout modal. No implicit Save/Share or cloud action.
SaveResult.saved true only when verified exact bytes committed, unchanged
same draft may return already-saved true. If current record identity/hash
or namespace mismatches, refuse and report unavailable, never overwrite.
Default retains bounded immutable generations max8; explicit native Save
retention policy may maintain latest three; pruning oldest verified
ciphertext only after verified save, never external document. Failure to
prune reported separately; do not pretend storage healthy after conflict.

Corrupt latest refuses load/save; previous generations are not automatic
fallback. Optional explicit native recovery view review_older(owner, seq,
true) returns exact older draft/hash only while corrupt, then
recover_older(owner, frozen, expectedLatestSeq, exactApproval) verifies
same older content and appends new immutable generation, preserves corrupt
original, no automatic prune. Recovery UI may defer implementation; never
silently choose older text. close(owner) zeroes current draft and closes
owned handles. No destructor write.

## Ordinary share, not settings/custom rules

    auto proposal = dotty_brain::prepare_share(exactLocalDraft, languageIsGerman);

Pure text proposal, independent of stored draft (unsaved user text can be
shared as before). Prefix matches old handoffBrain() DE/EN exactly.
Reject empty, malformed UTF16, hidden/control/bidi characters not safely
reviewable, and prefix+text >8000 UTF16 units; old sendText silently sliced
prefix+text at 8000, new refuses rather than send different content.
Host must review the **complete exact proposed message** via separate
native approval, verify exact selected official Dot/current source,
current local draft/request scope, no busy/draft conflict, and route it
through existing ordinary text send controller once, no automatic retry
or hidden Work/Codex. Do not call Save as part of share, no auto-send on
load/Save/recovery/preset, never change actual custom rules. If native
review cannot display entire 8k message, explicitly defer to official
chat or request shorter text, no truncated approval.

## Reproduce

    ./run-tests.ps1 -Native <canonical native dir> -Runtime <compiled current runtime-core> -StaticHeader <private-settings-static.hpp> -AppRootSource <preview-app-root.c> -BuildDirectory <new-ignored-dist>

Single C+C++ build, current pinned Blood runtime, Windows SDK 10.0.26100.0,
local clang-cl and Python hidden synthetic fixture launcher, BLOOD_JOBS=1.
All filesystem roots test-owned, fixed mock private text and DPAPI blobs only.
Fixture checks exact normalization/UTF16, scoped crypto, explicit owner/
approval/sequence, save/reopen, blank Save, 3-generation approved retention,
corrupt latest/no auto recovery, explicit older recovery preserving corrupt,
actual stale record fail-closed, and ordinary share exact prefix/cap. No
actual UI/official send in test.
