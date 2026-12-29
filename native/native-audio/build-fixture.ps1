param([Parameter(Mandatory=$true)][string]$Archive)
$ErrorActionPreference='Stop'
$root=$PSScriptRoot
$Archive=(Resolve-Path -LiteralPath $Archive).Path
$expected='99ce754484151e748bb0a02d67c5e2889c25ba56f1b1a805a28bc4d96d3f3cbb'
if ((Get-FileHash -LiteralPath $Archive -Algorithm SHA256).Hash.ToLowerInvariant() -ne $expected) { throw 'Compiler hash mismatch' }
$compilerDir=Join-Path $root 'verified-compiler'
if (Test-Path -LiteralPath $compilerDir) { throw 'Use fresh isolated source scratch; compiler output already exists' }
Expand-Archive -LiteralPath $Archive -DestinationPath $compilerDir
$compiler=Join-Path $compilerDir 'bin/blood.exe'
if ((& $compiler --version) -notmatch '^blood 0\.0\.26\b') {throw 'Unexpected compiler version'}
$env:BLOOD_JOBS='1'
Push-Location (Join-Path $root 'worker')
try {
  foreach ($verb in @('check','lint')) {
    & $compiler --db (Join-Path $root 'worker-db') $verb
    if ($LASTEXITCODE) {throw "$verb failed"}
  }
  & $compiler --db (Join-Path $root 'worker-db') build dotty_sapi_bounded.main --offline -o (Join-Path $root 'dotty-sapi-render.exe')
  if ($LASTEXITCODE) {throw 'bounded worker build failed'}
} finally {Pop-Location}
$hex=(Get-FileHash -LiteralPath (Join-Path $root 'dotty-sapi-render.exe') -Algorithm SHA256).Hash
$bytes=for($i=0;$i -lt 64;$i+=2){'0x'+$hex.Substring($i,2)}
[IO.File]::WriteAllText((Join-Path $root 'prototype/worker_sha.h'),"static const unsigned char WORKER_SHA256[32]={"+($bytes -join ',')+"};",[Text.UTF8Encoding]::new($false))
Push-Location (Join-Path $root 'prototype')
try {
  foreach ($verb in @('check','test','lint')) {
    & $compiler --db (Join-Path $root 'host-db') $verb
    if ($LASTEXITCODE) {throw "$verb failed"}
  }
  & $compiler --db (Join-Path $root 'host-db') build dotty_native_audio.main --offline -o (Join-Path $root 'dotty-native-audio.exe')
  if ($LASTEXITCODE) {throw 'native host build failed'}
} finally {Pop-Location}
python (Join-Path $root 'fixture-test.py')
if($LASTEXITCODE){throw 'synthetic fixture tests failed'}
