# Windows native file/folder picker feasibility (compile-only)

Status: synthetic ABI/wire tests passed, real Win32 IFileOpenDialog branch compiled and linked only. It has never been loaded/called; no real windows, dialogs, user-profile paths or OS focus interaction was used for this task.

## Source and build

- prototype/package.blood, prototype/main.blood: Blood 0.0.26 native ABI, bounded local UTF-16 wire validator, activation/default path checks and status validation; no file/permission operations.
- prototype/picker.c: minimal Windows SDK COM adapter using IFileOpenDialog, IShellItemArray and SIGDN_FILESYSPATH. DOTTY_PICKER_ENABLE_UI defaults **0**. In disabled build, even valid-looking owner/ticket returns disabled; no COM/window calls.
- compile-only-ui/package.blood is a reproducible manifest variant with -DDOTTY_PICKER_ENABLE_UI=1, same source. This version may only be built, not loaded/executed/tested until real UI verification is explicitly requested.
- Isolated pinned compiler (BLOOD_JOBS=1, own DB): in prototype, blood check/test/lint; blood build dottypicker --emit cdylib --emit-header ../picker-disabled.h -o ../picker-disabled.dll. In compile-only-ui, blood check and blood build only (never blood test/run or load enabled DLL).
- Disabled DLL 68,096 B; enabled compile-only DLL 71,680 B. Actual PE import inspection verifies disabled has no CoCreateInstance/CoInitializeEx/SHCreateItemFromParsingName/owner checks, real has COM/Shell32/user32 owner checks; neither imports SetForegroundWindow.
- SDK flags verified locally in ShObjIdl_core.h. Native 2/2 tests, check/lint/build passed. wire_disabled_fixture.py tests only disabled export ABI: 4,800 valid/malformed deterministic synthetic wire checks plus max 1,310,768-byte frame, activation/owner/default-path guards, malformed/truncated/embedded-NUL/count/flags. No actual path read or normalization. Cancellation/error output wiped, no stale selections.

## Purpose map (native host must choose fixed purpose, not arbitrary remote request)

| Code | Current operation | Kind | Limit | Filter |
|---:|---|---|---:|---|
| 0 | Choose coding project folder | directory | 1 | — |
| 1 | Review/check selected project source | file | 1 | JS/CJS/MJS/TS/JSON |
| 2 | Explicit add attachments | files | 20 | all |
| 3 | Choose local output workspace | directory | 1 | — |
| 4 | Choose PNG copy source | file | 1 | PNG |
| 5 | Choose image copy/crop source | file | 1 | PNG/JPG/JPEG |
| 6 | Choose stored image recipe | file | 1 | JSON |
| 7 | Choose recipe image sources | files | 4 | PNG/JPG/JPEG |

English/German labels are fixed in the native adapter. Recipe summary/default title details still need real UI parity testing. The workspace folder chooser can allow user-driven New folder in OS dialog; adapter never creates directories itself. Host continues to enforce total existing+selected attachment count ≤20, duplicate name/path checks and size limits.

## Safety boundary

- Only a trusted local native control/menu click or explicit user keyboard action may produce a **single-use activation ticket**. The prototype activated=1 parameter is a defense-in-depth check, **not an authorization mechanism**; never derive it from a web message or expose this open function to the remote webview. No hover, incoming chat, background job, polling or automatic focus open.
- Caller must supply the exact owned avatar/dialog HWND and dispatch on the appropriate native STA UI thread from this explicit gesture; C verifies live HWND, same process PID AND GetWindowThreadProcessId owner TID equals GetCurrentThreadId, not arbitrary active window or another thread in the same process. No SetForegroundWindow. Preserve protectedDialog modalDepth/dismissEpoch semantics so modal interaction does not dismiss a reply; recheck current project/reply/session state after dialog closes.
- FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST | FOS_NOCHANGEDIR | FOS_DONTADDTORECENT. FOS_FILEMUSTEXIST for file modes; FOS_PICKFOLDERS or FOS_ALLOWMULTISELECT only correct purposes. No automatic creation or writing. COM initialized STA with balance, modal user choice only. HRESULT cancellation distinct from native error.
- Optional default folder must be a **previously host-validated canonical existing local directory**. Lexical defense additionally rejects UNC/device/ADS/relative/control/bidi defaults before SHCreateItemFromParsingName. No default-path or actual file reads in synthetic tests.
- Selected path is an exact UTF-16 OS filesystem-path metadata result, including non-BMP, no canonicalization/lossy UTF8 or file stat. Folder/filesystem flags are advisory, not a permission grant or identity check. Returned UNC/device/ADS or special code units are retained as metadata and subject to existing task-specific policy; host must not reinterpret a malformed UTF16 path as a different path.
- Preserve readSource/project-check absolute/canonical containment, root restrictions, symlink/junction/hardlink/identity and exact target checks, UTF8 file bounds; image read path/realpath/size/identity checks; recipe directory/filename/selection limits; workspace outputs.destination/directory; attachment stat size/mtime/type, duplicate and user send consent. File picker is not safe-open or file publication. Read/review/apply/undo/publication/upload still have separate authorization and reread/TOCTOU protections.
- Failure/cancel returns no paths; previous workspace/attachments/recipe state remains unchanged. Never silently retry a blocked operation by focusing another app. User-approved modal interaction and path identity parity remain unverified.

## Wire ABI

dotty_picker_open(owner, activated, purpose, language, default_dir UTF16 slice, output byte slice) returns u64 status<<32 | bytes_written. Status: 0 invalid, 1 selected, 2 cancelled, 3 blocked, 4 OS error, 5 limit, 6 disabled. All nonselected have zero bytes and wiped bounded output. Check blood_last_trap_code separately. Max output 1,310,768 bytes. Selected wire:

- 4 bytes DPK1 + u16 LE count + two zero reserved bytes.
- For each item: byte flags=1 filesystem file or 3 filesystem directory; reserved byte=0; u16 LE UTF16 count 1..32767; exact little-endian UTF16 code units (no interior NUL).
- Count 1..purpose cap, exact total input length; malformed framing rejected by Blood validator. No partial selection returned. Caller must hold bounded wire only locally and discard path data if canceled/rejected; no logs or network.
- Actual installed Electron dialog remains untouched. Linux/macOS need separate validated native picker adapters.

This is source-only feasibility, not a production replacement. Never package either DLL publicly/install until explicitly approved visible local UI interaction, cancellation/error/focus/path policy and cross-platform tests are complete.

## Ownership audit correction

The enabled compile-only branch now rejects HWND belonging to a different
thread even when the process matches. It calls GetWindowThreadProcessId and
requires exact calling-thread equality before COM initialization or modal
dialog call. This is a defense-in-depth check, not gesture authorization.
The actual trusted UI still must own the STA/message pump and exact ticket.

Verified in isolated ignored scratch: disabled native check, 2/2 tests,
lint/build, 4,800 synthetic wire checks plus max wire and guards passed.
Enabled branch check/release-build only passed. PE import metadata includes
both GetWindowThreadProcessId and GetCurrentThreadId, no SetForegroundWindow.
Enabled DLL was NEVER loaded/executed; real dialog and ownership behavior
remain unverified. No user windows, profile, file selection or focus touched.

Shared pure DPK1 framing now lives once in prototype/attachment-picker-wire.blood. Both disabled and enabled compile-only package copies must include this exact file; old API is a compatibility alias and unified core exports the same pure validation. Enabled native dialog still never executed by tests.
