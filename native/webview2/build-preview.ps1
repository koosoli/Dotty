param(
 [Parameter(Mandatory=$true)][string]$WebViewSdkDirectory,
 [Parameter(Mandatory=$true)][string]$WebViewSdkArchive,
 [Parameter(Mandatory=$true)][string]$VCToolsDirectory,
 [Parameter(Mandatory=$true)][string]$WindowsSdkDirectory,
 [Parameter(Mandatory=$true)][string]$RuntimeCoreDirectory,
 [string]$WindowsSdkVersion='10.0.26100.0',
 [string]$AppSource,
 [string]$AtlasSource,
 [string]$OutputDirectory
)
$ErrorActionPreference='Stop';$source=$PSScriptRoot;$repo=Split-Path (Split-Path $source -Parent) -Parent
if(!$AppSource){$AppSource=Join-Path $repo 'app'}
if(!$OutputDirectory){$OutputDirectory=Join-Path $repo ('dist\native-preview-'+[Guid]::NewGuid().ToString('N'))}
$base=@{WebViewSdkDirectory=$WebViewSdkDirectory;WebViewSdkArchive=$WebViewSdkArchive;VCToolsDirectory=$VCToolsDirectory;WindowsSdkDirectory=$WindowsSdkDirectory;WindowsSdkVersion=$WindowsSdkVersion;RuntimeCoreDirectory=$RuntimeCoreDirectory;AppSource=$AppSource;OutputDirectory=$OutputDirectory}
# Build source-verified separate hidden fixture and unified-runtime tests.
& (Join-Path $source 'build-local-panel.ps1') @base
if($LASTEXITCODE -ne 0){throw 'Base fixture build/test failed'}
if(!$AtlasSource){$AtlasSource=Join-Path $repo 'native\preview\atlas'}
$out=(Resolve-Path -LiteralPath $OutputDirectory).Path
# Preserve exact original assets copied by base build, separate copy for actual
# production-shaped local hidden fixture. No user folders/profile are mapped.
$seedPath=Join-Path $source 'preview-state.json'
$seed=Get-Content -LiteralPath $seedPath -Raw | ConvertFrom-Json
if($seed.connected -or $seed.ready -or $seed.reply -or $seed.folder -or $seed.preferences.micApproved -or $seed.preferences.rememberMic -or $seed.preferences.url -or $seed.preferences.brainText -or $seed.preferences.outputRoot){throw 'Preview seed may contain only non-sensitive visual settings'}
Copy-Item -LiteralPath $seedPath -Destination (Join-Path $out 'preview-state.json')
$localFixture=Join-Path $out 'preview-ui-assets';New-Item -ItemType Directory -Path (Join-Path $localFixture 'fonts') -Force|Out-Null
foreach($file in @('avatar.html','avatar.css','avatar.js','sound-presets.js','navigation.js','film.js','scene.js','protocol.js','fonts\DottyPixels.ttf')){Copy-Item -LiteralPath (Join-Path $out ('ui-assets\'+$file)) -Destination (Join-Path $localFixture $file)}
# Runtime C++ atlas reader checks pinned source asset whitelist and hashes.
$atlas=Join-Path $out 'atlas';New-Item -ItemType Directory -Path $atlas -Force|Out-Null
Get-ChildItem -LiteralPath $AtlasSource -File | Where-Object Name -ne '.gitattributes' | ForEach-Object {Copy-Item -LiteralPath $_.FullName -Destination (Join-Path $atlas $_.Name)}
New-Item -ItemType Directory -Path (Join-Path $out 'build') -Force|Out-Null
Copy-Item -LiteralPath (Join-Path $out 'runtime-core.h') -Destination (Join-Path $out 'build\hit.h')
$vc=$VCToolsDirectory;$sdk=$WindowsSdkDirectory;$ver=$WindowsSdkVersion;$wv=Join-Path $WebViewSdkDirectory 'build\native';$cl=Join-Path $vc 'bin\Hostx64\x64\cl.exe'
$env:PATH="$vc\bin\Hostx64\x64;"+$env:PATH;$env:INCLUDE="$vc\include;$sdk\Include\$ver\ucrt;$sdk\Include\$ver\shared;$sdk\Include\$ver\um;$sdk\Include\$ver\winrt;$sdk\Include\$ver\cppwinrt;$wv\include";$env:LIB="$vc\lib\x64;$sdk\Lib\$ver\ucrt\x64;$sdk\Lib\$ver\um\x64"
Copy-Item -LiteralPath (Join-Path $repo 'native/settings-host/native-settings.hpp') -Destination (Join-Path $out 'native-settings.hpp')
Push-Location $out
try{
 & $cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD "/I$out" (Join-Path $source 'preview-main.cpp') (Join-Path $source 'preview_visual.cpp') (Join-Path $source 'interaction.cpp') (Join-Path $source 'layered_transport.cpp') "/Fe$out\DottyNativePreview.exe" /link /SUBSYSTEM:WINDOWS windowsapp.lib ole32.lib runtimeobject.lib user32.lib shell32.lib advapi32.lib gdi32.lib bcrypt.lib dcomp.lib (Join-Path $out 'runtime-core.lib') (Join-Path $wv 'x64\WebView2LoaderStatic.lib')
 if($LASTEXITCODE -ne 0){throw 'Native preview compilation failed'}
 & $cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD "/I$out" (Join-Path $source 'preview-policy-fixture.cpp') "/Fo$out\preview-policy-fixture.obj" "/Fe$out\preview-policy-fixture.exe" /link windowsapp.lib ole32.lib runtimeobject.lib user32.lib shell32.lib advapi32.lib (Join-Path $wv 'x64\WebView2LoaderStatic.lib')
 if($LASTEXITCODE -ne 0){throw 'Preview policy compilation failed'}
 & (Join-Path $out 'preview-policy-fixture.exe');if($LASTEXITCODE -ne 0){throw 'Preview route policy failed'}
 & $cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD (Join-Path $source 'auth-popup-policy-fixture.cpp') "/Fo$out\auth-popup-policy-fixture.obj" "/Fe$out\auth-popup-policy-fixture.exe"
 if($LASTEXITCODE -ne 0){throw 'Auth popup admission policy compile failed'}
 & (Join-Path $out 'auth-popup-policy-fixture.exe');if($LASTEXITCODE -ne 0){throw 'Auth popup admission policy failed'}
 & $cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD "/I$out" (Join-Path $source 'preview-local-port-fixture.cpp') "/Fo$out\preview-local-port-fixture.obj" "/Fe$out\preview-local-port-fixture.exe" /link windowsapp.lib ole32.lib runtimeobject.lib user32.lib shell32.lib advapi32.lib dcomp.lib (Join-Path $out 'runtime-core.lib') (Join-Path $wv 'x64\WebView2LoaderStatic.lib')
 if($LASTEXITCODE -ne 0){throw 'Local preview port compilation failed'}
 & $cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD "/I$out" (Join-Path $source 'preview-settings-policy-fixture.cpp') "/Fo$out\preview-settings-policy-fixture.obj" "/Fe$out\preview-settings-policy-fixture.exe" /link windowsapp.lib ole32.lib runtimeobject.lib user32.lib (Join-Path $out 'runtime-core.lib')
 if($LASTEXITCODE -ne 0){throw 'Native appearance and inline approval fixture compile failed'}
 & (Join-Path $out 'preview-settings-policy-fixture.exe');if($LASTEXITCODE -ne 0){throw 'Native appearance and inline approval fixture failed'}
 & $cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD "/I$out" (Join-Path $source 'preview135-hover-fixture.cpp') (Join-Path $source 'interaction.cpp') (Join-Path $source 'layered_transport.cpp') "/Fe$out\preview135-hover-fixture.exe" /link user32.lib gdi32.lib bcrypt.lib (Join-Path $out 'runtime-core.lib')
 if($LASTEXITCODE -ne 0){throw 'Exact German 135 hover raster proof compile failed'}
 & (Join-Path $out 'preview135-hover-fixture.exe');if($LASTEXITCODE -ne 0){throw 'Exact German 135 hover raster proof failed'}
 & $cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD "/I$out" (Join-Path $source 'composition-surface-fixture.cpp') "/Fo$out\composition-surface-fixture.obj" "/Fe$out\composition-surface-fixture.exe" /link user32.lib
 if($LASTEXITCODE -ne 0){throw 'Transparent composition surface fixture compile failed'}
 & (Join-Path $out 'composition-surface-fixture.exe');if($LASTEXITCODE -ne 0){throw 'Transparent composition surface fixture failed'}
 & $cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD "/I$out" /DDOTTY_VISUAL_TAP_FIXTURE /c (Join-Path $source 'preview_visual.cpp') "/Fo$out\preview-visual-fixture.obj"
 if($LASTEXITCODE -ne 0){throw 'Actual hidden native tap fixture object compile failed'}
 & $cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD "/I$out" (Join-Path $source 'native-tap-fixture.cpp') (Join-Path $out 'preview-visual-fixture.obj') (Join-Path $source 'interaction.cpp') (Join-Path $source 'layered_transport.cpp') "/Fe$out\native-tap-fixture.exe" /link user32.lib gdi32.lib bcrypt.lib (Join-Path $out 'runtime-core.lib')
 if($LASTEXITCODE -ne 0){throw 'Actual native tap fixture compile failed'}
 & (Join-Path $out 'native-tap-fixture.exe') (Join-Path $out 'atlas');if($LASTEXITCODE -ne 0){throw 'Actual native tap fixture failed'}
 & $cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD "/I$out" (Join-Path $source 'preview-host-lifecycle-fixture.cpp') (Join-Path $out 'preview-visual-fixture.obj') (Join-Path $source 'interaction.cpp') (Join-Path $source 'layered_transport.cpp') "/Fe$out\preview-host-lifecycle-fixture.exe" /link windowsapp.lib ole32.lib runtimeobject.lib user32.lib shell32.lib advapi32.lib gdi32.lib bcrypt.lib dcomp.lib (Join-Path $out 'runtime-core.lib') (Join-Path $wv 'x64\WebView2LoaderStatic.lib')
 if($LASTEXITCODE -ne 0){throw 'Actual hidden host lifecycle fixture compile failed'}
 # Preserve exact runtime binding and host SHA from this actual compile. This
 # is a compiled-only receipt, NOT reviewed hidden fixture acceptance.
 $runtimeProofTool=Join-Path $repo 'native/runtime-core/version_proof.py'
 $runtimeBinding=python $runtimeProofTool verify-copy $RuntimeCoreDirectory $out
 if($LASTEXITCODE -ne 0){throw 'Final preview runtime copy/binding failed'}
 $runtimeBinding=($runtimeBinding -join "`n").Trim()
 $staged=(Get-Content -LiteralPath (Join-Path $out 'runtime-binding.json') -Raw).Trim()
 if($runtimeBinding -cne $staged){throw 'Runtime changed since fixture/build staging'}
 $hostHash=(Get-FileHash -LiteralPath (Join-Path $out 'DottyNativePreview.exe') -Algorithm SHA256).Hash.ToLowerInvariant()
 @{schema='dotty-native-preview-build-v1';status='compiled-only';host_sha256=$hostHash;runtime_binding=($runtimeBinding | ConvertFrom-Json)} | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath (Join-Path $out 'host-build-receipt.json') -Encoding UTF8

 # NEVER launch preview from build; explicit --fixture is available separately.
 Write-Output "Built native preview (not launched): $out\DottyNativePreview.exe"
}finally{Pop-Location}
