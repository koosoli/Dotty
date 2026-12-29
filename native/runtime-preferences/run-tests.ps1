param([Parameter(Mandatory=$true)][string]$Native,[Parameter(Mandatory=$true)][string]$Runtime,[Parameter(Mandatory=$true)][string]$StaticHeader,[Parameter(Mandatory=$true)][string]$PlacementHeader,[Parameter(Mandatory=$true)][string]$BuildDirectory,[string]$Vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207',[string]$SdkVersion='10.0.26100.0')
$ErrorActionPreference='Stop';$env:BLOOD_JOBS='1'
if(Test-Path -LiteralPath $BuildDirectory){throw 'Fresh ignored build directory required'}
$BuildDirectory=[IO.Path]::GetFullPath($BuildDirectory)
New-Item -ItemType Directory -Path $BuildDirectory | Out-Null
foreach($f in @('runtime-preferences.hpp','runtime-geometry-shortcuts.hpp','runtime-preferences-fixture.cpp')){Copy-Item -LiteralPath "$PSScriptRoot/$f" -Destination $BuildDirectory}
Copy-Item -LiteralPath $StaticHeader -Destination "$BuildDirectory/private-settings-static.hpp"
Copy-Item -LiteralPath $PlacementHeader -Destination "$BuildDirectory/preview-placement.hpp"
foreach($f in @('private-settings/private-settings.c','private-settings/preview-settings-store.hpp','settings-host/native-settings.hpp','settings-host/settings-store.hpp','bound-batch/bound-batch.hpp','export-service/native-export-service.hpp')){Copy-Item -LiteralPath "$Native/$f" -Destination $BuildDirectory}
$lifecycle=Get-Content -LiteralPath "$Native/settings-lifecycle/settings-lifecycle.hpp" -Raw
$marker=' // Called only after actual bridge confirms user-initiated exact connection.'
if(!$lifecycle.Contains($marker)){throw 'canonical lifecycle changed; review merge'}
$lifecycle=$lifecycle.Replace($marker,(Get-Content -LiteralPath "$PSScriptRoot/runtime-update.fragment.hpp" -Raw)+[Environment]::NewLine+$marker)
[IO.File]::WriteAllText("$BuildDirectory/settings-lifecycle.hpp",$lifecycle,[Text.UTF8Encoding]::new($false))
$adapter=Get-Content -LiteralPath "$Native/atomic-io/prototype/adapter.c" -Raw
if(!$adapter.Contains('#ifndef API') -and $adapter.Contains('#define API __declspec(dllexport)')){
 $adapter=$adapter.Replace('#define API __declspec(dllexport)',"#ifndef API"+[Environment]::NewLine+'#define API __declspec(dllexport)'+[Environment]::NewLine+'#endif')
}
[IO.File]::WriteAllText("$BuildDirectory/adapter.c",$adapter,[Text.UTF8Encoding]::new($false))
foreach($f in @('runtime-core.h','runtime-core.dll','runtime-core.lib')){Copy-Item -LiteralPath "$Runtime/$f" -Destination $BuildDirectory}
$sdk=Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Windows Kits/10';$inc="$sdk/Include/$SdkVersion";$lib="$sdk/Lib/$SdkVersion"
$env:PATH="$Vc\bin\Hostx64\x64;"+$env:PATH
$env:INCLUDE="$Vc\include;$inc\ucrt;$inc\shared;$inc\um;$inc\cppwinrt"
$env:LIB="$Vc\lib\x64;$lib\ucrt\x64;$lib\um\x64"
Push-Location $BuildDirectory
try{
 & clang-cl /nologo /c /Od /MD /GS- /DAPI= /clang:-ffreestanding /clang:-fno-builtin /clang:-std=gnu17 /Foprivate-settings.obj private-settings.c
 if($LASTEXITCODE){throw 'compile C'}
 & clang-cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD runtime-preferences-fixture.cpp /Foruntime-preferences-fixture.obj /Feruntime-preferences-fixture.exe /link private-settings.obj runtime-core.lib windowsapp.lib bcrypt.lib kernel32.lib ntdll.lib advapi32.lib user32.lib
 if($LASTEXITCODE){throw 'compile C++'}
 python -c "import subprocess; r=subprocess.run(['runtime-preferences-fixture.exe'],creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,text=True,timeout=30); print(r.stdout); print(r.stderr); assert r.returncode==0,r.returncode"
 if($LASTEXITCODE){throw 'fixture'}
}finally{Pop-Location}
