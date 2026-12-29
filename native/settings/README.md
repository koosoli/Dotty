# Native settings snapshot and persistence proof

Experimental native host, not installed or integrated. Source-only manifest:
- README.md
- AUDIT.md
- run-tests.ps1
- prototype/main.blood
- prototype/package.blood
- reference/preferences-reference.cjs
- reference/policy.cjs
- reference/shortcuts.cjs
- settings-frame.cjs
- test_settings.cjs
- test_settings_blood.py
- test_settings_persistence.py

Copy only these files. Never commit binaries, headers, compiler DB, fixture
directories, generated JSON/frames, logs, SDKs or keys. No real settings/profile
access, no existing data migration execution. All data is synthetic.

Windows x64, pinned Blood 0.0.26, Node.js, Python 3.11. From this source
directory:
    ./run-tests.ps1 -Blood <absolute-path-to-local-Blood-0.0.26>/blood.exe -BuildDirectory <absolute-path-to-new-ignored-dist-folder>

Optional -AtomicAdapter <absolute-path-to-previous-verified-ignored-dist-build/adapter.dll>
adds synthetic actual native immutable no-overwrite publication tests. Use
only adapter produced by prior native-host atomic-io run-tests.ps1 in fresh
ignored dist folder (not DLL from arbitrary external source).
BLOOD_JOBS=1, output isolated; command refuses an existing build directory.
No app, browser or visible window used.

## Results

3,660 typed exact roundtrip snapshot cases and actual native Blood FFI
validation, every frame truncation, malformed types, bounds, enum/panel and
microphone invariants. Legacy migration, malformed fallback, protected
settings form and shortcut conflict checks. Native check/test/lint/release
cdylib clean. Optional prior native adapter test proved exact synthetic JSON,
immutable no-overwrite generations, prior generation intact, partial temp
ignored and corrupted digest refused. This is not a production private store
or power-loss durability claim. See AUDIT.md.
