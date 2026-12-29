# Controlled native coding job runner (synthetic only)

Source manifest: coding-job.hpp, coding-worker.cpp, coding-job-fixture.cpp,
run-tests.ps1, README.md. Never stage generated worker-hash.h, binaries,
runtime/SDK, test outputs or fixture folders. This is not a terminal or
production build/test implementation, and synthetic success is NOT a real
project test result.

Reuse direct unified Blood owner/thread ServiceState and proven native
project-root reader (patch-review.hpp) and shared SHA helper. The trusted
local owner selects exact canonical project root and one reviewed enumerated
fixed descriptor; the adapter accepts no model-supplied executable/path/argv/
environment or freeform commands. The synthetic descriptor is a fixed sibling
dotty-coding-fixture-worker.exe with generated compile-time SHA256 of exact
known worker binary, strict regular single-link file + full file ID and exact
canonical path. Its six allowed single literal arguments are synthetic success,
nonzero, flood, sleep, timeout, and child-tree tests; no command interpreter,
shell, network, or project scripts. Parent and fixed executable remain held
through review and process completion. Actual project selection and approved
descriptor registry must originate only in trusted native UI, never model or
renderer. Approval display shows exact executable, arg, cwd, executable hash,
root identity and deadline; current owner/thread, shared generation,
one-shot serial + cryptographic nonce, 120s expiration, cancellation, no
overlap. Host dispatcher must block other modals while busy. Settings/session
generation revision cancels pending or owned running job. No auto retry.

Win32 CreateProcessW uses explicit application name and fixed quoted command
line, minimal SystemRoot environment, selected canonical cwd, NUL stdin,
separate anonymous stdout/stderr pipes, explicit inherited handle allowlist,
hidden suspended process. Assign to new unnamed Job Object before resume,
verify membership and limits (KILL_ON_JOB_CLOSE, max two fixture processes,
128MiB process memory, no breakaway). Verify suspended process image canonical
path and 128-bit file identity, re-open current cwd and match pinned root ID.
No external process cancellation, only exact owned job. Drain two streams
separately, cap each 2048 bytes, kill on cap overflow (no unbounded retention),
poll <=20ms, 12-second normal job deadline and 600ms synthetic timeout.
Result distinguishes success/nonzero/cancel/timeout/output_limit/failed/
quarantine; only normal exit reports exit code, cancellation and errors
never success. Cancel/timeout kills owned whole job, waits process and actual
job ActiveProcesses zero, retains active ownership if reap uncertain. Host
destruction closes kill-on-close Job. Control byte sanitization for fixed
fixture output; production untrusted diagnostics require full bounded UTF8
decoding, bidi/control removal, secret-safe local display and separate
authorization for transmitting anything to the model. No automatic output
sharing. Parent lifetime/shutdown must enforce reaping or quarantine.

## Safety and integration limits

This is a process ownership mechanism, not sandbox execution. Actual cargo,
npm, compilers, project-defined build scripts and dependencies may execute
arbitrary code, write anywhere as the current user, open network/device
access, spawn outside helper assumptions or load hostile libraries/configs.
They need separately registered reviewed fixed tool+argv plans, trusted
package/tool hashes or signature, exact selected project and approved
dependency graph, explicit consequence/side-effect approval, sandbox/network
policy and bounded output/cancel. No arbitrary PowerShell/cmd, remote shell,
or automatic code generation/execution. Do not equate this fixture with that
production feature. Windows CreateProcess cwd is a pathname; held root and
before/after identity check are useful but not atomic ancestor namespace CAS.
Production must pin/verify all ancestor paths or use an independently trusted
app-owned sandbox directory; do not claim a path-swapping threat is fully
solved. Actual descendant creation fixture uses only its own pinned harmless
worker with fixed child selector and tests cancellation; no real user repo.

## Reproduce

    ./run-tests.ps1 -Runtime <compiled-unified-runtime-core> -Adapter <verified-bound-atomic-adapter.dll> -ExportHeader <native-export-service.hpp> -PatchHeader <patch-review.hpp> -BuildDirectory <new-ignored-dist>

Pinned Blood 0.0.26 runtime, clang-cl / SDK 10.0.26100.0, Python only hidden
fixture launcher, BLOOD_JOBS=1, fixed known worker built locally then SHA-256
header generated. Build2 passed 63 native assertions: wrong owner/thread/
descriptor/nonce/approval/generation, expiry, replay, busy, root pin prevents
rename, success, actual exit7, two independent streams, flood bounded,
timeout, cancel/wrong token, context revocation, actual descendant process
tree cancellation, repeated 12 jobs equal warmed process handle count,
substituted executable and hardlink denied, original worker works again.
No actual user project data or commands, live UI, installed application,
network or profile accessed. Source-only prototype, not installed.
