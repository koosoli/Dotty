# Offline Windows SAPI fixture reproducibility

This source-only fixture is explicitly non-production. No user text, real voice recordings, mic or loudspeaker. Only synthetic DE/EN phrases are accepted. Tests require local installed Microsoft Hedda Desktop (de-DE) and Microsoft David Desktop (en-US): report a missing voice as unsupported; do not install voices, change OS settings, or substitute one silently. Run on Windows x64, same account as app, local Python 3 and Node.js (node:test). Windows SDK and compatible clang/linker discoverable locally. No network or Codex/Work. Do not launch the executable by double-clicking.

Copy the manifest-listed source files to a fresh scratch directory; paths are relative to its root. Set `$archive` to your already-cached official archive path (do not trust a globally installed or previously extracted compiler). Expected SHA256 is exactly 99ce754484151e748bb0a02d67c5e2889c25ba56f1b1a805a28bc4d96d3f3cbb (Blood 0.0.26 Windows x64). In PowerShell from fresh scratch:

```powershell
$archive = 'C:\path\to\offline\blood-0.0.26-windows-x86_64.zip'
if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash.ToLowerInvariant() -ne '99ce754484151e748bb0a02d67c5e2889c25ba56f1b1a805a28bc4d96d3f3cbb') { throw 'Compiler hash mismatch' }
$root = (Get-Location).Path
Expand-Archive -LiteralPath $archive -DestinationPath (Join-Path $root 'compiler')
$compiler = Join-Path $root 'compiler\bin\blood.exe'
$db = Join-Path $root 'db'
$env:BLOOD_JOBS = '1'
& $compiler --version
Push-Location (Join-Path $root 'prototype')
try {
  & $compiler --db $db check
  if ($LASTEXITCODE) { throw 'check failed' }
  & $compiler --db $db lint
  if ($LASTEXITCODE) { throw 'lint failed' }
  & $compiler --db $db build dotty_sapi_probe.main --offline -o (Join-Path $root 'dotty-sapi-render-fixture.exe')
  if ($LASTEXITCODE) { throw 'build failed' }
} finally { Pop-Location }
node --test lifecycle.test.cjs
if ($LASTEXITCODE) { throw 'lifecycle failed' }
python compare-render.py
if ($LASTEXITCODE) { throw 'comparison failed' }
```

All fixture subprocesses are hidden by the test scripts. `compare-render.py` generates synthetic *.wav and render-results.json in scratch only; they are not source/deliverable and should not be committed. No audio playback. For measured comparison see NOTES.md; correlation is not perceptual-quality proof. No signing or separate binary redistribution. The fixture accepts D/E/d/e/T only and is not a general-purpose handler.

Source manifest includes prototype/main.blood, prototype/package.blood, prototype/sapi_render_fixture.c, reference-render.py, compare-render.py, lifecycle.test.cjs, NOTES.md, REPRODUCE.md, PLATFORM-SERVICES.md. No logs, generated PCM/WAV, results JSON, compiler, DB, binary, installed voice labels beyond synthetic chosen fixture names. MANIFEST.sha256 lists the digest per source file, itself unlisted.
