param([Parameter(Mandatory=$true)][string]$RuntimePrefsBuild,[Parameter(Mandatory=$true)][string]$MinimalGuard,[Parameter(Mandatory=$true)][string]$PreviewHeader,[Parameter(Mandatory=$true)][string]$BuildDirectory,[string]$Vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207',[string]$SdkVersion='10.0.26100.0')
$ErrorActionPreference='Stop';$env:BLOOD_JOBS='1'
if(Test-Path -LiteralPath $BuildDirectory){throw 'Fresh ignored build directory required'}
$BuildDirectory=[IO.Path]::GetFullPath($BuildDirectory)
New-Item -ItemType Directory -Path $BuildDirectory | Out-Null
foreach($f in @('runtime-core.h','runtime-core.dll','runtime-core.lib','native-settings.hpp')){Copy-Item -LiteralPath "$RuntimePrefsBuild/$f" -Destination $BuildDirectory}
foreach($f in @('preview-cosmetic.hpp','settings-reviewed-scalar.hpp')){Copy-Item -LiteralPath "$MinimalGuard/$f" -Destination $BuildDirectory}
foreach($f in @('appearance-hydration.hpp','appearance-hydration-fixture.cpp','native-idle-readback.hpp')){Copy-Item -LiteralPath "$PSScriptRoot/$f" -Destination $BuildDirectory}
# Syntax-check actual readback helper against copied real native visual header.
# Only test copy receives future presentedKey declaration; no actual native UI link.
$visual=Get-Content -LiteralPath $PreviewHeader -Raw
$marker=' RECT physicalBounds()const noexcept;'
if(!$visual.Contains('presentedKey()const noexcept')){if(!$visual.Contains($marker)){throw 'review visual API change'};$visual=$visual.Replace($marker,$marker+[Environment]::NewLine+' std::optional<PreviewKey> presentedKey()const noexcept;')}
[IO.File]::WriteAllText("$BuildDirectory/preview_visual.hpp",$visual,[Text.UTF8Encoding]::new($false))
$sdk=Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Windows Kits/10';$inc="$sdk/Include/$SdkVersion";$lib="$sdk/Lib/$SdkVersion"
$env:PATH="$Vc\bin\Hostx64\x64;"+$env:PATH
$env:INCLUDE="$Vc\include;$inc\ucrt;$inc\shared;$inc\um;$inc\cppwinrt"
$env:LIB="$Vc\lib\x64;$lib\ucrt\x64;$lib\um\x64"
Push-Location $BuildDirectory
try{
 & clang-cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD appearance-hydration-fixture.cpp /Foappearance-hydration-fixture.obj /Feappearance-hydration-fixture.exe /link runtime-core.lib windowsapp.lib kernel32.lib user32.lib
 if($LASTEXITCODE){throw 'compile C++'}
 python -c "import subprocess; r=subprocess.run(['appearance-hydration-fixture.exe'],creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,text=True,timeout=30); print(r.stdout); print(r.stderr); assert r.returncode==0,r.returncode"
 if($LASTEXITCODE){throw 'fixture'}
}finally{Pop-Location}
