param(
 [Parameter(Mandatory=$true)][string]$Runtime,
 [Parameter(Mandatory=$true)][string]$PrivateStoreSource,
 [Parameter(Mandatory=$true)][string]$PrivateAdapter,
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
$PrivateStoreSource=(Resolve-Path -LiteralPath $PrivateStoreSource).Path
$PrivateAdapter=(Resolve-Path -LiteralPath $PrivateAdapter).Path
$NativeSettingsSource=(Resolve-Path -LiteralPath $NativeSettingsSource).Path
$ExportHeader=(Resolve-Path -LiteralPath $ExportHeader).Path
$BatchHeader=(Resolve-Path -LiteralPath $BatchHeader).Path
if(Test-Path -LiteralPath $BuildDirectory){throw 'Choose fresh ignored build directory'}
$BuildDirectory=[IO.Path]::GetFullPath($BuildDirectory)
New-Item -ItemType Directory -Path $BuildDirectory | Out-Null
foreach($f in @('settings-lifecycle.hpp','lifecycle-fixture.cpp')){Copy-Item -LiteralPath "$PSScriptRoot/$f" -Destination $BuildDirectory}
Copy-Item -LiteralPath "$PrivateStoreSource/preview-settings-store.hpp" -Destination $BuildDirectory
Copy-Item -LiteralPath $PrivateAdapter -Destination "$BuildDirectory/private-settings.dll"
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
 & clang-cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD lifecycle-fixture.cpp /Folifecycle-fixture.obj /Felifecycle-fixture.exe /link runtime-core.lib windowsapp.lib bcrypt.lib
 if($LASTEXITCODE){throw 'compile'}
 python -c "import subprocess; r=subprocess.run(['lifecycle-fixture.exe'],creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,text=True); print(r.stdout); print(r.stderr); assert r.returncode==0,r.returncode"
 if($LASTEXITCODE){throw 'fixture'}
}finally{Pop-Location}
