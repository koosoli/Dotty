param([switch]$Execute,[Parameter(Mandatory=$true)][string]$Runtime,[Parameter(Mandatory=$true)][string]$Oracle,[Parameter(Mandatory=$true)][string]$SyntheticFrames,[Parameter(Mandatory=$true)][string]$BuildDirectory)
$ErrorActionPreference='Stop';if(!$Execute){throw 'Explicit approved compiler slot required'};$env:BLOOD_JOBS='1'
$Runtime=(Resolve-Path -LiteralPath $Runtime).Path;$Oracle=(Resolve-Path -LiteralPath $Oracle).Path;$SyntheticFrames=(Resolve-Path -LiteralPath $SyntheticFrames).Path
$BuildDirectory=[IO.Path]::GetFullPath($BuildDirectory)
if((Split-Path $BuildDirectory -Leaf) -notlike 'agent-docs-dps1-host254-build*' -or (Test-Path -LiteralPath $BuildDirectory)){throw 'Fresh isolated build required'}
$pins=@{'runtime-core.dll'='406964AF68F9A952123F0FFC85441CC7E8215706E3D91164BFDEC40F97B413D1';'runtime-core.h'='3D6323DC92F63E9A4A126E98556F153186D324B9AAE89ACF9AEF1E210AF0AECF';'runtime-core.lib'='06F4DEA99038E8E393041CAFDB75591BD11523F39E623F90B497A8007A8E6F7D';'verified-runtime.json'='E69EC167CBC89A3C318E7EB2C4FF080470578894260874A5DF3035E169ED9602'}
foreach($f in $pins.Keys){if((Get-FileHash -LiteralPath (Join-Path $Runtime $f)).Hash -ne $pins[$f]){throw 'Exact runtime118 pin failed'}}
if((Get-FileHash -LiteralPath $Oracle).Hash -ne '2FFD6E51CA061BC103BA7DD2A8E65F72D0D4BC6E62D5973D6A81D608900EB0B0' -or (Get-FileHash -LiteralPath $SyntheticFrames).Hash -ne '8FF980DF17B349B5694ABE58A9A88F26E5DA48BBE83C796BCB33C1B794683F1E'){throw 'Exact synthetic DTO/frames oracle mismatch'}
New-Item -ItemType Directory -Path $BuildDirectory|Out-Null
foreach($f in 'native-settings.hpp','settings-u16-abi.hpp','settings-fixture.cpp','actual-host-benchmark.cpp'){Copy-Item -LiteralPath (Join-Path $PSScriptRoot $f) -Destination $BuildDirectory}
foreach($f in 'runtime-core.dll','runtime-core.h','runtime-core.lib'){Copy-Item -LiteralPath (Join-Path $Runtime $f) -Destination $BuildDirectory}
Copy-Item -LiteralPath $Oracle -Destination "$BuildDirectory\oracle.json"
& python -c "import json,pathlib,sys; f=json.loads(pathlib.Path(sys.argv[1]).read_text(encoding='utf-8-sig'));assert len(f)==3660;pathlib.Path(sys.argv[2]).write_text(''.join(x.lower()+'\n' for x in f),encoding='ascii')" $SyntheticFrames "$BuildDirectory\frames.hex"
if($LASTEXITCODE){throw 'Exact synthetic corpus conversion failed'}
$vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207';$sdk='C:\Program Files (x86)\Windows Kits\10';$ver='10.0.26100.0';$env:PATH="$vc\bin\Hostx64\x64;"+$env:PATH;$env:INCLUDE="$vc\include;$sdk\Include\$ver\ucrt;$sdk\Include\$ver\shared;$sdk\Include\$ver\um;$sdk\Include\$ver\cppwinrt";$env:LIB="$vc\lib\x64;$sdk\Lib\$ver\ucrt\x64;$sdk\Lib\$ver\um\x64"
$flags=@('/nologo','/std:c++20','/EHsc','/utf-8','/O2','/MD','/DDOTTY_SETTINGS_U16_VERIFIED117=1','/DDOTTY_SETTINGS_DPS1_VERIFIED118=1')
Push-Location $BuildDirectory
try{
 & clang-cl @flags settings-fixture.cpp /Fosettings-fixture.obj /Fesettings-fixture.exe /link runtime-core.lib windowsapp.lib
 if($LASTEXITCODE){throw 'DTO compile'}
 & clang-cl @flags actual-host-benchmark.cpp /Foactual-host-benchmark.obj /Feactual-host-benchmark.exe /link runtime-core.lib windowsapp.lib
 if($LASTEXITCODE){throw 'Actual host benchmark compile'}
 & python -c "import subprocess;files=['settings-fixture.exe','actual-host-benchmark.exe'];[(__import__('builtins').print(p.stdout,p.stderr),p.check_returncode()) for p in (subprocess.run([f],creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,text=True,timeout=90) for f in files)]"
 if($LASTEXITCODE){throw 'Exact DTO/actual host benchmark proof failed'}
}finally{Pop-Location}