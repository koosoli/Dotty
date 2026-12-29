param(
 [Parameter(Mandatory=$true)][string]$AtlasRoot,
 [Parameter(Mandatory=$true)][string]$GeneratedBridgeDirectory,
 [Parameter(Mandatory=$true)][string]$WebViewSdkDirectory,
 [Parameter(Mandatory=$true)][string]$WebViewSdkArchive,
 [Parameter(Mandatory=$true)][string]$VCToolsDirectory,
 [Parameter(Mandatory=$true)][string]$WindowsSdkDirectory,
 [string]$WindowsSdkVersion='10.0.26100.0'
)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$dist=Join-Path $root 'dist'
$scratch=Join-Path $dist ('dotty-idle-bench-'+[Guid]::NewGuid().ToString('N'))
if((Get-FileHash -LiteralPath $WebViewSdkArchive -Algorithm SHA256).Hash -ne 'EF128016DD1E51C59178C827ED5B8AA3322C57AFA8675D930F8109505542AD74'){throw 'WebView SDK archive mismatch'}
$build=Join-Path $AtlasRoot 'native\build'
$wv=Join-Path $WebViewSdkDirectory 'build\native'
$vc=$VCToolsDirectory;$sdk=$WindowsSdkDirectory;$ver=$WindowsSdkVersion
[void](New-Item -ItemType Directory -Path $scratch)
$env:PATH="$vc\bin\Hostx64\x64;"+$env:PATH
$env:INCLUDE="$vc\include;$sdk\Include\$ver\ucrt;$sdk\Include\$ver\shared;$sdk\Include\$ver\um;$sdk\Include\$ver\winrt;$sdk\Include\$ver\cppwinrt;$wv\include"
$env:LIB="$vc\lib\x64;$sdk\Lib\$ver\ucrt\x64;$sdk\Lib\$ver\um\x64"
& "$vc\bin\Hostx64\x64\cl.exe" /nologo /std:c++20 /EHsc /utf-8 /O1 /MD "/I$GeneratedBridgeDirectory" "/I$build" (Join-Path $PSScriptRoot 'idle.cpp') "$build\atlas_host.obj" "$build\layered_transport.obj" "$build\avatar.lib" "/Fo$scratch\idle.obj" "/Fe$scratch\idle.exe" /link windowsapp.lib ole32.lib runtimeobject.lib user32.lib shell32.lib advapi32.lib gdi32.lib (Join-Path $wv 'x64\WebView2LoaderStatic.lib')
if($LASTEXITCODE -ne 0){throw 'Native idle compile failed'}
Copy-Item -LiteralPath "$build\avatar.dll" -Destination $scratch
Copy-Item -LiteralPath "$PSScriptRoot\electron-idle.cjs" -Destination $scratch
Copy-Item -LiteralPath "$root\native\static-atlas\fixture\preload.cjs" -Destination $scratch
Copy-Item -LiteralPath "$root\native\static-atlas\app" -Destination $scratch -Recurse
$case=Get-Content -LiteralPath "$AtlasRoot\atlas\cases.txt"|Where-Object {$_ -match '^bunny-lilac-75-hidden 0 0 75 1 [0-9a-f]{64}$'}
if(@($case).Count -ne 1){throw 'Missing unique benchmark static source case'}
$key=($case -split ' ')[-1]
$layer=Join-Path $AtlasRoot "atlas\$key.rgba"
if((Get-FileHash -LiteralPath $layer -Algorithm SHA256).Hash.ToLowerInvariant() -ne $key){throw 'Atlas layer hash mismatch'}
Copy-Item -LiteralPath $layer -Destination "$scratch\base.rgba"
Copy-Item -LiteralPath "$AtlasRoot\reference\bunny-lilac-75-hidden.rgba" -Destination "$scratch\reference.rgba"
Write-Output $scratch
