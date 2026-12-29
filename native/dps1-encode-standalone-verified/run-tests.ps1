param([switch]$Execute,[Parameter(Mandatory=$true)][string]$Toolchain,[Parameter(Mandatory=$true)][string]$SyntheticFrames,[Parameter(Mandatory=$true)][string]$BuildDirectory)
$ErrorActionPreference='Stop';if(!$Execute){throw 'Explicit compiler slot required'};$env:BLOOD_JOBS='1'
$BuildDirectory=[IO.Path]::GetFullPath($BuildDirectory);if((Split-Path $BuildDirectory -Leaf) -notlike 'agent-docs-dps1-encode-build*' -or (Test-Path -LiteralPath $BuildDirectory)){throw 'Fresh isolated build required'}
$archive=Join-Path $Toolchain 'blood-0.0.26-windows-x86_64.zip';if((Get-FileHash -LiteralPath $archive).Hash-ne '99CE754484151E748BB0A02D67C5E2889C25BA56F1B1A805A28BC4D96D3F3CBB'){throw 'Pinned Blood compiler archive mismatch'}
$blood=Join-Path $Toolchain 'release/bin/blood.exe';if((& $blood --version) -notmatch '^blood 0\.0\.26\b'){throw 'Unexpected compiler'}
if((Get-FileHash -LiteralPath "$PSScriptRoot\legacy-validator.blood").Hash -ne 'B017A7E3D7FEB4BCEF63A644FFE70982095585B0BCE1926CF55BC2600C68217B'){throw 'Reference source drift'}
$SyntheticFrames=(Resolve-Path -LiteralPath $SyntheticFrames).Path
if((Split-Path $SyntheticFrames -Leaf) -ne 'frames.json' -or (Get-FileHash -LiteralPath $SyntheticFrames).Hash -ne '8FF980DF17B349B5694ABE58A9A88F26E5DA48BBE83C796BCB33C1B794683F1E'){throw 'Exact original synthetic fixture only'}
New-Item -ItemType Directory -Path "$BuildDirectory\prototype"|Out-Null
Copy-Item -LiteralPath "$PSScriptRoot\package.blood" -Destination "$BuildDirectory\prototype"
$main=[IO.File]::ReadAllText("$PSScriptRoot\legacy-validator.blood")+[Environment]::NewLine+[IO.File]::ReadAllText("$PSScriptRoot\settings-encode.fragment.blood")
[IO.File]::WriteAllText("$BuildDirectory\prototype\main.blood",$main,[Text.UTF8Encoding]::new($false))
Push-Location "$BuildDirectory\prototype"
try{foreach($verb in 'check','test','lint'){& $blood --db "$BuildDirectory\db" $verb;if($LASTEXITCODE){throw "Blood $verb failed"}};& $blood --db "$BuildDirectory\db" build settingsprobe --emit cdylib --emit-header "$BuildDirectory\settingsprobe.h" --offline -o "$BuildDirectory\settingsprobe.dll";if($LASTEXITCODE){throw 'Blood build failed'}}finally{Pop-Location}
& python "$PSScriptRoot\verify-dps1.py" "$BuildDirectory\settingsprobe.dll" $SyntheticFrames
if($LASTEXITCODE){throw 'Synthetic exact typed encoding failed'}
# Same-runtime host benchmark includes descriptor packing and UTF16 input copy;
# compares current exact C++ and simple reserved C++ against new Blood encode.
Copy-Item -LiteralPath "$PSScriptRoot\host-benchmark.cpp" -Destination $BuildDirectory
& python -c "import json,pathlib,sys; f=json.loads(pathlib.Path(sys.argv[1]).read_text(encoding='utf-8-sig'));assert len(f)==3660;pathlib.Path(sys.argv[2]).write_text(''.join(x.lower()+'\n' for x in f),encoding='ascii')" $SyntheticFrames "$BuildDirectory\frames.hex"
if($LASTEXITCODE){throw 'Generate exact synthetic benchmark frame corpus failed'}
$vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207';$sdk='C:\Program Files (x86)\Windows Kits\10';$ver='10.0.26100.0';$env:PATH="$vc\bin\Hostx64\x64;"+$env:PATH;$env:INCLUDE="$vc\include;$sdk\Include\$ver\ucrt;$sdk\Include\$ver\shared;$sdk\Include\$ver\um";$env:LIB="$vc\lib\x64;$sdk\Lib\$ver\ucrt\x64;$sdk\Lib\$ver\um\x64"
Push-Location $BuildDirectory
try{& clang-cl /nologo /std:c++20 /EHsc /utf-8 /O2 /MD host-benchmark.cpp /Fohost-benchmark.obj /Fehost-benchmark.exe /link settingsprobe.lib;if($LASTEXITCODE){throw 'Host benchmark compile failed'}; & python -c "import subprocess; r=subprocess.run(['host-benchmark.exe'],creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,text=True,timeout=90); print(r.stdout); print(r.stderr); assert r.returncode==0,r.returncode";if($LASTEXITCODE){throw 'Host benchmark proof failed'}}finally{Pop-Location}