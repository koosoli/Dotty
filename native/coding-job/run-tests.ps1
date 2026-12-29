param([Parameter(Mandatory=$true)][string]$Runtime,[Parameter(Mandatory=$true)][string]$Adapter,[Parameter(Mandatory=$true)][string]$ExportHeader,[Parameter(Mandatory=$true)][string]$PatchHeader,[Parameter(Mandatory=$true)][string]$BuildDirectory,[string]$Vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207',[string]$SdkVersion='10.0.26100.0')
$ErrorActionPreference='Stop';$env:BLOOD_JOBS='1'
if(Test-Path -LiteralPath $BuildDirectory){throw 'Fresh ignored build directory required'}
$BuildDirectory=[IO.Path]::GetFullPath($BuildDirectory)
New-Item -ItemType Directory -Path $BuildDirectory | Out-Null
foreach($f in @('coding-worker.cpp','coding-job.hpp','coding-job-fixture.cpp')){Copy-Item -LiteralPath "$PSScriptRoot/$f" -Destination $BuildDirectory}
Copy-Item -LiteralPath $ExportHeader -Destination "$BuildDirectory/native-export-service.hpp"
Copy-Item -LiteralPath $PatchHeader -Destination "$BuildDirectory/patch-review.hpp"
Copy-Item -LiteralPath $Adapter -Destination "$BuildDirectory/adapter.dll"
foreach($f in @('runtime-core.h','runtime-core.dll','runtime-core.lib')){Copy-Item -LiteralPath "$Runtime/$f" -Destination $BuildDirectory}
$sdk=Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Windows Kits/10';$inc="$sdk/Include/$SdkVersion";$lib="$sdk/Lib/$SdkVersion"
$env:PATH="$Vc\bin\Hostx64\x64;"+$env:PATH
$env:INCLUDE="$Vc\include;$inc\ucrt;$inc\shared;$inc\um"
$env:LIB="$Vc\lib\x64;$lib\ucrt\x64;$lib\um\x64"
Push-Location $BuildDirectory
try{
 & clang-cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MT coding-worker.cpp /Focoding-worker.obj /Fedotty-coding-fixture-worker.exe
 if($LASTEXITCODE){throw 'worker compile'}
 $hash=(Get-FileHash -LiteralPath 'dotty-coding-fixture-worker.exe' -Algorithm SHA256).Hash
 $bytes=(0..31 | ForEach-Object {'0x'+$hash.Substring(2*$_,2)}) -join ','
 "static const unsigned char kWorkerSha[32]={$bytes};" | Set-Content -LiteralPath 'worker-hash.h' -Encoding ascii
 & clang-cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD coding-job-fixture.cpp /Focoding-job-fixture.obj /Fecoding-job-fixture.exe /link runtime-core.lib bcrypt.lib
 if($LASTEXITCODE){throw 'host compile'}
 python -c "import subprocess; r=subprocess.run(['coding-job-fixture.exe'],creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,text=True,timeout=45); print(r.stdout); print(r.stderr); assert r.returncode==0,r.returncode"
 if($LASTEXITCODE){throw 'fixture'}
}finally{Pop-Location}
