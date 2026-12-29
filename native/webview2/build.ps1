param(
 [Parameter(Mandatory=$true)][string]$WebViewSdkDirectory,
 [Parameter(Mandatory=$true)][string]$WebViewSdkArchive,
 [Parameter(Mandatory=$true)][string]$VCToolsDirectory,
 [Parameter(Mandatory=$true)][string]$WindowsSdkDirectory,
 [string]$WindowsSdkVersion='10.0.26100.0',
 [string]$AppSource,
 [string]$OutputDirectory,
 [switch]$RunHiddenRuntimeFixture
)
$ErrorActionPreference='Stop'
$source=$PSScriptRoot
$repo=Split-Path (Split-Path $source -Parent) -Parent
if(!$AppSource){$AppSource=Join-Path $repo 'app'}
if(!$OutputDirectory){$OutputDirectory=Join-Path $repo ('dist\native-webview2-fixture-'+[Guid]::NewGuid().ToString('N'))}
if(Test-Path -LiteralPath $OutputDirectory){throw 'Choose a new isolated output directory'}
if((Get-FileHash -LiteralPath $WebViewSdkArchive -Algorithm SHA256).Hash -ne 'EF128016DD1E51C59178C827ED5B8AA3322C57AFA8675D930F8109505542AD74'){throw 'Pinned WebView2 SDK archive SHA256 mismatch'}
# Confirm the exact extracted SDK files consumed by the compiler/linker also
# match the verified archive rather than trusting a mutable extraction folder.
Add-Type -AssemblyName System.IO.Compression.FileSystem
$archive=[IO.Compression.ZipFile]::OpenRead((Resolve-Path -LiteralPath $WebViewSdkArchive).Path)
try{
 foreach($entryName in @('build/native/include/WebView2.h','build/native/include/WebView2EnvironmentOptions.h','build/native/x64/WebView2LoaderStatic.lib')){
  $entry=$archive.GetEntry($entryName);if(!$entry){throw 'Pinned SDK archive missing expected entry'}
  $stream=$entry.Open()
  try{$hash=[Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($stream))}finally{$stream.Dispose()}
  $local=Join-Path $WebViewSdkDirectory ($entryName.Replace('/','\'))
  if((Get-FileHash -LiteralPath $local -Algorithm SHA256).Hash -ne $hash){throw 'Extracted SDK file differs from pinned archive'}
 }
}finally{$archive.Dispose()}
$wv=Join-Path $WebViewSdkDirectory 'build\native'
$vc=$VCToolsDirectory;$sdk=$WindowsSdkDirectory;$ver=$WindowsSdkVersion
$cl=Join-Path $vc 'bin\Hostx64\x64\cl.exe'
foreach($p in @($cl,(Join-Path $wv 'include\WebView2.h'),(Join-Path $wv 'x64\WebView2LoaderStatic.lib'),(Join-Path $AppSource 'dot-bridge.cjs'))){if(!(Test-Path -LiteralPath $p)){throw 'Missing pinned local dependency'}}
New-Item -ItemType Directory -Path $OutputDirectory | Out-Null
$out=(Resolve-Path -LiteralPath $OutputDirectory).Path
$env:PATH="$vc\bin\Hostx64\x64;"+$env:PATH
$env:INCLUDE="$vc\include;$sdk\Include\$ver\ucrt;$sdk\Include\$ver\shared;$sdk\Include\$ver\um;$sdk\Include\$ver\winrt;$sdk\Include\$ver\cppwinrt;$wv\include"
$env:LIB="$vc\lib\x64;$sdk\Lib\$ver\ucrt\x64;$sdk\Lib\$ver\um\x64"
$env:DOTTY_NATIVE_APP_DIR=(Resolve-Path -LiteralPath $AppSource).Path
$env:DOTTY_NATIVE_FIXTURE_DIR=$out
$env:BLOOD_JOBS='1'
Push-Location $out
try{
 node (Join-Path $source 'bridge-gen.cjs') (Join-Path $out 'scripts.h')
 if($LASTEXITCODE -ne 0){throw 'Template generation failed'}
 foreach($name in @('fixture','transport-fixture','runtime-fixture')){
  & $cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD "/I$out" (Join-Path $source ($name+'.cpp')) "/Fo$out\$name.obj" "/Fe$out\$name.exe" /link windowsapp.lib ole32.lib runtimeobject.lib user32.lib (Join-Path $wv 'x64\WebView2LoaderStatic.lib')
  if($LASTEXITCODE -ne 0){throw "$name compile failed"}
 }
 & (Join-Path $out 'fixture.exe');if($LASTEXITCODE -ne 0){throw 'Native fixture failed'}
 & (Join-Path $out 'transport-fixture.exe');if($LASTEXITCODE -ne 0){throw 'Native transport fixture failed'}
 $tests=Get-ChildItem (Join-Path $source 'tests') -Filter '*.test.cjs' | Select-Object -ExpandProperty FullName
 node --test --test-concurrency=1 (Join-Path $source 'native-parity.test.cjs') @tests
 if($LASTEXITCODE -ne 0){throw 'Offline parity fixtures failed'}
 if($RunHiddenRuntimeFixture){
  $tag=[Guid]::NewGuid().ToString('N');$profile=Join-Path $out ('runtime-fixture-profile-'+$tag)
  $stdout=Join-Path $out 'runtime-stdout.txt';$stderr=Join-Path $out 'runtime-stderr.txt'
  $p=Start-Process -FilePath (Join-Path $out 'runtime-fixture.exe') -ArgumentList ('"'+$profile+'"') -WindowStyle Hidden -RedirectStandardOutput $stdout -RedirectStandardError $stderr -Wait -PassThru
  Get-Content -LiteralPath $stdout,$stderr
  if($p.ExitCode -ne 0){throw 'Hidden runtime fixture incomplete'}
 }
}finally{Pop-Location}
