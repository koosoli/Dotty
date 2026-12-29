param(
 [Parameter(Mandatory=$true)][string]$Repo,[Parameter(Mandatory=$true)][string]$LocalSources,[Parameter(Mandatory=$true)][string]$Runtime,[Parameter(Mandatory=$true)][string]$GateBuild,
 [Parameter(Mandatory=$true)][string]$WebViewSdkDirectory,[Parameter(Mandatory=$true)][string]$WebViewSdkArchive,
 [string]$Vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207',[string]$SdkVersion='10.0.26100.0'
)
$ErrorActionPreference='Stop';$env:BLOOD_JOBS='1'
$Repo=(Resolve-Path -LiteralPath $Repo).Path;$LocalSources=(Resolve-Path -LiteralPath $LocalSources).Path;$Runtime=(Resolve-Path -LiteralPath $Runtime).Path;$GateBuild=(Resolve-Path -LiteralPath $GateBuild).Path
if(!(($GateBuild.StartsWith((Join-Path $Repo 'dist\agent-media-ui-build-'),[StringComparison]::OrdinalIgnoreCase)))){throw 'Use exact existing isolated gate build only'}
if((Get-FileHash -LiteralPath $WebViewSdkArchive -Algorithm SHA256).Hash -ne 'EF128016DD1E51C59178C827ED5B8AA3322C57AFA8675D930F8109505542AD74'){throw 'Pinned WebView SDK mismatch'}
$proof=Join-Path $Repo 'native/runtime-core/version_proof.py';$before=python $proof binding $Runtime;if($LASTEXITCODE){throw 'Unverified runtime binding'}
$after=python $proof verify-copy $Runtime $GateBuild;if($LASTEXITCODE -or ($before -join "`n").Trim() -cne ($after -join "`n").Trim()){throw 'Gate runtime mismatch'}
if((Get-FileHash -LiteralPath (Join-Path $GateBuild 'local-preview-port.hpp')).Hash -ne '64FD654D9C3C94D530E9176AB58237E666B3D1EF15E01BC74AFFADAE6B01AE76'){throw 'Fixed CardFrame port patch mismatch'}
foreach($f in @('reply-fit.hpp','motion-source-probe.hpp','webview_permission.cpp','composition-surface.hpp','permission_policy.hpp')){Copy-Item -LiteralPath (Join-Path $LocalSources $f) -Destination $GateBuild}
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'preview-card-port-minimal-fixture.cpp') -Destination $GateBuild
$seed=Get-Content -LiteralPath (Join-Path $LocalSources 'preview-state.json') -Raw | ConvertFrom-Json
if($seed.connected -or $seed.ready -or $seed.reply -or $seed.folder -or $seed.preferences.micApproved -or $seed.preferences.rememberMic -or $seed.preferences.url -or $seed.preferences.brainText -or $seed.preferences.outputRoot){throw 'Synthetic seed contains unexpected content'}
Copy-Item -LiteralPath (Join-Path $LocalSources 'preview-state.json') -Destination $GateBuild
$assets=Join-Path $GateBuild 'preview-ui-assets';if(Test-Path -LiteralPath $assets){throw 'Expected fresh synthetic mapped asset directory'};New-Item -ItemType Directory -Path (Join-Path $assets 'fonts')|Out-Null
foreach($file in @('avatar.html','avatar.css','avatar.js','sound-presets.js','navigation.js','film.js','scene.js','protocol.js','fonts\DottyPixels.ttf')){$from=Join-Path $Repo ('app\'+$file);$to=Join-Path $assets $file;Copy-Item -LiteralPath $from -Destination $to;if((Get-FileHash -LiteralPath $from).Hash -ne (Get-FileHash -LiteralPath $to).Hash){throw 'Mapped source copy mismatch'}}
$sdk=Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Windows Kits/10';$wv=Join-Path (Resolve-Path -LiteralPath $WebViewSdkDirectory).Path 'build/native';$env:PATH="$Vc\bin\Hostx64\x64;"+$env:PATH;$env:INCLUDE="$Vc\include;$sdk\Include\$SdkVersion\ucrt;$sdk\Include\$SdkVersion\shared;$sdk\Include\$SdkVersion\um;$sdk\Include\$SdkVersion\winrt;$sdk\Include\$SdkVersion\cppwinrt;$wv\include";$env:LIB="$Vc\lib\x64;$sdk\Lib\$SdkVersion\ucrt\x64;$sdk\Lib\$SdkVersion\um\x64"
Push-Location $GateBuild
try{
 & cl.exe /nologo /std:c++20 /EHsc /utf-8 /Od /MD preview-card-port-minimal-fixture.cpp /Fepreview-card-port-minimal-fixture.exe /link runtime-core.lib windowsapp.lib ole32.lib oleaut32.lib runtimeobject.lib user32.lib shell32.lib advapi32.lib bcrypt.lib normaliz.lib windowscodecs.lib dcomp.lib (Join-Path $wv 'x64/WebView2LoaderStatic.lib');if($LASTEXITCODE){throw 'fixed card port fixture compile failed'}
 $profile=Join-Path $GateBuild ('synthetic-card-profile-'+[Guid]::NewGuid().ToString('N'));$p=Start-Process -FilePath (Join-Path $GateBuild 'preview-card-port-minimal-fixture.exe') -ArgumentList ('"'+$profile+'"') -WindowStyle Hidden -RedirectStandardOutput (Join-Path $GateBuild 'card-port.stdout.log') -RedirectStandardError (Join-Path $GateBuild 'card-port.stderr.log') -Wait -PassThru;Get-Content -LiteralPath (Join-Path $GateBuild 'card-port.stdout.log'),(Join-Path $GateBuild 'card-port.stderr.log');if($p.ExitCode){throw 'fixed card port fixture failed'};Write-Output $GateBuild
}finally{Pop-Location}
