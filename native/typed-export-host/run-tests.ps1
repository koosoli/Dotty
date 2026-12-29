param(
 [Parameter(Mandatory=$true)][string]$Repo,
 [Parameter(Mandatory=$true)][string]$Runtime,
 [Parameter(Mandatory=$true)][string]$AtomicAdapter,
 [Parameter(Mandatory=$true)][string]$WebViewSdkDirectory,
 [Parameter(Mandatory=$true)][string]$WebViewSdkArchive,
 [Parameter(Mandatory=$true)][string]$DistDirectory,
 [string]$Vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207',
 [string]$SdkVersion='10.0.26100.0'
)
$ErrorActionPreference='Stop';$env:BLOOD_JOBS='1'
$Repo=(Resolve-Path -LiteralPath $Repo).Path;$Runtime=(Resolve-Path -LiteralPath $Runtime).Path;$AtomicAdapter=(Resolve-Path -LiteralPath $AtomicAdapter).Path;$DistDirectory=(Resolve-Path -LiteralPath $DistDirectory).Path
if((Split-Path $DistDirectory -Leaf) -ne 'dist'){throw 'Use an existing project dist scratch parent'}
if((Get-FileHash -LiteralPath $WebViewSdkArchive -Algorithm SHA256).Hash -ne 'EF128016DD1E51C59178C827ED5B8AA3322C57AFA8675D930F8109505542AD74'){throw 'Pinned WebView SDK archive mismatch'}
$sdk=Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Windows Kits/10';$wv=Join-Path (Resolve-Path -LiteralPath $WebViewSdkDirectory).Path 'build/native'
$env:PATH="$Vc\bin\Hostx64\x64;"+$env:PATH
$env:INCLUDE="$Vc\include;$sdk\Include\$SdkVersion\ucrt;$sdk\Include\$SdkVersion\shared;$sdk\Include\$SdkVersion\um;$sdk\Include\$SdkVersion\winrt;$sdk\Include\$SdkVersion\cppwinrt;$wv\include"
$env:LIB="$Vc\lib\x64;$sdk\Lib\$SdkVersion\ucrt\x64;$sdk\Lib\$SdkVersion\um\x64"
foreach($fixture in @('typed-export-host','native-preview')){
 $prefix=if($fixture -eq 'typed-export-host'){'agent-typed-export-host-20261229-'}else{'agent-native-preview-export-20261229-'}
 $build=Join-Path $DistDirectory ($prefix+[Guid]::NewGuid().ToString('N'));New-Item -ItemType Directory -Path $build -ErrorAction Stop|Out-Null
 foreach($f in @('typed-export-host.hpp','native-office-templates.hpp','native-preview-service.hpp',($fixture+'-fixture.cpp'))){Copy-Item -LiteralPath (Join-Path $PSScriptRoot $f) -Destination $build}
 foreach($path in @('native/bound-batch/bound-batch.hpp','native/export-service/native-export-service.hpp','native/wic-codec/wic-codec.cpp','native/wic-codec/wic-codec.h','native/pdf-webview/pdf-stream.hpp','app/print.html')){Copy-Item -LiteralPath (Join-Path $Repo $path) -Destination $build}
 foreach($f in @('runtime-core.h','runtime-core.lib','runtime-core.dll')){Copy-Item -LiteralPath (Join-Path $Runtime $f) -Destination $build};Copy-Item -LiteralPath $AtomicAdapter -Destination (Join-Path $build 'adapter.dll')
 # Only test-side use of Node, no Electron/browser. No fixture data in source.
 & node (Join-Path $PSScriptRoot 'generate-native-oracle.cjs') (Join-Path $Repo 'app') (Join-Path $build 'oracle.json');if($LASTEXITCODE){throw 'oracle generation'}
 & node (Join-Path $Repo 'native/export-service/generate-fixtures.cjs') (Join-Path $build 'oracle.json') (Join-Path $build 'synthetic-fixtures.hpp');if($LASTEXITCODE){throw 'fixture header generation'}
 Push-Location $build
 try{
  & "$Vc\bin\Hostx64\x64\cl.exe" /nologo /std:c++20 /EHsc /utf-8 /O1 /MD ($fixture+'-fixture.cpp') wic-codec.cpp ('/Fe'+$fixture+'-fixture.exe') /link runtime-core.lib windowsapp.lib ole32.lib oleaut32.lib runtimeobject.lib user32.lib shell32.lib advapi32.lib bcrypt.lib windowscodecs.lib (Join-Path $wv 'x64/WebView2LoaderStatic.lib')
  if($LASTEXITCODE){throw 'native compile/link'}
  $proc=Start-Process -FilePath (Join-Path $build ($fixture+'-fixture.exe')) -ArgumentList ('"'+$build+'"') -WindowStyle Hidden -RedirectStandardOutput (Join-Path $build 'native.stdout.log') -RedirectStandardError (Join-Path $build 'native.stderr.log') -Wait -PassThru
  Get-Content -LiteralPath (Join-Path $build 'native.stdout.log'),(Join-Path $build 'native.stderr.log');if($proc.ExitCode){throw 'native fixture failed'};Write-Output $build
 }finally{Pop-Location}
}
