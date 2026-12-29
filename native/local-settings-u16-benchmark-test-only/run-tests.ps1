param([Parameter(Mandatory=$true)][string]$BuildDirectory,[Parameter(Mandatory=$true)][string]$Toolchain,[switch]$Execute)
$ErrorActionPreference='Stop';if(!$Execute){throw 'Explicit compiler slot required'};$env:BLOOD_JOBS='1'
$BuildDirectory=[IO.Path]::GetFullPath($BuildDirectory);if((Split-Path $BuildDirectory -Leaf) -notlike 'agent-docs-local-settings-text246-build*' -or (Test-Path -LiteralPath $BuildDirectory)){throw 'Fresh isolated build required'}
$archive=Join-Path $Toolchain 'blood-0.0.26-windows-x86_64.zip';if((Get-FileHash -LiteralPath $archive).Hash-ne '99CE754484151E748BB0A02D67C5E2889C25BA56F1B1A805A28BC4D96D3F3CBB'){throw 'Pinned Blood compiler archive mismatch'}
$blood=Join-Path $Toolchain 'release/bin/blood.exe';if((& $blood --version) -notmatch '^blood 0\.0\.26\b'){throw 'Unexpected compiler'}
New-Item -ItemType Directory -Path "$BuildDirectory\prototype"|Out-Null
Copy-Item "$PSScriptRoot\package.blood","$PSScriptRoot\local-settings-text.blood" "$BuildDirectory\prototype"
Copy-Item "$PSScriptRoot\oracle.hpp","$PSScriptRoot\local-settings-text-fixture.cpp" $BuildDirectory
$clock=[Diagnostics.Stopwatch]::StartNew();Push-Location "$BuildDirectory\prototype"
try{foreach($verb in 'check','test','lint'){& $blood --db "$BuildDirectory\db" $verb;if($LASTEXITCODE){throw "Blood $verb failed"}};& $blood --db "$BuildDirectory\db" build dotty --emit cdylib --emit-header "$BuildDirectory\text-core.h" --offline -o "$BuildDirectory\text-core.dll";if($LASTEXITCODE){throw 'Blood build failed'}}finally{Pop-Location}
$clock.Stop();Write-Output "Blood single-job check/test/lint/build $($clock.Elapsed.TotalSeconds)s"
$vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207';$sdk='C:\Program Files (x86)\Windows Kits\10';$ver='10.0.26100.0';$env:PATH="$vc\bin\Hostx64\x64;"+$env:PATH;$env:INCLUDE="$vc\include;$sdk\Include\$ver\ucrt;$sdk\Include\$ver\shared;$sdk\Include\$ver\um";$env:LIB="$vc\lib\x64;$sdk\Lib\$ver\ucrt\x64;$sdk\Lib\$ver\um\x64"
Push-Location $BuildDirectory
try{clang-cl /nologo /std:c++20 /EHsc /utf-8 /O2 /MD local-settings-text-fixture.cpp /Folocal-settings-text-fixture.obj /Felocal-settings-text-fixture.exe /link text-core.lib;if($LASTEXITCODE){throw 'C++ differential compile failed'}
python -c "import subprocess; r=subprocess.run(['local-settings-text-fixture.exe'],creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,text=True,timeout=60); print(r.stdout); print(r.stderr); assert r.returncode==0,r.returncode";if($LASTEXITCODE){throw 'Differential or benchmark failed'}}finally{Pop-Location}
