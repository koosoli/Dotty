param([Parameter(Mandatory=$true)][string]$WebViewSdkDirectory,
 [Parameter(Mandatory=$true)][string]$WebViewSdkArchive,
 [Parameter(Mandatory=$true)][string]$VCToolsDirectory,
 [Parameter(Mandatory=$true)][string]$WindowsSdkDirectory,
 [string]$WindowsSdkVersion='10.0.26100.0')
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$scratch=Join-Path $root ('dist\dotty-pdf-fixture-'+[Guid]::NewGuid().ToString('N'))
if((Get-FileHash -LiteralPath $WebViewSdkArchive -Algorithm SHA256).Hash -ne 'EF128016DD1E51C59178C827ED5B8AA3322C57AFA8675D930F8109505542AD74'){throw 'Pinned SDK mismatch'}
python (Join-Path $PSScriptRoot 'make-fixture.py') $scratch
if($LASTEXITCODE -ne 0){throw 'Fixture setup failed'}
$vc=$VCToolsDirectory;$sdk=$WindowsSdkDirectory;$ver=$WindowsSdkVersion;$wv=Join-Path $WebViewSdkDirectory 'build\native'
$env:PATH="$vc\bin\Hostx64\x64;"+$env:PATH
$env:INCLUDE="$vc\include;$sdk\Include\$ver\ucrt;$sdk\Include\$ver\shared;$sdk\Include\$ver\um;$sdk\Include\$ver\winrt;$sdk\Include\$ver\cppwinrt;$wv\include"
$env:LIB="$vc\lib\x64;$sdk\Lib\$ver\ucrt\x64;$sdk\Lib\$ver\um\x64"
& "$vc\bin\Hostx64\x64\cl.exe" /nologo /std:c++20 /EHsc /utf-8 /O1 /MD (Join-Path $PSScriptRoot 'pdf-fixture.cpp') "/Fo$scratch\pdf-fixture.obj" "/Fe$scratch\pdf-fixture.exe" /link windowsapp.lib ole32.lib runtimeobject.lib user32.lib shell32.lib advapi32.lib (Join-Path $wv 'x64\WebView2LoaderStatic.lib')
if($LASTEXITCODE -ne 0){throw 'Native PDF compile failed'}
$p=Start-Process -FilePath "$scratch\pdf-fixture.exe" -ArgumentList ('"'+$scratch+'"') -WindowStyle Hidden -RedirectStandardOutput "$scratch/native.stdout.log" -RedirectStandardError "$scratch/native.stderr.log" -Wait -PassThru
Get-Content "$scratch/native.stdout.log","$scratch/native.stderr.log"
if($p.ExitCode -ne 0){throw 'Native PDF fixture failed'}
Write-Output $scratch
