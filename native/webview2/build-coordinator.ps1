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
if(!$OutputDirectory){$OutputDirectory=Join-Path $repo ('dist\native-coordinator-fixture-'+[Guid]::NewGuid().ToString('N'))}
# Existing pinned build validates SDK archive/extract, generates current scripts,
# compiles and tests the baseline fixtures without opening any WebView.
$base=@{
 WebViewSdkDirectory=$WebViewSdkDirectory;WebViewSdkArchive=$WebViewSdkArchive;
 VCToolsDirectory=$VCToolsDirectory;WindowsSdkDirectory=$WindowsSdkDirectory;
 WindowsSdkVersion=$WindowsSdkVersion;OutputDirectory=$OutputDirectory
}
if($AppSource){$base.AppSource=$AppSource}
& (Join-Path $source 'build.ps1') @base
if($LASTEXITCODE -ne 0){throw 'Baseline bridge fixture failed'}
$out=(Resolve-Path -LiteralPath $OutputDirectory).Path
$vc=$VCToolsDirectory;$sdk=$WindowsSdkDirectory;$ver=$WindowsSdkVersion
$wv=Join-Path $WebViewSdkDirectory 'build\native'
$cl=Join-Path $vc 'bin\Hostx64\x64\cl.exe'
$env:PATH="$vc\bin\Hostx64\x64;"+$env:PATH
$env:INCLUDE="$vc\include;$sdk\Include\$ver\ucrt;$sdk\Include\$ver\shared;$sdk\Include\$ver\um;$sdk\Include\$ver\winrt;$sdk\Include\$ver\cppwinrt;$wv\include"
$env:LIB="$vc\lib\x64;$sdk\Lib\$ver\ucrt\x64;$sdk\Lib\$ver\um\x64"
$env:BLOOD_JOBS='1'
Push-Location $out
try{
 foreach($name in @('coordinator-fixture','runtime-coordinator-fixture')){
  & $cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD "/I$out" (Join-Path $source ($name+'.cpp')) "/Fo$out\$name.obj" "/Fe$out\$name.exe" /link windowsapp.lib ole32.lib runtimeobject.lib user32.lib (Join-Path $wv 'x64\WebView2LoaderStatic.lib')
  if($LASTEXITCODE -ne 0){throw "$name compile failed"}
 }
 & (Join-Path $out 'coordinator-fixture.exe');if($LASTEXITCODE -ne 0){throw 'Coordinator lifecycle fixture failed'}
 if($RunHiddenRuntimeFixture){
  $tag=[Guid]::NewGuid().ToString('N');$profile=Join-Path $out ('runtime-fixture-profile-'+$tag)
  $stdout=Join-Path $out 'coordinator-runtime-stdout.txt';$stderr=Join-Path $out 'coordinator-runtime-stderr.txt'
  $p=Start-Process -FilePath (Join-Path $out 'runtime-coordinator-fixture.exe') -ArgumentList ('"'+$profile+'"') -WindowStyle Hidden -RedirectStandardOutput $stdout -RedirectStandardError $stderr -Wait -PassThru
  Get-Content -LiteralPath $stdout,$stderr
  if($p.ExitCode -ne 0){throw 'Integrated hidden runtime incomplete'}
 }
}finally{Pop-Location}
