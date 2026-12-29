# Reproduce offline on Windows x64

Requires already-cached official Blood 0.0.26 x64 zip, installed supported Windows SDK/clang/linker, Node and Python, and local same-account Microsoft Hedda Desktop de-DE plus David Desktop en-US. No voice installation or network needed; if missing, report unsupported. From fresh isolated scratch with manifest-listed files only:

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
  & $compiler --db $db build dotty_sapi_bounded.main --offline -o (Join-Path $root 'dotty-sapi-render.exe')
  if ($LASTEXITCODE) { throw 'build failed' }
} finally { Pop-Location }
node --test bounded.test.cjs
if ($LASTEXITCODE) { throw 'lifecycle failed' }
python compare-render.py
if ($LASTEXITCODE) { throw 'comparison failed' }
```

All test render subprocesses hidden. Comparison emits synthetic aggregate results JSON only in isolated scratch (not a deliverable). Never open produced PCM in a player. Only run defined synthetic test harness. No actual playback or device capture. Source-only archive contains no executable, cache, generated WAV, logs, or benchmark JSON. Manifest SHA256 covers each source.
