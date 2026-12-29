# Native settings audit and implementation boundary (2026-12-29)

## Existing semantics and sensitive boundaries

app/preferences.cjs clean produces exactly 51 known fields with finite and
clamped/rounded numeric and optional panel size bounds; 25 boolean flags;
language/UI/avatars/theme/chat size/bubble tone/sound/selection/speech enums;
text lengths in JavaScript UTF-16 code units; nullable truncated finite x/y
coordinates; WHATWG savedDot URL policy; canonical shortcuts. Numeric
normalizer is already Blood. The reference clean remains the authority for
normalization incl trim/slice, malformed types, current defaults and legacy.
The synthetic source copies are verbatim from current reference, policy and
shortcuts files; no profile or user's records were read.

app/main.cjs readPrefs loads dotty-settings.json in Electron userData, strips
initial BOM, JSON parse; old missing/null language becomes de, old missing
language + size=100 becomes 75, old chatTop nullish falls back to top.
Unreadable/malformed returns clean({}) (new English default). savePrefs
writes current clean prefs JSON.stringify(prefs,null,2) then path-based rename
of fixed .tmp. Existing code does not pin parent directory, use exclusive
staging or fsync. Keep existing install unchanged until migration/rollback
explicitly validated. Existing legacy handling is replicated for bounded
synthetic inputs, but input >256 KiB and typed URL >32768 units are refused
for the new proof. Do not silently overwrite/delete oversized or invalid
legacy file; surface warning, keep original intact.

Generic applyPrefs validates supplied shortcuts, rejects duplicate active
shortcuts, cleans with existing raw prefs and protects outputRoot, micApproved,
x/y, url, brainText and panelSizes from form injection. RememberMic may be
changed but cannot set micApproved, whitelisted URL/mic permission and
selected Dot scope, original native prompt and revocation path remain
separate. OS startup is a native effect not part of prefs schema. Do not
derive permissions from raw snapshot or typed validity. Changing Dot resets
mic approval and session. On corrupted/ambiguous startup, migration, rollback
or unavailable protected store, revoke/deny remembered microphone grant
instead of resurrecting an older true setting. If preserving remembered mic
across a native host migration, require independently protected OS-native
host grant bound to user/profile/Dot and revocation state, or one-time trusted
UI reauthorisation. A SHA-256 checksum is integrity/corruption detection,
not provenance/authentication or authorization.

Existing dotty-pins-v1.bin Electron safeStorage encryption must remain
separate (require async encryption availability, deny Linux basic_text,
bounded item/count/size, encrypted contents). Official browser persistent
partition and auth tokens/cookies remain untouched; do not dump, migrate or
read. Existing settings include potentially private Dot URL, brainText,
localVoice and output path; no export/share/logging raw data; settings root
must be local private per-user ACL/storage. No copy of actual user's settings
or secrets is included.

## Typed validation

DPS1 canonical wire: 4-byte magic, 25 strict bool bytes, 7 uint16 bounded
numeric fields, 9 exact enum ordinals, 7 optional panels with tag + width/height
(uint16), 2 nullable coordinate tags + raw little-endian IEEE754 binary64,
7 uint16-length exact UTF16LE strings. Native validator detects framing,
wrong type/limits, invalid panel tag/dimensions, malformed nullable coords
(integral finite binary64 incl negative zero and huge finite Number values),
micApproved implies rememberMic. Bounds 90k wire bytes (actual field bound
smaller), 262144 serialized JSON bytes. Exact UTF16 code units preserve
JavaScript slice returning lone surrogate; JSON.stringify retains escaped
representation and insertion order when using canonical default keys.
String URL/shortcut semantics, enum ordinal mapping, trims/defaults and
legacy parser are intentionally still the exact trusted JS reference.
The frame is not an alternate URL parser/permission authority. It is an
internal typed schema proof; no raw IPC. Host should compare exact normalized
decoded snapshot and JSON serialization; reject discrepancies. Do not allow
typed data or checksums to bypass current protected field updates/prompts.

## Safe native persistence proposal (not production)

Immutable generation design is preferable to replacing currently named
dotty-settings.json via race-prone pathname operations. Prior native atomic
adapter publishes complete flushed bytes with exclusive sibling staging,
held temp handle and nonreplace rename. Synthetic test uses that verified
adapter only against a generated ignored workspace, with export filenames
as test stand-ins (never production Downloads/outputs). Envelope version,
generation sequence, SHA-256 exact JSON bytes and encoded bytes provide
bounded integrity and identity. Verification demonstrates no stale overwrite,
previous generation retained, partial staging ignored, corrupted newest
generation detected. Test never uses real user settings.

Before production:
1. Private native profile settings root from OS known-folder/ACL, no model
   supplied paths, no links/reparse/remote root, pin exact canonical path and
   full identity. Fixed settings namespace, not general output root. Validate
   ACL/DACL ownership; no weaker permissions or inheritance than prior
   profile, deny other accounts; protect sensitive text/paths as appropriate.
   Single-instance native service and bounded immutable generation names;
   exclusive creation and no overwrite. ACL, file/parent identities and
   expected own generation namespace; no arbitrary directory enumeration.
2. On trusted setting transition, normalize existing reference, restrict
   protected fields, apply native permission revocation securely before save,
   freeze exact canonical typed frame/JSON, monotonic generation nonce and
   digest; bounded size and known schema only. No UI/remote arbitrary storage
   API. Write using pinned handle, exclusive staged regular file, nlink1,
   full identity checks, flush complete bytes, non-replacing same-dir rename.
   Data flush and atomic visibility tested for prior native adapter, but
   crash/power-loss metadata durability not demonstrated.
3. On startup, validate bounded generation record names and monotonic
   ordering, no links and full identity, valid committed full record/JSON
   schema/checksum; ignore incomplete temp; if newest generation malformed or
   origin ambiguous, report and preserve recovery snapshots rather than
   silently granting stale sensitive permissions. Restore benign visual
   preferences only under an explicit recovery policy, deny old grants.
   Checksum alone cannot prevent same-account attacker changing settings or
   replaying older valid grants. Protected OS/native secure grant state
   separately governs microphone/official authorization.
4. Retain at most bounded recent recovery generations (e.g. 2-3) under
   user-approved policy, discard only verified own regular identity and
   namespace entries, no name-only cleanup or recursive delete; no indefinite
   duplicate sensitive data. Retirement and generation selection across
   crashes/async save needs single-writer synchronization, disk-full/I/O,
   permission, cancellation, rollback and power-loss tests.
5. Existing settings path migration explicitly consented, read only bounded
   original and exactly preserve normalized/migration results; do not modify
   its contents or migrate encrypted pin files, browser auth/profile stores.
   Native host can coexist with old installed app until tested; do not let
   old version and new version race on same settings namespace. Document
   rollback and preserve original file, with explicit visible errors rather
   than silent discard. Validate Linux/macOS private-root authority, ACL/mode,
   durable nonreplace publication and protected grant backends before release.

No changes to actual app, no new user permissions, no provider/cookie/pin
access, no real file migration. Benchmarks not claimed: settings changes
infrequent, native frame validation is primarily a typed schema/safety
boundary, not evidence of material RAM or latency improvement.
