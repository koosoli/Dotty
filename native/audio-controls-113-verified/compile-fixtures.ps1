param([switch]$Compile)
$ErrorActionPreference='Stop'
if(!$Compile){throw 'Explicit compiler-slot approval required; pass -Compile only after coordinator handoff.'}
Set-Location -LiteralPath $PSScriptRoot
$proof=Get-Content -LiteralPath 'verified-runtime.json' -Raw|ConvertFrom-Json
if(!$proof.verified_fixture_suite -or $proof.runtime_binding.export_count -ne 113){throw 'verified 113 required'}
foreach($n in 'runtime-core.dll','runtime-core.lib','runtime-core.h','runtime-source-manifest.json'){if((Get-FileHash -LiteralPath $n -Algorithm SHA256).Hash.ToLowerInvariant() -ne $proof.artifacts.$n.sha256){throw "hash mismatch $n"}}
$vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207';$sdk='C:\Program Files (x86)\Windows Kits\10';$ver='10.0.26100.0'
$env:PATH="$vc\bin\Hostx64\x64;D:\Program Files\LLVM\bin;"+$env:PATH
$env:INCLUDE="$vc\include;$sdk\Include\$ver\ucrt;$sdk\Include\$ver\shared;$sdk\Include\$ver\um;$sdk\Include\$ver\winrt;$sdk\Include\$ver\cppwinrt"
$env:LIB="$vc\lib\x64;$sdk\Lib\$ver\ucrt\x64;$sdk\Lib\$ver\um\x64";$env:BLOOD_JOBS='1'
$targets='benchmark-unified','fixture','enable-ledger-fixture','capability-projection-fixture','voice-settings-operational-fixture','audio-control-gesture-fixture'
$all=New-Object 'System.Collections.Generic.List[object]'
foreach($name in $targets){$t=[Diagnostics.Stopwatch]::StartNew();$log="$name.compile.log";& cl.exe /nologo /std:c++20 /EHsc /utf-8 /W4 /WX /O1 /MD "$name.cpp" runtime-core.lib "/Fe:$name.exe" 2>&1 | Tee-Object -FilePath $log;$code=$LASTEXITCODE;$t.Stop();$all.Add([pscustomobject]@{target=$name;exit=$code;seconds=$t.Elapsed.TotalSeconds});if($code -ne 0){break}}
$all|ConvertTo-Json|Set-Content -LiteralPath 'compile-results.json' -Encoding UTF8
if($all.Count -ne $targets.Count -or ($all|Where-Object exit -NE 0)){throw 'One or more compile targets failed'}
