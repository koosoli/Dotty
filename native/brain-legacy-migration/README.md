# Explicit legacy own-Brain migration seam (source only, not compiled yet)

This is separate from durable Brain store and cosmetic preference migration.
No legacy profile discovery, automatic read or actual old user content
access. Trusted host may OFFER a one-time migration only if new Brain store
is empty. It requires separate explicit native approval to read exact
trusted allowlisted old app root/dotty-settings.json, then shows only user's
own normalized brainText draft for separate explicit Save approval. Never
reads system instructions, updates custom rules, implicitly sends a message,
or extracts old login/cookies/session credentials. Other fields ignored,
temporary raw buffers wiped best effort, no raw settings file displayed or
persisted. Only exact fixed filename and at most two host-trusted roots,
no renderer-supplied root/filename.

Use LegacyMigration(store, dotty_static_settings::legacy_api(), owner,
trusted_legacy_roots). prepare(owner,currentGeneration,now,exactSource,
exactVisibleBrain,explicitLocalSourceRead,nonceA,nonceB) only after trusted
local user-approved source read. Returns own draft + one-shot review token,
source digest/length. Held root identity, selected exact file identity,
bounded strict UTF8 read and SHA-256 freeze, same root/file/digest/length and
exact draft at approval; cancel, expiry, generation/owner/thread change,
changed/substituted file or already saved new draft refuse. approve(...,
accepted) consumes token and writes only new encrypted Brain store if
still empty at sequence0. Old source remains untouched, no automatic
migration replay or overwrite. Existing local Save retains independent
workflow. Host owns exact approval strip and modal exclusion; no raw IPC.

Source only until separate synthetic legacy fixtures run; no actual user
data or UI. Integrate with existing verified Brain store after explicit
approval workflow and tests, not as automatic startup action.

Verified hidden fixture: PASS: 30 exact consent, migration and malformed-source assertions, clang-cl /MD with verified private Brain build1 and pinned unified 92-export runtime. Synthetic source and encrypted target only; no actual old profile read or auto-migrate.
