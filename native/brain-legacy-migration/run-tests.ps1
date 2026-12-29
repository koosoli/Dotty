param([Parameter(Mandatory=$true)][string]$BrainBuild,[Parameter(Mandatory=$true)][string]$BuildDirectory,[string]$Vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207',[string]$SdkVersion='10.0.26100.0')
$ErrorActionPreference='Stop';$env:BLOOD_JOBS='1'
if(Test-Path -LiteralPath $BuildDirectory){throw 'Fresh ignored build directory required'}
$BuildDirectory=[IO.Path]::GetFullPath($BuildDirectory)
New-Item -ItemType Directory -Path $BuildDirectory | Out-Null
foreach($f in @('brain-legacy-migration.hpp','brain-legacy-fixture.cpp')){Copy-Item -LiteralPath "$PSScriptRoot/$f" -Destination $BuildDirectory}
foreach($f in @('brain-draft.hpp','private-record-log.hpp','private-settings-static.hpp','settings-lifecycle.hpp','preview-settings-store.hpp','native-settings.hpp','settings-store.hpp','bound-batch.hpp','native-export-service.hpp','runtime-core.h','runtime-core.dll','runtime-core.lib','brain-root.obj')){Copy-Item -LiteralPath "$BrainBuild/$f" -Destination $BuildDirectory}
$sdk=Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Windows Kits/10';$inc="$sdk/Include/$SdkVersion";$lib="$sdk/Lib/$SdkVersion"
$env:PATH="$Vc\bin\Hostx64\x64;"+$env:PATH
$env:INCLUDE="$Vc\include;$inc\ucrt;$inc\shared;$inc\um;$inc\cppwinrt"
$env:LIB="$Vc\lib\x64;$lib\ucrt\x64;$lib\um\x64"
Push-Location $BuildDirectory
try{
 & clang-cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD brain-legacy-fixture.cpp /Fobrain-legacy-fixture.obj /Febrain-legacy-fixture.exe /link brain-root.obj runtime-core.lib windowsapp.lib bcrypt.lib crypt32.lib kernel32.lib ntdll.lib advapi32.lib
 if($LASTEXITCODE){throw 'compile C++'}
 python -c "import subprocess; r=subprocess.run(['brain-legacy-fixture.exe'],creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,text=True,timeout=30); print(r.stdout); print(r.stderr); assert r.returncode==0,r.returncode"
 if($LASTEXITCODE){throw 'fixture'}
}finally{Pop-Location}
