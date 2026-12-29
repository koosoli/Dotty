param([Parameter(Mandatory=$true)][string]$CombinedBuild,[Parameter(Mandatory=$true)][string]$ManualHeader,[Parameter(Mandatory=$true)][string]$BuildDirectory,[string]$Vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207',[string]$SdkVersion='10.0.26100.0')
$ErrorActionPreference='Stop';$env:BLOOD_JOBS='1'
if(Test-Path -LiteralPath $BuildDirectory){throw 'Fresh ignored build directory required'}
$BuildDirectory=[IO.Path]::GetFullPath($BuildDirectory)
New-Item -ItemType Directory -Path $BuildDirectory | Out-Null
foreach($f in @('runtime-core.h','runtime-core.dll','runtime-core.lib','private-settings-static.hpp','preview-settings-store.hpp','settings-lifecycle.hpp','native-settings.hpp','settings-store.hpp','bound-batch.hpp','native-export-service.hpp','runtime-preferences.hpp','runtime-geometry-shortcuts.hpp','preview-placement.hpp','preview-cosmetic.hpp','preview-settings-service.hpp','preview-app-root.obj')){Copy-Item -LiteralPath "$CombinedBuild/$f" -Destination $BuildDirectory}
Copy-Item -LiteralPath $ManualHeader -Destination "$BuildDirectory/manual-gesture.hpp"
foreach($f in @('direct-appearance-review.hpp','direct-appearance-fixture.cpp')){Copy-Item -LiteralPath "$PSScriptRoot/$f" -Destination $BuildDirectory}
$sdk=Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Windows Kits/10';$inc="$sdk/Include/$SdkVersion";$lib="$sdk/Lib/$SdkVersion"
$env:PATH="$Vc\bin\Hostx64\x64;"+$env:PATH
$env:INCLUDE="$Vc\include;$inc\ucrt;$inc\shared;$inc\um;$inc\cppwinrt"
$env:LIB="$Vc\lib\x64;$lib\ucrt\x64;$lib\um\x64"
Push-Location $BuildDirectory
try{
 & clang-cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD direct-appearance-fixture.cpp /Fodirect-appearance-fixture.obj /Fedirect-appearance-fixture.exe /link preview-app-root.obj runtime-core.lib windowsapp.lib bcrypt.lib kernel32.lib ntdll.lib advapi32.lib user32.lib
 if($LASTEXITCODE){throw 'compile C++'}
 python -c "import subprocess; r=subprocess.run(['direct-appearance-fixture.exe'],creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,text=True,timeout=60); print(r.stdout); print(r.stderr); assert r.returncode==0,r.returncode"
 if($LASTEXITCODE){throw 'fixture'}
}finally{Pop-Location}
