param([Parameter(Mandatory=$true)][string]$Archive,
      [Parameter(Mandatory=$true)][string]$RuntimeDirectory,
      [Parameter(Mandatory=$true)][string]$RuntimeDllSha256,
      [Parameter(Mandatory=$true)][string]$RuntimeLibSha256)
$ErrorActionPreference='Stop'
$root=$PSScriptRoot; $Archive=(Resolve-Path -LiteralPath $Archive).Path
if((Get-FileHash -LiteralPath $Archive -Algorithm SHA256).Hash -ne '99ce754484151e748bb0a02d67c5e2889c25ba56f1b1a805a28bc4d96d3f3cbb'){throw 'compiler hash'}
$RuntimeDirectory=(Resolve-Path -LiteralPath $RuntimeDirectory).Path
$dll=Join-Path $RuntimeDirectory 'runtime-core.dll';$lib=Join-Path $RuntimeDirectory 'runtime-core.lib'
if((Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash -ne $RuntimeDllSha256 -or (Get-FileHash -LiteralPath $lib -Algorithm SHA256).Hash -ne $RuntimeLibSha256){throw 'runtime artifact mismatch'}
$compilerDir=Join-Path $root 'verified-compiler';if(Test-Path -LiteralPath $compilerDir){throw 'fresh isolated scratch required'}
Expand-Archive -LiteralPath $Archive -DestinationPath $compilerDir
$compiler=Join-Path $compilerDir 'bin/blood.exe';if((& $compiler --version) -notmatch '^blood 0\.0\.26\b'){throw 'compiler version'}
$env:BLOOD_JOBS='1'
Push-Location (Join-Path $root 'worker')
try {
 foreach($verb in 'check','lint'){& $compiler --db "$root/worker-db" $verb;if($LASTEXITCODE){throw "$verb failed"}}
 & $compiler --db "$root/worker-db" build dotty_sapi_bounded.main --offline -o "$root/dotty-sapi-render.exe"
 if($LASTEXITCODE){throw 'worker build'}
} finally {Pop-Location}
$hex=(Get-FileHash -LiteralPath "$root/dotty-sapi-render.exe" -Algorithm SHA256).Hash
$bytes=for($i=0;$i -lt 64;$i+=2){'0x'+$hex.Substring($i,2)}
[IO.File]::WriteAllText("$root/adapters/worker_sha.h",'static const unsigned char WORKER_SHA256[32]={'+($bytes -join ',')+'};')
Copy-Item -LiteralPath $dll -Destination "$root/runtime-core.dll"
# Run from local x64 VS Developer PowerShell, LLVM clang-cl on PATH and local SDK.
Push-Location $root
try {
 & clang-cl.exe /nologo /c /W4 /WX /MD /TC adapters/audio_job.c adapters/sapi_list.c adapters/fake_sink.c adapters/wasapi_sink.c
 if($LASTEXITCODE){throw 'adapter compile'}
 & cl.exe /nologo /std:c++20 /EHsc /utf-8 /W4 /WX /O1 /MD /c win-nano-pack.cpp
 if($LASTEXITCODE){throw 'pack object compile'}
 # NEVER link wasapi_sink.obj or win-nano-pack.obj to synthetic fixture.
 & cl.exe /nologo /std:c++20 /EHsc /utf-8 /W4 /WX /O1 /MD fixture.cpp audio_job.obj sapi_list.obj fake_sink.obj $lib bcrypt.lib ole32.lib sapi.lib uuid.lib /Fe:fixture.exe
 if($LASTEXITCODE){throw 'synthetic fixture build'}
 python fixture-test.py
 if($LASTEXITCODE){throw 'synthetic fixture failed or unavailable (check read-only installed voice label list)'}
} finally {Pop-Location}
