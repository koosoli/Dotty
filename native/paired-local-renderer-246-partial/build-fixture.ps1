param([Parameter(Mandatory=$true)][string]$Base,[Parameter(Mandatory=$true)][string]$BuildDirectory,[switch]$Execute)
$ErrorActionPreference='Stop';if(!$Execute){throw 'Explicit compiler slot required'};$env:BLOOD_JOBS='1'
$BuildDirectory=[IO.Path]::GetFullPath($BuildDirectory);if((Split-Path $BuildDirectory -Leaf) -notlike 'agent-docs-bench246-build*' -or (Test-Path -LiteralPath $BuildDirectory)){throw 'Fresh isolated build required'}
$hash=(Get-FileHash "$Base\runtime-core.dll").Hash;if($hash-ne 'B0D8786265CCCB4A3DE77A8FA993B93215F5E4590BE443D7021C3C29A4A07797'){throw 'wrong runtime'}
New-Item -ItemType Directory -Path $BuildDirectory|Out-Null
Get-ChildItem -LiteralPath $Base -File|Where-Object {$_.Extension -in @('.hpp','.h','.cpp') -or $_.Name -in @('runtime-core.dll','runtime-core.lib')}|ForEach-Object {Copy-Item -LiteralPath $_.FullName -Destination $BuildDirectory}
Copy-Item "$PSScriptRoot\local-preview-port.hpp","$PSScriptRoot\native-bench246.cpp" $BuildDirectory -Force
$vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207';$sdk='C:\Program Files (x86)\Windows Kits\10';$ver='10.0.26100.0';$wv='C:\Users\mail\OneDrive\Documents\Dotty\toolchain\wv2\build\native';$env:PATH="$vc\bin\Hostx64\x64;"+$env:PATH;$env:INCLUDE="$vc\include;$sdk\Include\$ver\ucrt;$sdk\Include\$ver\shared;$sdk\Include\$ver\um;$sdk\Include\$ver\winrt;$sdk\Include\$ver\cppwinrt;$wv\include";$env:LIB="$vc\lib\x64;$sdk\Lib\$ver\ucrt\x64;$sdk\Lib\$ver\um\x64"
Push-Location $BuildDirectory
try{& "$vc\bin\Hostx64\x64\cl.exe" /nologo /std:c++20 /EHsc /utf-8 /O1 /MD native-bench246.cpp /Fonative-bench246.obj /Fenative-bench246.exe /link windowsapp.lib ole32.lib runtimeobject.lib user32.lib shell32.lib advapi32.lib gdi32.lib bcrypt.lib dcomp.lib runtime-core.lib kernel32.lib ntdll.lib crypt32.lib windowscodecs.lib "$wv\x64\WebView2LoaderStatic.lib";if($LASTEXITCODE){throw 'compile failed'}}finally{Pop-Location}
