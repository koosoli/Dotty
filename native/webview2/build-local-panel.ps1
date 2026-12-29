param(
 [Parameter(Mandatory=$true)][string]$WebViewSdkDirectory,
 [Parameter(Mandatory=$true)][string]$WebViewSdkArchive,
 [Parameter(Mandatory=$true)][string]$VCToolsDirectory,
 [Parameter(Mandatory=$true)][string]$WindowsSdkDirectory,
 [string]$WindowsSdkVersion='10.0.26100.0',
 [Parameter(Mandatory=$true)][string]$RuntimeCoreDirectory,
 [string]$AppSource,
 [string]$OutputDirectory,
 [switch]$RunHiddenRuntimeFixture
)
$ErrorActionPreference='Stop'
$source=$PSScriptRoot;$repo=Split-Path (Split-Path $source -Parent) -Parent
if(!$AppSource){$AppSource=Join-Path $repo 'app'}
if(!$OutputDirectory){$OutputDirectory=Join-Path $repo ('dist\native-local-panel-fixture-'+[Guid]::NewGuid().ToString('N'))}
$base=@{
 WebViewSdkDirectory=$WebViewSdkDirectory;WebViewSdkArchive=$WebViewSdkArchive;
 VCToolsDirectory=$VCToolsDirectory;WindowsSdkDirectory=$WindowsSdkDirectory;
 WindowsSdkVersion=$WindowsSdkVersion;OutputDirectory=$OutputDirectory;AppSource=$AppSource
}
& (Join-Path $source 'build-shell.ps1') @base
if($LASTEXITCODE -ne 0){throw 'Baseline native shell fixture failed'}
$out=(Resolve-Path -LiteralPath $OutputDirectory).Path
# Stage a closed whitelist of original local avatar UI assets, byte-for-byte.
# Never map the app root, installed data or profile into local WebView.
$assets=Join-Path $out 'ui-assets'
New-Item -ItemType Directory -Path (Join-Path $assets 'fonts') -Force | Out-Null
foreach($file in @('avatar.html','avatar.css','avatar.js','sound-presets.js','navigation.js','film.js','scene.js','protocol.js','fonts\DottyPixels.ttf')){
 $from=Join-Path $AppSource $file;$to=Join-Path $assets $file
 Copy-Item -LiteralPath $from -Destination $to
 if((Get-FileHash -LiteralPath $from).Hash -ne (Get-FileHash -LiteralPath $to).Hash){throw 'Local asset copy mismatch'}
}
Copy-Item -LiteralPath (Join-Path $source 'synthetic-state.json') -Destination $out
# Generated from the source-only unified runtime core including reply-media policy; never an installed app DLL.
# Validate reviewed runtime proof before any compiled fixture loads this DLL.
$runtimeProofTool=Join-Path $repo 'native/runtime-core/version_proof.py'
$runtimeBindingBefore=python $runtimeProofTool binding $RuntimeCoreDirectory
if($LASTEXITCODE -ne 0){throw 'Unverified runtime source/ABI binding'}
$runtimeBindingBefore=($runtimeBindingBefore -join "`n").Trim()
$runtimeManifest=Get-Content -LiteralPath (Join-Path $RuntimeCoreDirectory 'verified-runtime.json') -Raw | ConvertFrom-Json
if($runtimeManifest.compiler_archive_sha256 -ne '99ce754484151e748bb0a02d67c5e2889c25ba56f1b1a805a28bc4d96d3f3cbb'){throw 'Unverified runtime compiler archive'}
foreach($file in @('runtime-core.h','runtime-core.lib','runtime-core.dll')){
 $from=Join-Path $RuntimeCoreDirectory $file;if(!(Test-Path -LiteralPath $from -PathType Leaf)){throw 'Build the pinned unified native runtime ABI into a separate directory first'}
 $pin=$runtimeManifest.artifacts.$file
 if(!$pin -or (Get-Item -LiteralPath $from).Length -ne $pin.bytes -or (Get-FileHash -LiteralPath $from -Algorithm SHA256).Hash.ToLowerInvariant() -ne $pin.sha256){throw 'Runtime manifest mismatch'}
 Copy-Item -LiteralPath $from -Destination (Join-Path $out $file)
 if((Get-FileHash -LiteralPath (Join-Path $out $file) -Algorithm SHA256).Hash.ToLowerInvariant() -ne $pin.sha256){throw 'Runtime copy mismatch'}
}
# Verify the exact copied header/import library/DLL before compiling/running
# fixtures. Keep canonical binding of the actual staged inputs as a build receipt.
$runtimeBindingAfter=python $runtimeProofTool verify-copy $RuntimeCoreDirectory $out
if($LASTEXITCODE -ne 0 -or ($runtimeBindingAfter -join "`n").Trim() -cne $runtimeBindingBefore){throw 'Runtime binding/copy changed'}
Set-Content -LiteralPath (Join-Path $out 'runtime-binding.json') -Value $runtimeBindingBefore -Encoding UTF8
Copy-Item -LiteralPath (Join-Path $source 'synthetic-png-url.txt') -Destination $out
# Read source-defined presets only; no user preferences or profile.
node -e "const fs=require('node:fs');const p=require(process.argv[1]);fs.writeFileSync(process.argv[2],JSON.stringify({en:p.englishPresets,de:p.presets}))" (Join-Path $AppSource 'presets.cjs') (Join-Path $out 'synthetic-presets.json')
if($LASTEXITCODE -ne 0){throw 'Source-defined preset staging failed'}
node (Join-Path $source 'local-ui-gen.cjs') (Join-Path $out 'local-ui-script.h')
if($LASTEXITCODE -ne 0){throw 'Local facade generation failed'}
$vc=$VCToolsDirectory;$sdk=$WindowsSdkDirectory;$ver=$WindowsSdkVersion
$wv=Join-Path $WebViewSdkDirectory 'build\native'
$cl=Join-Path $vc 'bin\Hostx64\x64\cl.exe'
$env:PATH="$vc\bin\Hostx64\x64;"+$env:PATH
$env:INCLUDE="$vc\include;$sdk\Include\$ver\ucrt;$sdk\Include\$ver\shared;$sdk\Include\$ver\um;$sdk\Include\$ver\winrt;$sdk\Include\$ver\cppwinrt;$wv\include"
$env:LIB="$vc\lib\x64;$sdk\Lib\$ver\ucrt\x64;$sdk\Lib\$ver\um\x64"
$env:BLOOD_JOBS='1'
Push-Location $out
try{
 foreach($name in @('local-panel-fixture','local-image-fixture','service-dispatch-fixture','runtime-local-panel-fixture')){
  & $cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD "/I$out" (Join-Path $source ($name+'.cpp')) "/Fo$out\$name.obj" "/Fe$out\$name.exe" /link windowsapp.lib ole32.lib runtimeobject.lib user32.lib shell32.lib advapi32.lib (Join-Path $out 'runtime-core.lib') (Join-Path $wv 'x64\WebView2LoaderStatic.lib')
  if($LASTEXITCODE -ne 0){throw "$name compile failed"}
 }
 & (Join-Path $out 'local-panel-fixture.exe');if($LASTEXITCODE -ne 0){throw 'Local panel boundary fixture failed'}
 & (Join-Path $out 'local-image-fixture.exe');if($LASTEXITCODE -ne 0){throw 'Local reply image boundary fixture failed'}
 & (Join-Path $out 'service-dispatch-fixture.exe');if($LASTEXITCODE -ne 0){throw 'Unified service dispatcher fixture failed'}
 if($RunHiddenRuntimeFixture){
  $tag=[Guid]::NewGuid().ToString('N');$profile=Join-Path $out ('runtime-fixture-profile-'+$tag)
  $stdout=Join-Path $out 'local-panel-runtime-stdout.txt';$stderr=Join-Path $out 'local-panel-runtime-stderr.txt'
  $p=Start-Process -FilePath (Join-Path $out 'runtime-local-panel-fixture.exe') -ArgumentList ('"'+$profile+'"') -WindowStyle Hidden -RedirectStandardOutput $stdout -RedirectStandardError $stderr -Wait -PassThru
  Get-Content -LiteralPath $stdout,$stderr
  if($p.ExitCode -ne 0){throw 'Integrated local avatar hidden runtime incomplete'}
 }
}finally{Pop-Location}
