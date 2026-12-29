param([Parameter(Mandatory=$true)][string]$RuntimePrefsBuild,[Parameter(Mandatory=$true)][string]$SettingsServiceBuild,[Parameter(Mandatory=$true)][string]$BuildDirectory,[string]$Vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207',[string]$SdkVersion='10.0.26100.0')
$ErrorActionPreference='Stop';$env:BLOOD_JOBS='1'
if(Test-Path -LiteralPath $BuildDirectory){throw 'Fresh ignored build directory required'}
$BuildDirectory=[IO.Path]::GetFullPath($BuildDirectory)
New-Item -ItemType Directory -Path $BuildDirectory | Out-Null
foreach($f in @('runtime-core.h','runtime-core.dll','runtime-core.lib','private-settings-static.hpp','preview-settings-store.hpp','settings-lifecycle.hpp','native-settings.hpp','settings-store.hpp','bound-batch.hpp','native-export-service.hpp','runtime-preferences.hpp','runtime-geometry-shortcuts.hpp','preview-placement.hpp')){Copy-Item -LiteralPath "$RuntimePrefsBuild/$f" -Destination $BuildDirectory}
Copy-Item -LiteralPath "$SettingsServiceBuild/preview-app-root.obj" -Destination $BuildDirectory
Copy-Item -LiteralPath "$PSScriptRoot/preview-cosmetic.hpp" -Destination $BuildDirectory
Copy-Item -LiteralPath "$PSScriptRoot/settings-host-uncertain-fixture.cpp" -Destination $BuildDirectory
# Injection ONLY into disposable test build header, no test hook in staging.
$header=Get-Content -LiteralPath "$PSScriptRoot/preview-settings-service.hpp" -Raw
$marker='using dotty_preview_settings::PrivateApi;';$factory='dotty_static_settings::private_api(),root_->path()'
if(!$header.Contains($marker) -or !$header.Contains($factory)){throw 'service header changed; review injection'}
$header=$header.Replace($marker,$marker+[Environment]::NewLine+'PrivateApi fixture_private_api();').Replace($factory,'fixture_private_api(),root_->path()')
[IO.File]::WriteAllText("$BuildDirectory/preview-settings-service.hpp",$header,[Text.UTF8Encoding]::new($false))
$sdk=Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Windows Kits/10';$inc="$sdk/Include/$SdkVersion";$lib="$sdk/Lib/$SdkVersion"
$env:PATH="$Vc\bin\Hostx64\x64;"+$env:PATH
$env:INCLUDE="$Vc\include;$inc\ucrt;$inc\shared;$inc\um;$inc\cppwinrt"
$env:LIB="$Vc\lib\x64;$lib\ucrt\x64;$lib\um\x64"
Push-Location $BuildDirectory
try{
 & clang-cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD settings-host-uncertain-fixture.cpp /Fosettings-host-uncertain-fixture.obj /Fesettings-host-uncertain-fixture.exe /link preview-app-root.obj runtime-core.lib windowsapp.lib bcrypt.lib kernel32.lib ntdll.lib advapi32.lib user32.lib
 if($LASTEXITCODE){throw 'compile C++'}
 python -c "import subprocess; r=subprocess.run(['settings-host-uncertain-fixture.exe'],creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,text=True,timeout=60); print(r.stdout); print(r.stderr); assert r.returncode==0,r.returncode"
 if($LASTEXITCODE){throw 'fixture'}
}finally{Pop-Location}
