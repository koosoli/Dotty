param([Parameter(Mandatory=$true)][string]$Runtime,[Parameter(Mandatory=$true)][string]$Adapter,[Parameter(Mandatory=$true)][string]$ExportHeader,[Parameter(Mandatory=$true)][string]$BuildDirectory,[string]$Vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207',[string]$SdkVersion='10.0.26100.0')
$ErrorActionPreference='Stop';$env:BLOOD_JOBS='1'
if(Test-Path -LiteralPath $BuildDirectory){throw 'Fresh ignored build directory required'}
$BuildDirectory=[IO.Path]::GetFullPath($BuildDirectory)
New-Item -ItemType Directory -Path $BuildDirectory | Out-Null
foreach($f in @('patch-review.hpp','patch-fixture.cpp')){Copy-Item -LiteralPath "$PSScriptRoot/$f" -Destination $BuildDirectory}
Copy-Item -LiteralPath $ExportHeader -Destination "$BuildDirectory/native-export-service.hpp"
Copy-Item -LiteralPath $Adapter -Destination "$BuildDirectory/adapter.dll"
foreach($f in @('runtime-core.h','runtime-core.dll','runtime-core.lib')){Copy-Item -LiteralPath "$Runtime/$f" -Destination $BuildDirectory}
$sdk=Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Windows Kits/10';$inc="$sdk/Include/$SdkVersion";$lib="$sdk/Lib/$SdkVersion"
$env:PATH="$Vc\bin\Hostx64\x64;"+$env:PATH
$env:INCLUDE="$Vc\include;$inc\ucrt;$inc\shared;$inc\um"
$env:LIB="$Vc\lib\x64;$lib\ucrt\x64;$lib\um\x64"
Push-Location $BuildDirectory
try{
 & clang-cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD patch-fixture.cpp /Fopatch-fixture.obj /Fepatch-fixture.exe /link runtime-core.lib bcrypt.lib
 if($LASTEXITCODE){throw 'compile'}
 python -c "import subprocess; r=subprocess.run(['patch-fixture.exe'],creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,text=True); print(r.stdout); print(r.stderr); assert r.returncode==0,r.returncode"
 if($LASTEXITCODE){throw 'fixture'}
}finally{Pop-Location}
