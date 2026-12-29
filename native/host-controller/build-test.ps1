param([Parameter(Mandatory=$true)][string]$BloodToolchain,
      [Parameter(Mandatory=$true)][string]$VC,
      [Parameter(Mandatory=$true)][string]$WindowsKits,
      [Parameter(Mandatory=$true)][string]$WebView2Headers)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $PSScriptRoot).Path
if((Get-FileHash -LiteralPath (Join-Path $BloodToolchain 'blood-0.0.26-windows-x86_64.zip') -Algorithm SHA256).Hash -ne '99ce754484151e748bb0a02d67c5e2889c25ba56f1b1a805a28bc4d96d3f3cbb'){throw 'Blood archive mismatch'}
$env:BLOOD_JOBS='1';$blood=Join-Path $BloodToolchain 'release/bin/blood.exe'
if((& $blood --version) -notmatch '^blood 0\.0\.26\b'){throw 'Unpinned Blood'}
$null=New-Item -ItemType Directory -Force "$root\build"
Push-Location $root
try {
 python verify-frame-assets.py;if($LASTEXITCODE){throw 'Asset hashes'}
 Push-Location prototype
 try{
  foreach($verb in @('check','test','lint')){& $blood --db "$root\isolated-db" $verb;if($LASTEXITCODE){throw "Blood $verb"}}
  & $blood --db "$root\isolated-db" build dotty --emit cdylib --emit-header "$root\build\hit.h" -o "$root\build\host-core.dll"
  if($LASTEXITCODE){throw 'Native build'}
 }finally{Pop-Location}
 $v='10.0.26100.0'
 $env:INCLUDE="$VC\include;$WindowsKits\Include\$v\ucrt;$WindowsKits\Include\$v\shared;$WindowsKits\Include\$v\um;$WindowsKits\Include\$v\winrt;$WindowsKits\Include\$v\cppwinrt;$WebView2Headers"
 $env:LIB="$VC\lib\x64;$WindowsKits\Lib\$v\ucrt\x64;$WindowsKits\Lib\$v\um\x64"
 $env:PATH="$VC\bin\Hostx64\x64;"+$env:PATH
 & "$VC\bin\Hostx64\x64\cl.exe" /nologo /std:c++20 /EHsc /utf-8 /O1 /MD controller-test.cpp interaction.cpp layered_transport.cpp /Fo:build\ /Fe:build\controller-test.exe /link build\host-core.lib windowsapp.lib ole32.lib runtimeobject.lib user32.lib gdi32.lib shell32.lib advapi32.lib
 if($LASTEXITCODE){throw 'MSVC compile'}
 & .\build\controller-test.exe
 if($LASTEXITCODE){throw 'Hidden native host controller fixture'}
}finally{Pop-Location}
