param([Parameter(Mandatory=$true)][string]$Repo,[Parameter(Mandatory=$true)][string]$Runtime,[Parameter(Mandatory=$true)][string]$WebViewSdkDirectory,[Parameter(Mandatory=$true)][string]$WebViewSdkArchive,[string]$Vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207',[string]$SdkVersion='10.0.26100.0')
$ErrorActionPreference='Stop';$env:BLOOD_JOBS='1'
$Repo=(Resolve-Path -LiteralPath $Repo).Path;$Runtime=(Resolve-Path -LiteralPath $Runtime).Path
if((Split-Path (Split-Path -Parent $PSScriptRoot) -Leaf) -ne 'dist'){throw 'isolated source directory required'}
foreach($line in Get-Content -LiteralPath (Join-Path $PSScriptRoot 'INPUTS.sha256')){if($line -notmatch '^([a-f0-9]{64})  (.+)$'){throw 'input manifest'};$hash=$Matches[1];$path=$Matches[2];if((Get-FileHash -LiteralPath (Join-Path $Repo $path)).Hash -ne $hash){throw "Input drift: $path"}}
if((Get-FileHash -LiteralPath (Join-Path $Runtime 'runtime-core.dll')).Hash -ne 'B0D8786265CCCB4A3DE77A8FA993B93215F5E4590BE443D7021C3C29A4A07797' -or (Get-FileHash -LiteralPath (Join-Path $Runtime 'verified-runtime.json')).Hash -ne 'CD2622302598B7E1A747A60EF2D9CF1CDC4246601E6E1403DCB7571BFF71A091'){throw 'Exact116 runtime mismatch'}
if((Get-FileHash -LiteralPath $WebViewSdkArchive).Hash -ne 'EF128016DD1E51C59178C827ED5B8AA3322C57AFA8675D930F8109505542AD74'){throw 'Pinned SDK mismatch'}
$sdk=Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Windows Kits/10';$wv=Join-Path (Resolve-Path -LiteralPath $WebViewSdkDirectory).Path 'build/native'
$env:PATH="$Vc\bin\Hostx64\x64;"+$env:PATH;$env:INCLUDE="$Vc\include;$sdk\Include\$SdkVersion\ucrt;$sdk\Include\$SdkVersion\shared;$sdk\Include\$SdkVersion\um;$sdk\Include\$SdkVersion\winrt;$sdk\Include\$SdkVersion\cppwinrt;$wv\include";$env:LIB="$Vc\lib\x64;$sdk\Lib\$SdkVersion\ucrt\x64;$sdk\Lib\$SdkVersion\um\x64"
$dist=(Resolve-Path -LiteralPath (Join-Path $Repo 'dist')).Path;$build=Join-Path $dist ('agent-typed-export-host-20261229-atomic-owner-'+[Guid]::NewGuid().ToString('N'));New-Item -ItemType Directory -Path $build|Out-Null
foreach($f in @('bound-batch.hpp','typed-export-host.hpp','document-owner-fixture.cpp')){Copy-Item -LiteralPath (Join-Path $PSScriptRoot $f) -Destination $build}
foreach($p in @('native/atomic-io/prototype/adapter.c','native/typed-export-host/native-office-templates.hpp','native/typed-export-host/native-preview-service.hpp','native/wic-codec/wic-codec.cpp','native/wic-codec/wic-codec.h','native/pdf-webview/pdf-stream.hpp','app/print.html','native/export-service/native-export-service.hpp')){Copy-Item -LiteralPath (Join-Path $Repo $p) -Destination $build}
foreach($f in @('runtime-core.h','runtime-core.lib','runtime-core.dll')){Copy-Item -LiteralPath (Join-Path $Runtime $f) -Destination $build}
& node (Join-Path $Repo 'native/typed-export-host/generate-native-oracle.cjs') (Join-Path $Repo 'app') (Join-Path $build 'oracle.json');if($LASTEXITCODE){throw 'oracle'}
& node (Join-Path $Repo 'native/export-service/generate-fixtures.cjs') (Join-Path $build 'oracle.json') (Join-Path $build 'synthetic-fixtures.hpp');if($LASTEXITCODE){throw 'fixture header'}
foreach($d in @('fixture-owned','fixture-owned/outputs','other-owned','missing-owned','reparse-child-owned')){New-Item -ItemType Directory -Path (Join-Path $build $d)|Out-Null}
New-Item -ItemType Junction -Path (Join-Path $build 'reparse-root') -Target (Join-Path $build 'other-owned') | Out-Null
New-Item -ItemType Junction -Path (Join-Path $build 'reparse-child-owned/outputs') -Target (Join-Path $build 'other-owned') | Out-Null
[IO.File]::WriteAllBytes((Join-Path $build 'fixture-owned/outputs/Dotty-2026-12-29-ffffffff.txt'),[Text.Encoding]::ASCII.GetBytes('sentinel'))
Push-Location $build
try {
 & "D:\Program Files\LLVM\bin\clang-cl.exe" /nologo /TC /clang:-std=gnu11 /O1 /MD /LD adapter.c /Feadapter.dll /link ntdll.lib advapi32.lib; if($LASTEXITCODE){throw 'adapter compile'}
 & "$Vc\bin\Hostx64\x64\cl.exe" /nologo /std:c++20 /EHsc /utf-8 /O1 /MD document-owner-fixture.cpp wic-codec.cpp /Fedocument-owner-fixture.exe /link runtime-core.lib windowsapp.lib ole32.lib oleaut32.lib runtimeobject.lib user32.lib shell32.lib advapi32.lib bcrypt.lib windowscodecs.lib (Join-Path $wv 'x64/WebView2LoaderStatic.lib');if($LASTEXITCODE){throw 'native compile'}
 $proc=Start-Process -FilePath (Join-Path $build 'document-owner-fixture.exe') -ArgumentList ('"'+$build+'"') -WindowStyle Hidden -RedirectStandardOutput (Join-Path $build 'native.stdout.log') -RedirectStandardError (Join-Path $build 'native.stderr.log') -Wait -PassThru
 Get-Content -LiteralPath (Join-Path $build 'native.stdout.log'),(Join-Path $build 'native.stderr.log');if($proc.ExitCode){throw 'fixture failed'};Write-Output $build
}finally{Pop-Location}
