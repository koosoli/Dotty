param([switch]$Execute,[Parameter(Mandatory=$true)][string]$Repo,[Parameter(Mandatory=$true)][string]$Base117,[Parameter(Mandatory=$true)][string]$DictationSource,[Parameter(Mandatory=$true)][string]$TimelineSource,[Parameter(Mandatory=$true)][string]$TimelineReceipt,[Parameter(Mandatory=$true)][string]$PriorSuite,[Parameter(Mandatory=$true)][string]$TransferProof,[Parameter(Mandatory=$true)][string]$Toolchain,[Parameter(Mandatory=$true)][string]$SyntheticSettingsFrames,[Parameter(Mandatory=$true)][string]$SyntheticAvatarRGBA,[Parameter(Mandatory=$true)][string]$SyntheticConnectedIdleSource,[Parameter(Mandatory=$true)][string]$DisabledPicker,[Parameter(Mandatory=$true)][string]$SyntheticNormalization,[Parameter(Mandatory=$true)][string]$VerifiedMemoryWorkerRoot,[string]$Vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207',[string]$SdkVersion='10.0.26100.0')
$ErrorActionPreference='Stop';if(!$Execute){throw 'Execute only after granted compiler slot'};$env:BLOOD_JOBS='1';$root=(Resolve-Path -LiteralPath $Repo).Path;$base=(Resolve-Path -LiteralPath $Base117).Path;$suite=(Resolve-Path -LiteralPath $PriorSuite).Path;$transfer=(Resolve-Path -LiteralPath $TransferProof).Path;$Toolchain=(Resolve-Path -LiteralPath $Toolchain).Path;$runtimeTools=Join-Path $root 'native/runtime-core'
$archive=Join-Path $Toolchain 'blood-0.0.26-windows-x86_64.zip';if((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne '99ce754484151e748bb0a02d67c5e2889c25ba56f1b1a805a28bc4d96d3f3cbb'){throw 'Pinned Blood compiler archive mismatch'}
$blood=Join-Path $Toolchain 'release/bin/blood.exe';if((& $blood --version) -notmatch '^blood 0\.0\.26\b'){throw 'Unexpected Blood compiler'}
$frames=(Resolve-Path -LiteralPath $SyntheticSettingsFrames).Path;$pixels=(Resolve-Path -LiteralPath $SyntheticAvatarRGBA).Path;$idle=(Resolve-Path -LiteralPath $SyntheticConnectedIdleSource).Path
$scratch=Join-Path $root ('dist\native-runtime-core-'+[Guid]::NewGuid().ToString('N'));python (Join-Path $PSScriptRoot 'prepare-118.py') $root $base $scratch;if($LASTEXITCODE){throw 'Exact isolated 118 source assembly failed'}
$db=Join-Path $scratch 'db';$clock=[Diagnostics.Stopwatch]::StartNew();Push-Location (Join-Path $scratch 'prototype')
try{foreach($verb in 'check','test','lint'){& $blood --db $db $verb;if($LASTEXITCODE){throw "Blood $verb failed"}};& $blood --db $db build dotty --emit cdylib --emit-header "$scratch\runtime-core.h" --offline -o "$scratch\runtime-core.dll";if($LASTEXITCODE){throw 'Native 118 build failed'}}finally{Pop-Location}
$clock.Stop();Write-Output "Pinned single-job check/test/lint/build elapsed $($clock.Elapsed.TotalSeconds) s"
# Prior core and independent profile-free synthetic fixture suite.
& node (Join-Path $root 'native/shared-core/wasm-oracle.cjs') "$scratch\oracle.json";if($LASTEXITCODE){throw 'WASM source/ABI oracle failed'}
& python (Join-Path $root 'native/shared-core/verify.py') "$scratch\runtime-core.dll" "$scratch\oracle.json";if($LASTEXITCODE){throw 'Shared core ABI mismatch'}
& python (Join-Path $runtimeTools 'verify-extra.py') "$scratch\runtime-core.dll" $frames $pixels;if($LASTEXITCODE){throw 'Combined runtime modules mismatch'}
& python (Join-Path $root 'native/voice-policy/verify-policy.py') (Join-Path $root 'app') "$scratch\runtime-core.dll";if($LASTEXITCODE){throw 'Prior voice-policy parity failed'}
& python (Join-Path $root 'native/motion-scheduler/verify-motion.py') "$scratch\runtime-core.dll";if($LASTEXITCODE){throw 'Prior motion source parity failed'}
$disabled=(Resolve-Path -LiteralPath $DisabledPicker).Path;$disabledFixture=Join-Path (Split-Path $disabled -Parent) 'wire_disabled_fixture.py';if((Get-FileHash -LiteralPath $disabled).Hash -ne '7218636410D63D9C7967261063389A6DDE752D6651B5AD3220B94029266E7BCF' -or (Get-FileHash -LiteralPath $disabledFixture).Hash -ne 'F5A778567D697D048981CFBB1121793C8613A2445D7B2C8769FD18E2A458E9AE'){throw 'Pinned disabled picker/fixture mismatch'}
& python $disabledFixture;if($LASTEXITCODE){throw 'Prior disabled picker guard proof failed'}
& python (Join-Path $suite 'verify-picker.py') $disabled "$scratch\runtime-core.dll";if($LASTEXITCODE){throw 'Unified picker wire differential failed'}
& python (Join-Path $suite 'verify-plateau-schedule.py') "$scratch\runtime-core.dll" $idle;if($LASTEXITCODE){throw 'Connected-idle schedule proof failed'}
# New image and receive differential against the SAME unified DLL, not separate
# standalone candidate binaries. No windows, account, devices or profile.
foreach($f in @('delivery-fixture.cpp','receive-reducer-fixture.cpp','blood-reply-lifecycle.hpp','legacy-reply-lifecycle.hpp')){Copy-Item -LiteralPath (Join-Path $suite $f) -Destination $scratch};Copy-Item -LiteralPath "$scratch\runtime-core.h" -Destination "$scratch\image-delivery.h"
$sdk=Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Windows Kits/10';$env:PATH="$Vc\bin\Hostx64\x64;"+$env:PATH;$env:INCLUDE="$Vc\include;$sdk\Include\$SdkVersion\ucrt;$sdk\Include\$SdkVersion\shared;$sdk\Include\$SdkVersion\um";$env:LIB="$Vc\lib\x64;$sdk\Lib\$SdkVersion\ucrt\x64;$sdk\Lib\$SdkVersion\um\x64"
Push-Location $scratch
try{foreach($name in @('delivery-fixture','receive-reducer-fixture')){& clang-cl /nologo /std:c++20 /EHsc /utf-8 /O2 /MD "$name.cpp" "/Fe$name.exe" /link runtime-core.lib;if($LASTEXITCODE){throw "$name compile failed"};$proc=Start-Process -FilePath "$scratch\$name.exe" -WindowStyle Hidden -RedirectStandardOutput "$scratch\$name.stdout.log" -RedirectStandardError "$scratch\$name.stderr.log" -Wait -PassThru;Get-Content -LiteralPath "$scratch\$name.stdout.log","$scratch\$name.stderr.log";if($proc.ExitCode){throw "$name parity failed"}}}finally{Pop-Location}
# Same unified DLL: prior exact original JS normalization corpus and bounded
# DSR2 stream fixture. No separate stream-gate.dll and no actual audio endpoint.
$norm=(Resolve-Path -LiteralPath $SyntheticNormalization).Path;& python (Join-Path $suite 'verify-normalization.py') "$scratch\runtime-core.dll" $norm;if($LASTEXITCODE){throw 'Unified speech normalization parity failed'}
foreach($f in @('stream-fixture.cpp','stream-actual-fixture.cpp','stream-host.hpp','tts-session.hpp','voice-host.hpp','stream_job.c','stream_worker_sha.h')){Copy-Item -LiteralPath (Join-Path $suite $f) -Destination $scratch}
$memoryRoot=(Resolve-Path -LiteralPath $VerifiedMemoryWorkerRoot).Path;$worker=Join-Path $memoryRoot 'dotty-sapi-stream-render.exe';if((Get-FileHash -LiteralPath $worker -Algorithm SHA256).Hash -ne '1879B8CB34C7BAC5C6911D52F360E76CD660E6ED62CE7CC6C2CCA6348F52981A' -or (Get-FileHash -LiteralPath "$scratch\stream_worker_sha.h" -Algorithm SHA256).Hash -ne '1B36C744AA0F1C49F99C577D9D46486AA8257073C0A37AF0A1B8C4C79C6321C5'){throw 'Verified fixed memory-only helper mismatch'}
Copy-Item -LiteralPath $worker -Destination "$scratch\dotty-sapi-stream-render.exe";if(Test-Path -LiteralPath "$scratch\stream-gate.dll"){throw 'Unexpected separate stream gate DLL'}
Push-Location $scratch
try{& clang-cl /nologo /std:c++20 /EHsc /utf-8 /W4 /WX /O1 /MD stream-fixture.cpp /Festream-fixture.exe /link runtime-core.lib;if($LASTEXITCODE){throw 'Unified fake stream compile failed'};& clang-cl /nologo /W4 /WX /O1 /MD /TC /c stream_job.c;if($LASTEXITCODE){throw 'Memory-only worker boundary compile failed'};& clang-cl /nologo /std:c++20 /EHsc /utf-8 /W4 /WX /O1 /MD stream-actual-fixture.cpp stream_job.obj /Festream-actual-fixture.exe /link runtime-core.lib bcrypt.lib;if($LASTEXITCODE){throw 'Unified actual memory stream fixture compile failed'};
# Actual prior verified SAPI child uses only fixed synthetic phrase and a
# bounded memory IStream; fixture uses null sink. No actual output or mic.
& python -c "import subprocess,sys,pathlib; p=pathlib.Path('.').resolve(); r=subprocess.run([str(p/'stream-fixture.exe')],cwd=p,creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,timeout=15);sys.stdout.buffer.write(r.stdout);sys.stderr.buffer.write(r.stderr);raise SystemExit(r.returncode)";if($LASTEXITCODE){throw 'Unified fake stream parity failed'}
& python -c "import subprocess,sys,pathlib; p=pathlib.Path('.').resolve(); r=subprocess.run([str(p/'stream-actual-fixture.exe')],cwd=p,creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,timeout=70);sys.stdout.buffer.write(r.stdout);sys.stderr.buffer.write(r.stderr);raise SystemExit(r.returncode)";if($LASTEXITCODE){throw 'Unified actual synthetic memory-only SAPI proof failed'}
}finally{Pop-Location}
& python (Join-Path $transfer 'verify-transfer.py') "$scratch\runtime-core.dll";if($LASTEXITCODE){throw 'Exact unified transfer ABI failed'}
# New standalone-verified pure film and reply fit/timeout, same actual unified DLL.
$film=Join-Path $root 'app/film.js';& node (Join-Path $root 'native/runtime-116-verified/film-oracle.cjs') $film "$scratch\film-oracle.json";if($LASTEXITCODE){throw 'Exact film source oracle failed'}
& python (Join-Path $root 'native/runtime-116-verified/verify-film.py') "$scratch\runtime-core.dll" "$scratch\film-oracle.json" $film;if($LASTEXITCODE){throw 'Unified film model/sampling parity failed'}
foreach($f in @('bubble-estimate-fixture.cpp','panel-timeout-fixture.cpp','reply-fit.hpp','reply-lifecycle.hpp')){Copy-Item -LiteralPath (Join-Path (Join-Path $root 'native/runtime-116-verified') $f) -Destination $scratch}
Push-Location $scratch
try{foreach($name in @('bubble-estimate-fixture','panel-timeout-fixture')){& clang-cl /nologo /std:c++20 /EHsc /utf-8 /O2 /MD "$name.cpp" "/Fe$name.exe" /link runtime-core.lib;if($LASTEXITCODE){throw "$name unified compile failed"};$proc=Start-Process -FilePath "$scratch\$name.exe" -WindowStyle Hidden -RedirectStandardOutput "$scratch\$name.stdout.log" -RedirectStandardError "$scratch\$name.stderr.log" -Wait -PassThru;Get-Content -LiteralPath "$scratch\$name.stdout.log","$scratch\$name.stderr.log";if($proc.ExitCode){throw "$name unified parity failed"}}}finally{Pop-Location}
# Prior complete core/extra/voice/motion/picker/image/receive and new same-DLL
# normalization + stream gates must all pass before exact embedded identity.
# All prior complete core/extra/voice/motion/picker and new same-DLL synthetic
# checks passed; verify exact embedded identity before producing receipt.
# Additional independently verified modules, same unified runtime only.
$dict=(Resolve-Path -LiteralPath $DictationSource).Path;$timeline=(Resolve-Path -LiteralPath $TimelineSource).Path
foreach($n in 'differential.cpp','transcript_policy.h','recognizer_adapter.h'){Copy-Item -LiteralPath (Join-Path $dict $n) -Destination $scratch}
Push-Location $scratch
try{& clang-cl /nologo /std:c++20 /EHsc /utf-8 /W4 /WX /O1 /MD differential.cpp /Fedictation-differential.exe /link runtime-core.lib;if($LASTEXITCODE){throw 'Same-DLL dictation differential compile failed'};& python -c "import subprocess,sys,pathlib;p=pathlib.Path('.').resolve();r=subprocess.run([str(p/'dictation-differential.exe')],cwd=p,creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,timeout=20);sys.stdout.buffer.write(r.stdout);sys.stderr.buffer.write(r.stderr);raise SystemExit(r.returncode)";if($LASTEXITCODE){throw 'Same-DLL dictation differential failed'}}finally{Pop-Location}
& node (Join-Path $timeline 'timeline-oracle.cjs') $film "$scratch\timeline-oracle.json";if($LASTEXITCODE){throw 'Original timeline oracle failed'}
& python (Join-Path $timeline 'verify-timeline.py') "$scratch\runtime-core.dll" "$scratch\timeline-oracle.json" $film;if($LASTEXITCODE){throw 'Same-DLL timeline differential failed'}
# Same unified DLL local UTF16 source parity, no profile access.
foreach($n in 'oracle.hpp','local-settings-text-fixture.cpp'){Copy-Item -LiteralPath (Join-Path $PSScriptRoot $n) -Destination $scratch}
Push-Location $scratch
try{
 & clang-cl /nologo /std:c++20 /EHsc /utf-8 /O2 /MD local-settings-text-fixture.cpp /Folocal-settings-text-fixture.obj /Felocal-settings-text-fixture.exe /link runtime-core.lib
 if($LASTEXITCODE){throw 'Same-DLL local u16 differential compile failed'}
 & python -c "import subprocess,sys,pathlib;p=pathlib.Path('.').resolve();r=subprocess.run([str(p/'local-settings-text-fixture.exe')],cwd=p,creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,timeout=60);sys.stdout.buffer.write(r.stdout);sys.stderr.buffer.write(r.stderr);raise SystemExit(r.returncode)"
 if($LASTEXITCODE){throw 'Same-DLL local u16 differential failed'}
}finally{Pop-Location}
# Same unified runtime118 direct typed DPS1 parity and host packing benchmark.
if((Get-FileHash -LiteralPath $frames).Hash -ne '8FF980DF17B349B5694ABE58A9A88F26E5DA48BBE83C796BCB33C1B794683F1E'){throw 'Exact original synthetic settings frames mismatch'}
& python (Join-Path $PSScriptRoot 'verify-dps1.py') "$scratch\runtime-core.dll" $frames;if($LASTEXITCODE){throw 'Same-DLL exact typed DPS1 differential failed'}
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'host-benchmark.cpp') -Destination $scratch
# Generated header alias only; link the same runtime-core.lib, not a second DLL.
Copy-Item -LiteralPath "$scratch\runtime-core.h" -Destination "$scratch\settingsprobe.h"
& python -c "import json,pathlib,sys; f=json.loads(pathlib.Path(sys.argv[1]).read_text(encoding='utf-8-sig'));assert len(f)==3660;pathlib.Path(sys.argv[2]).write_text(''.join(x.lower()+'\n' for x in f),encoding='ascii')" $frames "$scratch\frames.hex";if($LASTEXITCODE){throw 'Generate exact host corpus failed'}
Push-Location $scratch
try{
 & clang-cl /nologo /std:c++20 /EHsc /utf-8 /O2 /MD host-benchmark.cpp /Fohost-benchmark.obj /Fehost-benchmark.exe /link runtime-core.lib
 if($LASTEXITCODE){throw 'Same-DLL DPS1 host benchmark compile failed'}
 & python -c "import subprocess,sys,pathlib;p=pathlib.Path('.').resolve();r=subprocess.run([str(p/'host-benchmark.exe')],cwd=p,creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,timeout=90);sys.stdout.buffer.write(r.stdout);sys.stderr.buffer.write(r.stderr);raise SystemExit(r.returncode)"
 if($LASTEXITCODE){throw 'Same-DLL DPS1 host parity failed'}
}finally{Pop-Location}
$identityJson=python (Join-Path $runtimeTools 'version_proof.py') verify-build $scratch (Join-Path $scratch 'prototype');if($LASTEXITCODE){throw 'Native runtime build-info/source proof mismatch'};$identity=($identityJson -join "`n")|ConvertFrom-Json
if($identity.runtime_binding.export_count -ne 118){throw 'Expected exactly 118 exports'}
@{schema='dotty-runtime-proof-v1';compiler_archive_sha256='99ce754484151e748bb0a02d67c5e2889c25ba56f1b1a805a28bc4d96d3f3cbb';verified_fixture_suite=$true;verified_build_info=$true;runtime_binding=$identity.runtime_binding;artifacts=$identity.artifacts} | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath (Join-Path $scratch 'verified-runtime.json') -Encoding UTF8
python (Join-Path $runtimeTools 'version_proof.py') binding $scratch;if($LASTEXITCODE){throw 'Final exact runtime proof mismatch'}
Write-Output "Verified 118 runtime (synthetic only): $scratch"