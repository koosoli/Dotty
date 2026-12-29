# Direct native static private settings adapter

Source-only integration seam, synthetic test only. Copy private-settings-static.hpp,
run-tests.ps1, README.md. Reuse existing canonical native/private-settings,
native/settings-lifecycle, native/settings-host, native/atomic-io and native
export/bound-batch/runtime-core sources. Never duplicate actual IO functions.

For the host, guard native/atomic-io/prototype/adapter.c's existing declaration:

    #ifndef API
    #define API __declspec(dllexport)
    #endif

Compile the single native/private-settings/private-settings.c translation
unit (includes adapter.c via native/atomic-io/prototype include search path)
with /DAPI= to suppress C symbol exports and **the same CRT flag as the host**
(e.g. /MD for existing C++ fixture). Do not also compile adapter.c separately:
the private-settings translation unit already includes all earlier atomic
IO/read APIs, and a duplicate TU would cause duplicate symbols. Link object
directly into native host with kernel32.lib ntdll.lib advapi32.lib plus
existing runtime-core.lib windowsapp.lib bcrypt.lib. C++ include
private-settings-static.hpp and use dotty_static_settings::private_api()
and legacy_api() instead of LoadLibrary/GetProcAddress. These function
declarations are derived from actual existing host ABI types, not duplicated
signatures. No separate private-settings.dll or atomic adapter.dll shipped,
no remote/raw IPC capability. Actual adapter functions remain private to
native host executable (no PE exports). This does not change settings ACL,
generation/consent, route hint, profile or recovery semantics.

Reproduce on the pinned local toolchain:

    ./run-tests.ps1 -Native <native-host-source/native> -Runtime <compiled-runtime-core> -BuildDirectory <new-ignored-dist>

Runner copies only required canonical source to fresh ignored build, modifies
adapter visibility macro in that copy, and switches existing settings
lifecycle fixture to direct static API. The actual established fixture tests
same bounded private settings store, owner-thread state, allowlisted explicit
legacy cosmetic migration, immutable records, corrupt latest repair and
generation/route hint. No actual user settings, browser/cookies/pins,
microphone grants or installed app. Python is only hidden synthetic launcher.

Verified build2 on Windows: 47 existing lifecycle assertions passed, PE
import verification includes only runtime-core.dll of the project-local
libraries (no private-settings.dll/adapter.dll); dumpbin exports empty.
The initial build showed CRT mismatch if C uses default /MT and C++ /MD,
fixed by consistent /MD on both; match actual host's compiler flags.
No live preview integration or user sign-in claim.
