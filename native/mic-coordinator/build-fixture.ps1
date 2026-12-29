param([Parameter(Mandatory=$true)][string]$NativeRoot,
      [Parameter(Mandatory=$true)][string]$RuntimeDirectory,
      [Parameter(Mandatory=$true)][string]$RuntimeDllSha256,
      [Parameter(Mandatory=$true)][string]$RuntimeLibSha256,
      [Parameter(Mandatory=$true)][string]$WebViewSdkArchive)
$ErrorActionPreference='Stop';$root=$PSScriptRoot
$RuntimeDirectory=(Resolve-Path -LiteralPath $RuntimeDirectory).Path;$dll=Join-Path $RuntimeDirectory 'runtime-core.dll';$lib=Join-Path $RuntimeDirectory 'runtime-core.lib'
if((Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash -ne $RuntimeDllSha256 -or (Get-FileHash -LiteralPath $lib -Algorithm SHA256).Hash -ne $RuntimeLibSha256){throw 'runtime digest mismatch'}
$WebViewSdkArchive=(Resolve-Path -LiteralPath $WebViewSdkArchive).Path
if((Get-FileHash -LiteralPath $WebViewSdkArchive -Algorithm SHA256).Hash -ne 'EF128016DD1E51C59178C827ED5B8AA3322C57AFA8675D930F8109505542AD74'){throw 'WebView SDK digest mismatch'}
$wv=Join-Path $root 'wv2-sdk';if(Test-Path -LiteralPath $wv){throw 'fresh isolated scratch required'};Expand-Archive -LiteralPath $WebViewSdkArchive -DestinationPath $wv
$include=Join-Path $wv 'build/native/include';if(!(Test-Path -LiteralPath (Join-Path $include 'WebView2.h'))){throw 'SDK header missing'}
# Local x64 Developer PowerShell, installed Windows SDK incl WRL, clang-cl.
$env:INCLUDE="$include;$env:INCLUDE"
Copy-Item -LiteralPath $dll -Destination "$root/runtime-core.dll";node "$root/settings-fixtures.cjs" $NativeRoot "$root/settings.bin";if($LASTEXITCODE){throw 'settings fixture failed'}
Push-Location $root
try {
 & clang-cl.exe /nologo /W4 /WX /MD /TC /c adapters/fake_recognizer.c
 if($LASTEXITCODE){throw 'fake adapter compile failed'}
 & cl.exe /nologo /std:c++20 /EHsc /utf-8 /W4 /WX /O1 /MD /c adapters/sapi_recognizer.cpp webview_permission.cpp
 if($LASTEXITCODE){throw 'real adapter object-only compile failed'}
 # NEVER link actual recognizer or WebView permission objects into fixture.
 & cl.exe /nologo /std:c++20 /EHsc /utf-8 /W4 /WX /O1 /MD fixture.cpp fake_recognizer.obj $lib /Fe:fixture.exe
 if($LASTEXITCODE){throw 'fixture build failed'}
 python fixture-test.py;if($LASTEXITCODE){throw 'synthetic fixture failed'}
} finally {Pop-Location}
