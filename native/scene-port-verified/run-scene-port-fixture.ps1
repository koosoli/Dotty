param(
 [Parameter(Mandatory=$true)][string]$Repo,[Parameter(Mandatory=$true)][string]$GateBuild,[Parameter(Mandatory=$true)][string]$SceneSources,[Parameter(Mandatory=$true)][string]$Runtime,
 [Parameter(Mandatory=$true)][string]$WebViewSdkDirectory,[Parameter(Mandatory=$true)][string]$WebViewSdkArchive,
 [string]$Vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207',[string]$SdkVersion='10.0.26100.0'
)
$ErrorActionPreference='Stop';$env:BLOOD_JOBS='1'
$Repo=(Resolve-Path -LiteralPath $Repo).Path;$GateBuild=(Resolve-Path -LiteralPath $GateBuild).Path;$SceneSources=(Resolve-Path -LiteralPath $SceneSources).Path;$Runtime=(Resolve-Path -LiteralPath $Runtime).Path
if(!$GateBuild.StartsWith((Join-Path $Repo 'dist\agent-media-ui-build-'),[StringComparison]::OrdinalIgnoreCase)){throw 'Only isolated verified gate build allowed'}
if((Get-FileHash -LiteralPath $WebViewSdkArchive -Algorithm SHA256).Hash -ne 'EF128016DD1E51C59178C827ED5B8AA3322C57AFA8675D930F8109505542AD74'){throw 'Pinned WebView SDK mismatch'}
$proof=Join-Path $Repo 'native/runtime-core/version_proof.py';$before=python $proof binding $Runtime;if($LASTEXITCODE){throw 'Unverified runtime binding'}
$after=python $proof verify-copy $Runtime $GateBuild;if($LASTEXITCODE -or ($before -join "`n").Trim() -cne ($after -join "`n").Trim()){throw 'Gate runtime mismatch'}
$build=Join-Path $Repo ('dist\agent-scene-port-build-'+[Guid]::NewGuid().ToString('N'));New-Item -ItemType Directory -Path $build|Out-Null
function Copy-Verified([string]$Source,[string]$Destination){$expected=(Get-FileHash -LiteralPath $Source).Hash;Copy-Item -LiteralPath $Source -Destination $Destination;if((Get-FileHash -LiteralPath (Join-Path $Destination (Split-Path $Source -Leaf))).Hash -ne $expected -or (Get-FileHash -LiteralPath $Source).Hash -ne $expected){throw 'Source changed during staging'}}
foreach($f in @('adapter.cpp','transport.cpp','coordinator.cpp','shell.cpp','local-ui-gen.cjs','reply-lifecycle.hpp','motion-presentation.hpp','reply-fit.hpp','motion-source-probe.hpp','manual-gesture.hpp','webview_permission.cpp','composition-surface.hpp','permission_policy.hpp','card-frame-cache.hpp','typed-export-host.hpp','native-office-templates.hpp','native-preview-service.hpp','native-export-service.hpp','bound-batch.hpp','wic-codec.h','pdf-stream.hpp','card-frame-script.h','scripts.h','runtime-core.h','runtime-core.lib','runtime-core.dll')){Copy-Verified (Join-Path $GateBuild $f) $build}
foreach($f in @('local-panel.cpp','local-ui-bridge.js','local-scene-frame.hpp')){Copy-Verified (Join-Path $SceneSources $f) $build}
if((Get-FileHash -LiteralPath (Join-Path $build 'local-panel.cpp')).Hash -ne 'EEFC1E0FEF0F8086323BBA3C82C2A8ECEE5B095D233C7E3A05830744BBE2C544' -or (Get-FileHash -LiteralPath (Join-Path $build 'local-ui-bridge.js')).Hash -ne '3FAC331FA5B9190F76AE2B4288620AABF6CA582DD666040B47AC13B0D049C8C6'){throw 'Unreviewed source drift'}
Copy-Verified (Join-Path $PSScriptRoot 'preview-scene-port-fixture.cpp') $build
$port=Get-Content -LiteralPath (Join-Path $GateBuild 'local-preview-port.hpp') -Raw;if((Get-FileHash -LiteralPath (Join-Path $GateBuild 'local-preview-port.hpp')).Hash -ne 'E5330A67B42710B4C4EE814A09A0B34F7DB1692DF7A9BA010062BDFBE15CDFBF'){throw 'Unreviewed local port drift'}
$anchor='#ifdef DOTTY_PREVIEW_FIXTURE';$idx=$port.IndexOf($anchor);if($idx -lt 0){throw 'Fixture-only port insertion point missing'};$inc=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'scene-fixture-port.inc') -Raw;$port=$port.Insert($idx,$inc+"`n")
$receive='if(len<=32768&&s->boundary_.receive(src,std::wstring_view(b,len)))PostMessageW(s->hwnd_,LocalRequestWake,0,0);';if($port.IndexOf($receive) -lt 0){throw 'Exact transport probe anchor missing'}
$receiveFixture=@"
bool accepted=len<=32768&&s->boundary_.receive(src,std::wstring_view(b,len));
#ifdef DOTTY_PREVIEW_FIXTURE
if(len<=32768)s->fixtureSceneObserve(std::wstring_view(b,len),accepted);
#endif
if(accepted)PostMessageW(s->hwnd_,LocalRequestWake,0,0);
"@
$port=$port.Replace($receive,$receiveFixture);[IO.File]::WriteAllText((Join-Path $build 'local-preview-port.hpp'),$port)
$jsPath=Join-Path $build 'local-ui-bridge.js';$js=[IO.File]::ReadAllText($jsPath);$post='try{web.postMessage(wire);}catch{clearTimeout(timer);pending.delete(id);resolve({ok:false,message:''Local bridge unavailable''});}';if($js.IndexOf($post) -lt 0){throw 'Exact synthetic post probe anchor missing'}
$js=$js.Replace($post,'try{if(op==="scene-raster"){window.__dottySceneFixturePost="before";window.__dottySceneFixtureBytes=wire.length;}web.postMessage(wire);if(op==="scene-raster")window.__dottySceneFixturePost="posted";}catch{if(op==="scene-raster")window.__dottySceneFixturePost="throw";clearTimeout(timer);pending.delete(id);resolve({ok:false,message:''Local bridge unavailable''});}');[IO.File]::WriteAllText($jsPath,$js)
$seed=Get-Content -LiteralPath (Join-Path $GateBuild 'preview-state.json') -Raw|ConvertFrom-Json;if($seed.connected -or $seed.ready -or $seed.reply -or $seed.folder -or $seed.preferences.micApproved -or $seed.preferences.rememberMic -or $seed.preferences.url -or $seed.preferences.brainText -or $seed.preferences.outputRoot){throw 'Synthetic seed contains unexpected content'};Copy-Verified (Join-Path $GateBuild 'preview-state.json') $build
$assets=Join-Path $build 'preview-ui-assets';New-Item -ItemType Directory -Path (Join-Path $assets 'fonts')|Out-Null;foreach($f in @('avatar.html','avatar.css','avatar.js','sound-presets.js','navigation.js','film.js','scene.js','protocol.js','fonts\DottyPixels.ttf')){$from=Join-Path $Repo ('app\'+$f);$to=Join-Path $assets $f;Copy-Item -LiteralPath $from -Destination $to;if((Get-FileHash -LiteralPath $from).Hash -ne (Get-FileHash -LiteralPath $to).Hash){throw 'Mapped source copy mismatch'}}
& node (Join-Path $build 'local-ui-gen.cjs') (Join-Path $build 'local-ui-script.h');if($LASTEXITCODE){throw 'Scene local facade generation failed'}
$after=python $proof verify-copy $Runtime $build;if($LASTEXITCODE -or ($before -join "`n").Trim() -cne ($after -join "`n").Trim()){throw 'Scene runtime mismatch'}
$sdk=Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Windows Kits/10';$wv=Join-Path (Resolve-Path -LiteralPath $WebViewSdkDirectory).Path 'build/native';$env:PATH="$Vc\bin\Hostx64\x64;"+$env:PATH;$env:INCLUDE="$Vc\include;$sdk\Include\$SdkVersion\ucrt;$sdk\Include\$SdkVersion\shared;$sdk\Include\$SdkVersion\um;$sdk\Include\$SdkVersion\winrt;$sdk\Include\$SdkVersion\cppwinrt;$wv\include";$env:LIB="$Vc\lib\x64;$sdk\Lib\$SdkVersion\ucrt\x64;$sdk\Lib\$SdkVersion\um\x64"
Push-Location $build
try{
 & cl.exe /nologo /std:c++20 /EHsc /utf-8 /Od /MD preview-scene-port-fixture.cpp /Fepreview-scene-port-fixture.exe /link runtime-core.lib windowsapp.lib ole32.lib oleaut32.lib runtimeobject.lib user32.lib shell32.lib advapi32.lib bcrypt.lib normaliz.lib windowscodecs.lib dcomp.lib (Join-Path $wv 'x64/WebView2LoaderStatic.lib');if($LASTEXITCODE){throw 'Scene actual fixture compile failed'}
 $profile=Join-Path $build ('synthetic-scene-profile-'+[Guid]::NewGuid().ToString('N'));$p=Start-Process -FilePath (Join-Path $build 'preview-scene-port-fixture.exe') -ArgumentList ('"'+$profile+'"') -WindowStyle Hidden -RedirectStandardOutput (Join-Path $build 'scene-port.stdout.log') -RedirectStandardError (Join-Path $build 'scene-port.stderr.log') -Wait -PassThru;Get-Content -LiteralPath (Join-Path $build 'scene-port.stdout.log'),(Join-Path $build 'scene-port.stderr.log');if($p.ExitCode){throw 'Scene actual fixture failed'};Write-Output $build
}finally{Pop-Location}
