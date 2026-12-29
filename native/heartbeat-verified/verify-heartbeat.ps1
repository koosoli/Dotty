$ErrorActionPreference='Stop'
$root=$PSScriptRoot;$vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207';$sdk='C:\Program Files (x86)\Windows Kits\10';$ver='10.0.26100.0';$cl="$vc\bin\Hostx64\x64\cl.exe"
$env:PATH="$vc\bin\Hostx64\x64;"+$env:PATH;$env:INCLUDE="$vc\include;$sdk\Include\$ver\ucrt;$sdk\Include\$ver\shared;$sdk\Include\$ver\um";$env:LIB="$vc\lib\x64;$sdk\Lib\$ver\ucrt\x64;$sdk\Lib\$ver\um\x64"
Push-Location -LiteralPath $root
try {
 & $cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD /W4 /WX heartbeat-fixture.cpp /Feheartbeat-fixture.exe /link advapi32.lib kernel32.lib
 if($LASTEXITCODE){throw 'heartbeat fixture compilation failed'}
 $p=Start-Process -FilePath "$root\heartbeat-fixture.exe" -WindowStyle Hidden -PassThru -Wait -RedirectStandardOutput "$root\heartbeat-output.txt" -RedirectStandardError "$root\heartbeat-error.txt"
 Get-Content -LiteralPath "$root\heartbeat-output.txt","$root\heartbeat-error.txt"
 if($p.ExitCode){throw "heartbeat fixture exit=$($p.ExitCode)"}
 Get-FileHash -LiteralPath "$root\redacted-heartbeat.hpp","$root\heartbeat-status.hpp","$root\heartbeat-fixture.cpp","$root\heartbeat-fixture.exe" -Algorithm SHA256
} finally {Pop-Location}