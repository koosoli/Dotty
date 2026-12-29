param(
 [Parameter(Mandatory=$true)][string]$Repo,
 [Parameter(Mandatory=$true)][string]$LocalSources,
 [Parameter(Mandatory=$true)][string]$Runtime,
 [Parameter(Mandatory=$true)][string]$WebViewSdkDirectory,
 [Parameter(Mandatory=$true)][string]$WebViewSdkArchive,
 [string]$Vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207',
 [string]$SdkVersion='10.0.26100.0'
)
$ErrorActionPreference='Stop';$env:BLOOD_JOBS='1'
$Repo=(Resolve-Path -LiteralPath $Repo).Path;$LocalSources=(Resolve-Path -LiteralPath $LocalSources).Path;$Runtime=(Resolve-Path -LiteralPath $Runtime).Path
if((Get-FileHash -LiteralPath $WebViewSdkArchive -Algorithm SHA256).Hash -ne 'EF128016DD1E51C59178C827ED5B8AA3322C57AFA8675D930F8109505542AD74'){throw 'Pinned WebView SDK mismatch'}
$proof=Join-Path $Repo 'native/runtime-core/version_proof.py';$before=python $proof binding $Runtime;if($LASTEXITCODE){throw 'Unverified runtime binding'}
& python (Join-Path $PSScriptRoot 'prepare-recipe-patch.py') $Repo;if($LASTEXITCODE){throw 'recipe source patch generation'}
$build=Join-Path $Repo ('dist\agent-owned-media-build-'+[Guid]::NewGuid().ToString('N'));New-Item -ItemType Directory -Path $build -ErrorAction Stop|Out-Null
foreach($f in @('selected-file-reader.cpp','owned-media-backend.hpp','owned-media-menu.hpp','owned-media-fixture.cpp','generate-fixtures.py','card-frame-source.js','card-frame-gen.cjs','card-frame-cache.hpp','recipe-library.hpp','native-export-service.hpp','typed-export-host.hpp')){Copy-Item -LiteralPath (Join-Path $PSScriptRoot $f) -Destination $build}
foreach($f in @('adapter.cpp','transport.cpp','coordinator.cpp','shell.cpp','local-panel.cpp','local-ui-bridge.js','local-ui-gen.cjs','private-local-services.hpp','reply-lifecycle.hpp','motion-presentation.hpp')){Copy-Item -LiteralPath (Join-Path $LocalSources $f) -Destination $build}
foreach($f in @('native/attachment-host/attachment-host.hpp','native/typed-export-host/native-office-templates.hpp','native/typed-export-host/native-preview-service.hpp','native/bound-batch/bound-batch.hpp','native/wic-codec/wic-codec.cpp','native/wic-codec/wic-codec.h','native/pdf-webview/pdf-stream.hpp')){Copy-Item -LiteralPath (Join-Path $Repo $f) -Destination $build}
foreach($f in @('runtime-core.h','runtime-core.lib','runtime-core.dll')){Copy-Item -LiteralPath (Join-Path $Runtime $f) -Destination $build}
$after=python $proof verify-copy $Runtime $build;if($LASTEXITCODE -or ($before -join "`n").Trim() -cne ($after -join "`n").Trim()){throw 'Runtime binding copy mismatch'}
$env:DOTTY_NATIVE_APP_DIR=Join-Path $Repo 'app';$env:DOTTY_APP_SOURCE=$env:DOTTY_NATIVE_APP_DIR
& node (Join-Path $Repo 'native/webview2/bridge-gen.cjs') (Join-Path $build 'scripts.h');if($LASTEXITCODE){throw 'DOM source generation'}
& node (Join-Path $build 'local-ui-gen.cjs') (Join-Path $build 'local-ui-script.h');if($LASTEXITCODE){throw 'local facade generation'}
& node (Join-Path $build 'card-frame-gen.cjs') $Repo (Join-Path $build 'card-frame-script.h');if($LASTEXITCODE){throw 'trusted card framing generation'}
$fixture=Join-Path $build ('fixture-'+[Guid]::NewGuid().ToString('N'));New-Item -ItemType Directory -Path $fixture -ErrorAction Stop|Out-Null
& python (Join-Path $build 'generate-fixtures.py') $fixture;if($LASTEXITCODE){throw 'synthetic image fixture generation'}
$sdk=Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Windows Kits/10';$wv=Join-Path (Resolve-Path -LiteralPath $WebViewSdkDirectory).Path 'build/native';$env:PATH="$Vc\bin\Hostx64\x64;"+$env:PATH;$env:INCLUDE="$Vc\include;$sdk\Include\$SdkVersion\ucrt;$sdk\Include\$SdkVersion\shared;$sdk\Include\$SdkVersion\um;$sdk\Include\$SdkVersion\winrt;$sdk\Include\$SdkVersion\cppwinrt;$wv\include";$env:LIB="$Vc\lib\x64;$sdk\Lib\$SdkVersion\ucrt\x64;$sdk\Lib\$SdkVersion\um\x64"
Push-Location $build
try{
 & clang-cl /nologo /TC /c /O1 /MD /DAPI= (Join-Path $Repo 'native/atomic-io/prototype/adapter.c') /Foatomic.obj;if($LASTEXITCODE){throw 'canonical static atomic adapter failed'}
 & clang-cl /nologo /TC /c /O1 /MD /DDOTTY_PICKER_ENABLE_UI=0 (Join-Path $Repo 'native/picker/prototype/picker.c') /Fopicker-disabled.obj;if($LASTEXITCODE){throw 'disabled picker failed'}
 # Compile enabled branch only for source review. NEVER link or call in tests.
 & clang-cl /nologo /TC /c /O1 /MD /DDOTTY_PICKER_ENABLE_UI=1 (Join-Path $Repo 'native/picker/prototype/picker.c') /Fopicker-enabled.obj;if($LASTEXITCODE){throw 'enabled picker source compile failed'}
 & clang-cl /nologo /std:c++20 /EHsc /utf-8 /Od /MD owned-media-fixture.cpp wic-codec.cpp atomic.obj picker-disabled.obj /Feowned-media-fixture.exe /link runtime-core.lib windowsapp.lib ole32.lib oleaut32.lib runtimeobject.lib user32.lib shell32.lib advapi32.lib bcrypt.lib normaliz.lib windowscodecs.lib ntdll.lib (Join-Path $wv 'x64/WebView2LoaderStatic.lib');if($LASTEXITCODE){throw 'owned media fixture build'}
 $p=Start-Process -FilePath (Join-Path $build 'owned-media-fixture.exe') -ArgumentList ('"'+$fixture+'"') -WindowStyle Hidden -RedirectStandardOutput (Join-Path $build 'native.stdout.log') -RedirectStandardError (Join-Path $build 'native.stderr.log') -Wait -PassThru;Get-Content -LiteralPath (Join-Path $build 'native.stdout.log'),(Join-Path $build 'native.stderr.log');if($p.ExitCode){throw 'owned media fixture failed'};Write-Output $build
}finally{Pop-Location}
