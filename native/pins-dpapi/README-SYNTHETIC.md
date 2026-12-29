# Windows native pin-storage feasibility (synthetic only)

**Status:** successful prototype, not installed or integrated. Current Electron v1 ciphertext is incompatible with raw Windows DPAPI. Native v2 can be implemented without extracting an account/session/profile key, but existing pinboard data needs a deliberate migration path.

## Existing contract

- app/pins.cjs uses Electron safeStorage async encryption/decryption, fixed local dotty-pins-v1.bin, at most 12 unique nonempty strings (12,000 UTF-16 code units each), ciphertext at most 1 MiB.
- It fails locked when encryption is unavailable (or Linux uses basic_text). Only existing user-confirmed pin/unpin/read UI controls access; no network or new disclosure. Preserve file/path/link checks and confirmed delete behavior.
- Same OS-account privileges are NOT a secret-store security boundary; existing README already warns. The native backend must preserve that caveat.

## Isolated runtime evidence

All plaintext and ciphertext used here are one fixed synthetic board or deterministically generated synthetic large test boards. No real profile, real pin file, account/session key or Local State content was read. The fixture copied the pinned Electron runtime, omitted its actual app and created a minimal no-window test application with entirely new scratch userData paths.

- Electron version 45.8.2, async encryption available, 80-byte ciphertext tagged v10 for the fixed fixture. Same-process decrypt matched; ciphertext randomized; one-byte corruption rejected.
- Fresh synthetic profile C gracefully shut down and reopened in a separate process: matched. Fresh synthetic profile D under the same Windows account could not decrypt C's ciphertext.
- An initial abrupt app.exit fixture could not reopen; graceful app.quit succeeded. This is a lifecycle observation, not proof of the particular persistence internals.
- Raw CryptUnprotectData on the synthetic v10 blob (no entropy, UI_FORBIDDEN) rejected with Win32 13; native v2 rejects old magic and wipes destination. No key extraction attempted. The experiment establishes non-interoperability with raw DPAPI and profile context matters; it does not assert an undocumented internal Electron cipher/key format.
- Every fixture created zero BrowserWindows/tray/shortcuts; foreground handle unchanged at observed before/after points.

Logs: electron-graceful-write-stdout.log, electron-graceful-reopen-stdout.log and electron-graceful-wrong-stdout.log. Only synthetic ciphertext is stored in old-synthetic-graceful.bin.

## Native v2 candidate

- prototype/package.blood, prototype/main.blood: Blood 0.0.26, narrow native exports dotty_pins_protect / dotty_pins_unprotect, format magic DTPIN2 CRLF, app-specific label + 16-byte context ID as optional DPAPI entropy. Trusted host must generate/persist the stable profile-context ID with OS CSPRNG; it is not secret/account or session key. Context-mismatch fails closed.
- prototype/dpapi.c: minimal Windows SDK CryptProtectData/CryptUnprotectData bridge, current user scope, CRYPTPROTECT_UI_FORBIDDEN only (no LOCAL_MACHINE flag), bounded caller-owned buffers ≤1 MiB. DPAPI output freed with LocalFree, plaintext buffer zeroed with SecureZeroMemory. No file/network/secret lookup APIs or generic key reads.
- Pin contents remain validated by existing host JSON/version/count/length contract. Never expose the native operation to chat-supplied arbitrary ciphertext. Zero temporary plaintext memory best-effort; do not persist or log plaintext. Native failure returns zero; no plaintext fallback.
- Compiled dottypins.dll: 84,480 bytes; one native Blood test, check/test/lint/build passed. Generated dottypins.h defines the exact C ABI. fixture_dpapi.py independently exercises the exported ABI: randomized ciphertext, correct/wrong context, corrupt/truncated/wrong magic, insufficient capacity, wiped failures, 288KB large synthetic board, separate process reopen. All passed. No other Windows account was tested.
- This is a Windows-native candidate, not a WASM module. Linux/macOS require equivalent audited OS credential protection; until verified, fail locked, never basic_text/plaintext.

## Migration plan (future, explicit user consent)

1. Native host recognizes an existing encrypted v1 file as "migration required / locked" rather than an empty board. Do not query or expose account/session/profile keys, nor try alternate decrypt backends.
2. While the existing trusted Electron host is still available with the user's exact authorized profile, request explicit migration consent. The current safeStorage async API decrypts only the existing pins board; preserve current path/nlink/identity and safe schema checks. No external/cloud transfer or logging. Native adapter consumes the validated v1 JSON bytes only over tightly bounded in-memory/parent-child private pipe or equivalent local trusted integration (not command-line arguments, no plaintext staging file).
3. Generate stable random local v2 context metadata in the selected authorized profile using OS CSPRNG; if missing/corrupt, existing v2 is locked, not treated as empty.
4. Encrypt in native adapter and decrypt the generated result immediately. Verify exact original validated items and order; never replace v1 on mismatch. Use separately named dotty-pins-v2.bin, atomic guarded publication, owner-only mode where supported, and context/version metadata. Preserve original encrypted v1 rollback; successful v2 marker only after verification. Do not silently downgrade to stale v1 if established v2 is inaccessible/corrupt.
5. Native UI's prior approval/read-one-entry/deletion semantics remain. If user declines or old safeStorage unavailable, keep v1 encrypted untouched and show locked/migration-required state. Later v1 disposal, if wanted, is a separate explicit user action.

This does not warrant replacing the working Electron adapter until the native host and explicit migration workflow are tested. Do not copy any scratch ciphertext, generated profile state, logs or binaries into a public repo or user install.
