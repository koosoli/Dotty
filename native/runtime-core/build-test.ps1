param([Parameter(Mandatory=$true)][string]$Toolchain,
 [Parameter(Mandatory=$true)][string]$SyntheticSettingsFrames,
 [Parameter(Mandatory=$true)][string]$SyntheticAvatarRGBA)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$archive=Join-Path $Toolchain 'blood-0.0.26-windows-x86_64.zip'
if((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne '99ce754484151e748bb0a02d67c5e2889c25ba56f1b1a805a28bc4d96d3f3cbb'){throw 'Pinned Blood compiler archive mismatch'}
$blood=Join-Path $Toolchain 'release/bin/blood.exe'
if((& $blood --version) -notmatch '^blood 0\.0\.26\b'){throw 'Unexpected Blood compiler'}
$frames=(Resolve-Path -LiteralPath $SyntheticSettingsFrames).Path;$pixels=(Resolve-Path -LiteralPath $SyntheticAvatarRGBA).Path
$scratch=Join-Path $root ('dist\native-runtime-core-'+[Guid]::NewGuid().ToString('N'))
python (Join-Path $PSScriptRoot 'prepare.py') $scratch
if($LASTEXITCODE -ne 0){throw 'Pure runtime assembly failed'}
$env:BLOOD_JOBS='1';$db=Join-Path $scratch 'db'
Push-Location (Join-Path $scratch 'prototype')
try{
 foreach($verb in 'check','test','lint'){& $blood --db $db $verb;if($LASTEXITCODE -ne 0){throw "Blood $verb failed"}}
 & $blood --db $db build dotty --emit cdylib --emit-header "$scratch\runtime-core.h" --offline -o "$scratch\runtime-core.dll"
 if($LASTEXITCODE -ne 0){throw 'Native runtime build failed'}
}finally{Pop-Location}
node (Join-Path $root 'native/shared-core/wasm-oracle.cjs') "$scratch\oracle.json"
if($LASTEXITCODE -ne 0){throw 'WASM source/ABI oracle failed'}
python (Join-Path $root 'native/shared-core/verify.py') "$scratch\runtime-core.dll" "$scratch\oracle.json"
if($LASTEXITCODE -ne 0){throw 'Shared core ABI mismatch'}
python (Join-Path $PSScriptRoot 'verify-extra.py') "$scratch\runtime-core.dll" $frames $pixels
if($LASTEXITCODE -ne 0){throw 'Combined runtime modules mismatch'}
# Only after all existing synthetic fixture gates succeed, verify the newly
# built DLL's fixed pure embedded identity against exact assembled sources.
$identityJson=python (Join-Path $PSScriptRoot 'version_proof.py') verify-build $scratch (Join-Path $scratch 'prototype')
if($LASTEXITCODE -ne 0){throw 'Native runtime build-info/source proof mismatch'}
$identity=($identityJson -join "`n") | ConvertFrom-Json
@{schema='dotty-runtime-proof-v1';compiler_archive_sha256='99ce754484151e748bb0a02d67c5e2889c25ba56f1b1a805a28bc4d96d3f3cbb';verified_fixture_suite=$true;verified_build_info=$true;runtime_binding=$identity.runtime_binding;artifacts=$identity.artifacts} | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath (Join-Path $scratch 'verified-runtime.json') -Encoding UTF8
# Verify exact disk artifacts and binding before publishing path; no DLL load here.
python (Join-Path $PSScriptRoot 'version_proof.py') binding $scratch | Out-Null
if($LASTEXITCODE -ne 0){throw 'Final runtime proof mismatch'}
Write-Output $scratch
