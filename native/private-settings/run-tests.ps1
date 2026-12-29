param(
 [Parameter(Mandatory=$true)][string]$Runtime,
 [Parameter(Mandatory=$true)][string]$AtomicSource,
 [Parameter(Mandatory=$true)][string]$NativeSettingsSource,
 [Parameter(Mandatory=$true)][string]$ExportHeader,
 [Parameter(Mandatory=$true)][string]$BatchHeader,
 [Parameter(Mandatory=$true)][string]$BuildDirectory,
 [string]$Vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207',
 [string]$SdkVersion='10.0.26100.0'
)
$ErrorActionPreference='Stop'
$env:BLOOD_JOBS='1'
$Runtime=(Resolve-Path -LiteralPath $Runtime).Path
$AtomicSource=(Resolve-Path -LiteralPath $AtomicSource).Path
$NativeSettingsSource=(Resolve-Path -LiteralPath $NativeSettingsSource).Path
$ExportHeader=(Resolve-Path -LiteralPath $ExportHeader).Path
$BatchHeader=(Resolve-Path -LiteralPath $BatchHeader).Path
if(Test-Path -LiteralPath $BuildDirectory){throw 'Choose fresh ignored build directory'}
$BuildDirectory=[IO.Path]::GetFullPath($BuildDirectory)
New-Item -ItemType Directory -Path $BuildDirectory | Out-Null
foreach($f in @('private-settings.c','preview-settings-store.hpp','test_private_settings.py','preview-store-fixture.cpp')){Copy-Item -LiteralPath "$PSScriptRoot/$f" -Destination $BuildDirectory}
Copy-Item -LiteralPath $AtomicSource -Destination "$BuildDirectory/adapter.c"
foreach($f in @('native-settings.hpp','settings-store.hpp')){Copy-Item -LiteralPath "$NativeSettingsSource/$f" -Destination $BuildDirectory}
Copy-Item -LiteralPath $ExportHeader -Destination "$BuildDirectory/native-export-service.hpp"
Copy-Item -LiteralPath $BatchHeader -Destination "$BuildDirectory/bound-batch.hpp"
foreach($f in @('runtime-core.h','runtime-core.dll','runtime-core.lib')){Copy-Item -LiteralPath "$Runtime/$f" -Destination $BuildDirectory}
$sdk=Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Windows Kits/10'
$inc="$sdk/Include/$SdkVersion";$lib="$sdk/Lib/$SdkVersion"
$env:PATH="$Vc\bin\Hostx64\x64;"+$env:PATH
$env:INCLUDE="$Vc\include;$inc\ucrt;$inc\shared;$inc\um;$inc\cppwinrt"
$env:LIB="$Vc\lib\x64;$lib\ucrt\x64;$lib\um\x64"
Push-Location $BuildDirectory
try{
 & clang-cl /nologo /c /Od /GS- /clang:-ffreestanding /clang:-fno-builtin /clang:-std=gnu17 "/I$inc/um" "/I$inc/shared" "/I$inc/ucrt" /Foprivate-settings.obj private-settings.c
 if($LASTEXITCODE){throw 'compile C'}
 & lld-link /dll /noentry /nodefaultlib /out:private-settings.dll private-settings.obj "/libpath:$lib/um/x64" kernel32.lib ntdll.lib advapi32.lib
 if($LASTEXITCODE){throw 'link C'}
 & clang-cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD preview-store-fixture.cpp /Fopreview-store-fixture.obj /Fepreview-store-fixture.exe /link runtime-core.lib windowsapp.lib bcrypt.lib
 if($LASTEXITCODE){throw 'compile C++'}
 python -c "import subprocess; r=subprocess.run(['preview-store-fixture.exe'],creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,text=True); print(r.stdout); print(r.stderr); assert r.returncode==0,r.returncode"
 if($LASTEXITCODE){throw 'C++ fixture'}
 python test_private_settings.py;if($LASTEXITCODE){throw 'C fixture'}
}finally{Pop-Location}
