param(
 [Parameter(Mandatory=$true)][string]$Runtime,
 [Parameter(Mandatory=$true)][string]$ExportHeader,
 [Parameter(Mandatory=$true)][string]$BatchHeader,
 [Parameter(Mandatory=$true)][string]$AtomicAdapter,
 [Parameter(Mandatory=$true)][string]$SettingsReference,
 [Parameter(Mandatory=$true)][string]$BuildDirectory,
 [string]$Vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207',
 [string]$SdkVersion='10.0.26100.0'
)
$ErrorActionPreference='Stop'
$env:BLOOD_JOBS='1'
$Runtime=(Resolve-Path -LiteralPath $Runtime).Path
$ExportHeader=(Resolve-Path -LiteralPath $ExportHeader).Path
$BatchHeader=(Resolve-Path -LiteralPath $BatchHeader).Path
$AtomicAdapter=(Resolve-Path -LiteralPath $AtomicAdapter).Path
$SettingsReference=(Resolve-Path -LiteralPath $SettingsReference).Path
if(Test-Path -LiteralPath $BuildDirectory){throw 'Choose fresh ignored build directory'}
$BuildDirectory=[IO.Path]::GetFullPath($BuildDirectory)
New-Item -ItemType Directory -Path $BuildDirectory | Out-Null
foreach($f in @('native-settings.hpp','settings-store.hpp','settings-fixture.cpp','persistence-fixture.cpp','generate-oracle.cjs')){Copy-Item -LiteralPath "$PSScriptRoot/$f" -Destination $BuildDirectory}
Copy-Item -LiteralPath $ExportHeader -Destination "$BuildDirectory/native-export-service.hpp"
Copy-Item -LiteralPath $BatchHeader -Destination "$BuildDirectory/bound-batch.hpp"
foreach($f in @('runtime-core.h','runtime-core.dll','runtime-core.lib')){Copy-Item -LiteralPath "$Runtime/$f" -Destination $BuildDirectory}
Copy-Item -LiteralPath $AtomicAdapter -Destination "$BuildDirectory/adapter.dll"
$sdk=Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Windows Kits/10'
$env:PATH="$Vc\bin\Hostx64\x64;"+$env:PATH
$env:INCLUDE="$Vc\include;$sdk\Include\$SdkVersion\ucrt;$sdk\Include\$SdkVersion\shared;$sdk\Include\$SdkVersion\um;$sdk\Include\$SdkVersion\cppwinrt"
$env:LIB="$Vc\lib\x64;$sdk\Lib\$SdkVersion\ucrt\x64;$sdk\Lib\$SdkVersion\um\x64"
Push-Location $BuildDirectory
try{
 # Offline oracle only. Native preview executable does not need Node/Python.
 node generate-oracle.cjs $SettingsReference;if($LASTEXITCODE){throw 'oracle'}
 & clang-cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD settings-fixture.cpp /Fosettings-fixture.obj /Fesettings-fixture.exe /link runtime-core.lib windowsapp.lib
 if($LASTEXITCODE){throw 'compile settings'}
 & clang-cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD persistence-fixture.cpp /Fopersistence-fixture.obj /Fepersistence-fixture.exe /link runtime-core.lib windowsapp.lib bcrypt.lib
 if($LASTEXITCODE){throw 'compile persistence'}
 python -c "import subprocess; r=subprocess.run(['settings-fixture.exe'],creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,text=True); print(r.stdout); print(r.stderr); assert r.returncode==0,r.returncode; r=subprocess.run(['persistence-fixture.exe'],creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,text=True); print(r.stdout); print(r.stderr); assert r.returncode==0,r.returncode"
 if($LASTEXITCODE){throw 'fixture'}
}finally{Pop-Location}
