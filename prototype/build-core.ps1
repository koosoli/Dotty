# Build the isolated experimental Blood core from exactly the pinned release.
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$tool = Join-Path $root 'toolchain/blood-0.0.26'
$archive = Join-Path $tool 'blood-0.0.26-windows-x86_64.zip'
$expected = '99ce754484151e748bb0a02d67c5e2889c25ba56f1b1a805a28bc4d96d3f3cbb'
if (!(Test-Path -LiteralPath $archive)) { throw 'Download the official pinned Windows archive into toolchain/blood-0.0.26 first.' }
if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne $expected) { throw 'Blood archive checksum mismatch' }
$blood = Join-Path $tool 'release/bin/blood.exe'
if (!(Test-Path -LiteralPath $blood)) { throw 'Extract verified archive into toolchain/blood-0.0.26/release' }
if ((& $blood --version) -notmatch '^blood 0\.0\.26\b') { throw 'Unexpected Blood compiler' }
$db = Join-Path $root 'toolchain/blood-db'
Push-Location $PSScriptRoot
try {
 foreach ($verb in @('check','test','lint')) {
  & $blood --db $db $verb
  if ($LASTEXITCODE -ne 0) { throw "Blood $verb failed" }
 }
 & $blood --db $db build dotty --target wasm32-unknown-unknown --emit cdylib -o ../app/dotty-core.wasm
 if ($LASTEXITCODE -ne 0) { throw 'Blood WASM build failed' }
} finally { Pop-Location }
