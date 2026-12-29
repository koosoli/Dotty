# Atomic publication: staged experimental native host

This is a Windows proof, not integrated in the installed application. Copy only
the exact files below into native-host/atomic-io in the experimental native-host
branch. Run the tests on Windows x64 with local Blood 0.0.26, LLVM clang-cl and
lld-link, Python 3.11 and Windows SDK 10.0.26100.0. No external dependencies,
user/account/profile data, network access or visible windows required.

Source-only manifest:
- README.md
- AUDIT.md
- run-tests.ps1
- prototype/adapter.c
- prototype/package.blood
- prototype/main.blood
- test_atomic.py
- test_atomic_blood.py
- trusted_host_reference.py
- test_trusted_host.py

Do NOT stage DLL, LIB, OBJ, generated headers, compiler DB, fixture directories,
test-results*.json, logs, SDKs/toolchains, credentials, or output documents.
All build and test outputs must remain in a fresh ignored dist folder. The
script refuses to overwrite an existing build directory and uses BLOOD_JOBS=1.

From this module directory:

    ./run-tests.ps1 -Blood <absolute-path-to-local-Blood-0.0.26>/blood.exe -BuildDirectory <absolute-path-to-new-ignored-dist-folder>

SDK version can be passed explicitly as -SdkVersion if installed elsewhere.
The tested SDK is 10.0.26100.0. The script compiles standalone C, runs both actual
filesystem test sets, then runs Blood check / native test / lint / native cdylib
release build and repeats the atomic tests through Blood FFI. It tests against
synthetic scratch fixtures only.

## Host approval lifecycle

Current app/main.cjs exportAction snapshots replyText / current image bytes /
frame before the final native protectedDialog. It previews first 180 characters
or chosen filename, selected format and destination, defaults to Cancel, and
rechecks that the response has not changed. Actual format conversion runs after
approval. Current recipe.cjs has an independent validated recipe and batch copy
confirmation listing chosen source files and destination. Native host must
retain those semantics (including original refusal if reply changed and final
success reveal only after publish). For exact frozen output approval, generate
the same byte conversion in memory before the final confirmation, with no
filesystem output. Freeze each bounded output, SHA-256, kind, generated name,
selected base identity, request nonce and an expiry. Existing default base can
be opened/pinned before confirmation; if Downloads/Dotty does not yet exist,
pin individually confirmed Downloads instead, create only fixed Dotty after
approval, with no reparse/replacement acceptance, then acquire its identity.
Never auto-create arbitrary selected custom roots.

The host owns the one-use per-request state. A trusted OS-native modal click
consumes the exact pending closure; renderer/model/remote MCP may propose a
request but cannot submit consent, override bytes/path, supply handle or replay
a callback. Keep native ABI private within the host and never surface probe
symbols as IPC. Atomic consume happens before filesystem publication; failures
require fresh approval, no retry fallback. Cancellation, timeout, setting
change, reply/session change or window destruction revokes and closes the
handle. Use a short-lived single pending operation or bounded pending batch;
timer-expiry cleanup and global memory limits required for native integration.

Synthetic reference (not production Python service) binds immutable bytes,
SHA-256, native handle, 64-bit volume serial + 128-bit directory file ID,
generated output name/type, request nonce, exact preview object and 120-second
expiry. It reopens the currently selected canonical path before publication
and compares full ID with the pinned handle, consumes under lock and refuses
replay, forged preview, cancellation, expiration, workspace switch or path
replacement. The private callback accepts no path or payload input. Tests use
the actual standalone C adapter against fixture roots; no real user UI.

For batch recipe reuse, freeze the immutable ordered list and aggregate size
before one explicit batch approval; claim each item exactly once, preserve
unique names and existing per-file publication behaviour, report partial
success accurately. No integration until native UI consent, default-root and
Windows/Linux/macOS safety parity tests are in place. See AUDIT.md.
