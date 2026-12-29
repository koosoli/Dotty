param([Parameter(Mandatory=$true)][string]$Toolchain)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$archive=Join-Path $Toolchain 'blood-0.0.26-windows-x86_64.zip'
if((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne '99ce754484151e748bb0a02d67c5e2889c25ba56f1b1a805a28bc4d96d3f3cbb'){throw 'Pinned Blood compiler archive mismatch'}
$blood=Join-Path $Toolchain 'release/bin/blood.exe'
if((& $blood --version) -notmatch '^blood 0\.0\.26\b'){throw 'Unexpected Blood compiler'}
$dist=Join-Path $root 'dist';$scratch=Join-Path $dist ('native-core-'+[Guid]::NewGuid().ToString('N'))
[void](New-Item -ItemType Directory -Path $scratch)
Copy-Item -LiteralPath (Join-Path $root 'prototype') -Destination $scratch -Recurse
$db=Join-Path $scratch 'db';$env:BLOOD_JOBS='1'
Push-Location (Join-Path $scratch 'prototype')
try{
 foreach($verb in 'check','test','lint'){& $blood --db $db $verb;if($LASTEXITCODE -ne 0){throw "Blood $verb failed"}}
 & $blood --db $db build dotty --emit cdylib --emit-header "$scratch\dotty-core.h" -o "$scratch\dotty-core.dll"
 if($LASTEXITCODE -ne 0){throw 'Native shared core build failed'}
}finally{Pop-Location}
node (Join-Path $PSScriptRoot 'wasm-oracle.cjs') "$scratch\oracle.json"
if($LASTEXITCODE -ne 0){throw 'WASM source/ABI oracle failed'}
python (Join-Path $PSScriptRoot 'verify.py') "$scratch\dotty-core.dll" "$scratch\oracle.json"
if($LASTEXITCODE -ne 0){throw 'Native ABI mismatch'}
Write-Output $scratch
