param([switch]$Execute,[Parameter(Mandatory=$true)][string]$Runtime,[Parameter(Mandatory=$true)][string]$Oracle,[Parameter(Mandatory=$true)][string]$BuildDirectory)
$ErrorActionPreference='Stop';if(!$Execute){throw 'Explicit approved compiler slot required'};$env:BLOOD_JOBS='1'
$Runtime=(Resolve-Path -LiteralPath $Runtime).Path;$Oracle=(Resolve-Path -LiteralPath $Oracle).Path
$BuildDirectory=[IO.Path]::GetFullPath($BuildDirectory)
if((Split-Path $BuildDirectory -Leaf) -notlike 'agent-docs-u16-host250-build*' -or (Test-Path -LiteralPath $BuildDirectory)){throw 'Fresh isolated build required'}
$pins=@{'runtime-core.dll'='1C11809BB893ECE82631EE65FDFC333E56511F7439E228CF4914BB40CEA13212';'runtime-core.h'='44F9872A877D9FC46494055C161AC3EAD6C17BCFC473E987EE3472EA97E1B260';'runtime-core.lib'='7C82A2146773671CD2F42F24711D31ACCB09D8293BB7062B249A02B9D81980BD';'verified-runtime.json'='31087336CC2BA92BA1ED4AD69C287CC1D40BF62A1D8DF629D411874B283EFCAD'}
foreach($f in $pins.Keys){if((Get-FileHash -LiteralPath (Join-Path $Runtime $f)).Hash -ne $pins[$f]){throw 'Exact runtime117 pin failed'}}
if((Get-FileHash -LiteralPath $Oracle).Hash -ne '2FFD6E51CA061BC103BA7DD2A8E65F72D0D4BC6E62D5973D6A81D608900EB0B0'){throw 'Exact synthetic DTO oracle mismatch'}
New-Item -ItemType Directory -Path $BuildDirectory|Out-Null
foreach($f in 'native-settings.hpp','settings-u16-abi.hpp','oracle.hpp','settings-fixture.cpp','wrapper-fixture.cpp'){Copy-Item -LiteralPath (Join-Path $PSScriptRoot $f) -Destination $BuildDirectory}
foreach($f in 'runtime-core.dll','runtime-core.h','runtime-core.lib'){Copy-Item -LiteralPath (Join-Path $Runtime $f) -Destination $BuildDirectory}
Copy-Item -LiteralPath $Oracle -Destination "$BuildDirectory\oracle.json"
$vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207';$sdk='C:\Program Files (x86)\Windows Kits\10';$ver='10.0.26100.0';$env:PATH="$vc\bin\Hostx64\x64;"+$env:PATH;$env:INCLUDE="$vc\include;$sdk\Include\$ver\ucrt;$sdk\Include\$ver\shared;$sdk\Include\$ver\um;$sdk\Include\$ver\cppwinrt";$env:LIB="$vc\lib\x64;$sdk\Lib\$ver\ucrt\x64;$sdk\Lib\$ver\um\x64"
Push-Location $BuildDirectory
try{
 & clang-cl /nologo /std:c++20 /EHsc /utf-8 /O2 /MD /DDOTTY_SETTINGS_U16_VERIFIED117=1 settings-fixture.cpp /Fosettings-fixture.obj /Fesettings-fixture.exe /link runtime-core.lib windowsapp.lib
 if($LASTEXITCODE){throw 'DTO compile'}
 & clang-cl /nologo /std:c++20 /EHsc /utf-8 /O2 /MD wrapper-fixture.cpp /Fowrapper-fixture.obj /Fewrapper-fixture.exe /link runtime-core.lib
 if($LASTEXITCODE){throw 'Wrapper compile'}
 & python -c "import subprocess;files=['settings-fixture.exe','wrapper-fixture.exe'];[(__import__('builtins').print(p.stdout,p.stderr),p.check_returncode()) for p in (subprocess.run([f],creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,text=True,timeout=60) for f in files)]"
 if($LASTEXITCODE){throw 'Exact DTO/host conversion proof failed'}
}finally{Pop-Location}