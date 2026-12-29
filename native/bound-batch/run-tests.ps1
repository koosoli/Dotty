param(
 [Parameter(Mandatory=$true)][string]$Runtime,
 [Parameter(Mandatory=$true)][string]$ExportHeader,
 [Parameter(Mandatory=$true)][string]$AtomicAdapter,
 [Parameter(Mandatory=$true)][string]$BuildDirectory,
 [string]$Vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207',
 [string]$SdkVersion='10.0.26100.0'
)
$ErrorActionPreference='Stop'
$env:BLOOD_JOBS='1'
$Runtime=(Resolve-Path -LiteralPath $Runtime).Path
$ExportHeader=(Resolve-Path -LiteralPath $ExportHeader).Path
$AtomicAdapter=(Resolve-Path -LiteralPath $AtomicAdapter).Path
if(Test-Path -LiteralPath $BuildDirectory){throw 'Choose fresh ignored build directory'}
$BuildDirectory=[IO.Path]::GetFullPath($BuildDirectory)
New-Item -ItemType Directory -Path $BuildDirectory | Out-Null
foreach($f in @('bound-batch.hpp','batch-fixture.cpp')){Copy-Item -LiteralPath "$PSScriptRoot/$f" -Destination $BuildDirectory}
Copy-Item -LiteralPath $ExportHeader -Destination "$BuildDirectory/native-export-service.hpp"
foreach($f in @('runtime-core.h','runtime-core.dll','runtime-core.lib')){Copy-Item -LiteralPath "$Runtime/$f" -Destination $BuildDirectory}
Copy-Item -LiteralPath $AtomicAdapter -Destination "$BuildDirectory/adapter.dll"
$sdk=Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Windows Kits/10'
$env:PATH="$Vc\bin\Hostx64\x64;"+$env:PATH
$env:INCLUDE="$Vc\include;$sdk\Include\$SdkVersion\ucrt;$sdk\Include\$SdkVersion\shared;$sdk\Include\$SdkVersion\um"
$env:LIB="$Vc\lib\x64;$sdk\Lib\$SdkVersion\ucrt\x64;$sdk\Lib\$SdkVersion\um\x64"
Push-Location $BuildDirectory
try{
 & clang-cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD batch-fixture.cpp /Fobatch-fixture.obj /Febatch-fixture.exe /link runtime-core.lib bcrypt.lib
 if($LASTEXITCODE){throw 'compile/link'}
 python -c "import subprocess; r=subprocess.run(['batch-fixture.exe'],creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,text=True); print(r.stdout); print(r.stderr); assert r.returncode==0,r.returncode"
 if($LASTEXITCODE){throw 'fixture'}
}finally{Pop-Location}
