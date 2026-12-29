param([Parameter(Mandatory=$true)][string]$Archive,
      [Parameter(Mandatory=$true)][string]$RuntimeDirectory,
      [Parameter(Mandatory=$true)][string]$RuntimeDllSha256,
      [Parameter(Mandatory=$true)][string]$RuntimeLibSha256,
      [Parameter(Mandatory=$true)][string]$RuntimeHeaderSha256,
      [Parameter(Mandatory=$true)][string]$NativeRoot,
      [switch]$MemoryOnlySynthetic)
$ErrorActionPreference='Stop';$root=$PSScriptRoot
$Archive=(Resolve-Path -LiteralPath $Archive).Path
if((Get-FileHash -LiteralPath $Archive -Algorithm SHA256).Hash -ne '99CE754484151E748BB0A02D67C5E2889C25BA56F1B1A805A28BC4D96D3F3CBB'){throw 'compiler archive mismatch'}
foreach($x in @(@('runtime-core.dll',$RuntimeDllSha256),@('runtime-core.lib',$RuntimeLibSha256),@('runtime-core.h',$RuntimeHeaderSha256))){$f=Join-Path $RuntimeDirectory $x[0];if((Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash -ne $x[1]){throw 'verified runtime mismatch'};Copy-Item -LiteralPath $f -Destination $root}
foreach($d in @('compiler','gate','worker')){if(Test-Path -LiteralPath "$root/$d"){throw 'fresh scratch required'}}
Expand-Archive -LiteralPath $Archive -DestinationPath "$root/compiler"; $blood=Join-Path $root 'compiler/bin/blood.exe';if((& $blood --version) -notmatch '^blood 0\.0\.26\b'){throw 'compiler version mismatch'}
New-Item -ItemType Directory -Path "$root/gate","$root/worker" | Out-Null
Copy-Item -LiteralPath "$root/main.blood","$root/package.blood" -Destination "$root/gate"
Copy-Item -LiteralPath "$root/worker.blood" -Destination "$root/worker/main.blood";Copy-Item -LiteralPath "$root/worker-package.blood" -Destination "$root/worker/package.blood";Copy-Item -LiteralPath "$root/sapi_render_stream.c" -Destination "$root/worker"
Copy-Item -LiteralPath "$NativeRoot/native/tts-session/tts-session.hpp","$NativeRoot/native/voice-policy/voice-host.hpp" -Destination $root
$env:BLOOD_JOBS='1'
Push-Location "$root/gate";try{foreach($verb in @('test','lint')){& $blood --db "$root/gate-db" $verb;if($LASTEXITCODE){throw 'gate test/lint failed'}};& $blood --db "$root/gate-db" build dotty_sapi_stream.main --emit cdylib --offline -o "$root/stream-gate.dll";if($LASTEXITCODE){throw 'gate DLL failed'}}finally{Pop-Location}
Push-Location "$root/worker";try{foreach($verb in @('check','lint')){& $blood --db "$root/worker-db" $verb;if($LASTEXITCODE){throw 'worker check/lint failed'}};& $blood --db "$root/worker-db" build dotty_sapi_stream_worker.main --offline -o "$root/dotty-sapi-stream-render.exe";if($LASTEXITCODE){throw 'worker build failed'}}finally{Pop-Location}
$hex=(Get-FileHash -LiteralPath "$root/dotty-sapi-stream-render.exe" -Algorithm SHA256).Hash;$bytes=for($i=0;$i -lt 64;$i+=2){'0x'+$hex.Substring($i,2)};[IO.File]::WriteAllText("$root/stream_worker_sha.h","static const unsigned char STREAM_WORKER_SHA256[32]={"+($bytes -join ',')+"};",[Text.UTF8Encoding]::new($false))
Push-Location $root;try{
 & clang-cl.exe /nologo /W4 /WX /MD /TC /c stream_job.c;if($LASTEXITCODE){throw 'parent C compile failed'}
 & cl.exe /nologo /std:c++20 /EHsc /utf-8 /W4 /WX /O1 /MD stream-fixture.cpp stream-gate.lib runtime-core.lib /Fe:stream-fixture.exe;if($LASTEXITCODE){throw 'fake fixture build failed'}
 python -c "import subprocess;r=subprocess.run(['stream-fixture.exe'],creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,timeout=10);print(r.stdout,r.stderr);assert r.returncode==0";if($LASTEXITCODE){throw 'fake fixture failed'}
 & cl.exe /nologo /std:c++20 /EHsc /utf-8 /W4 /WX /O1 /MD stream-actual-fixture.cpp stream_job.obj stream-gate.lib runtime-core.lib bcrypt.lib /Fe:stream-actual-fixture.exe;if($LASTEXITCODE){throw 'actual fixture build failed'}
 if($MemoryOnlySynthetic){python -c "import subprocess;r=subprocess.run(['stream-actual-fixture.exe'],creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,timeout=70);print(r.stdout,r.stderr);assert r.returncode==0";if($LASTEXITCODE){throw 'actual memory-only fixture failed'}}
}finally{Pop-Location}
