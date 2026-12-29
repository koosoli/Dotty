param([Parameter(Mandatory=$true)][string]$ElectronArchive,[Parameter(Mandatory=$true)][string]$BloodToolchain)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $PSScriptRoot).Path
if((Split-Path $root -Leaf) -ne 'agent-native-dynamic-exact'){throw 'Use fresh ignored agent-native-dynamic-exact directory'}
if((Get-FileHash -LiteralPath $ElectronArchive -Algorithm SHA256).Hash -ne '995589212D0DACEB6E37E828DCC565765C343ABA9BF2B7ACBC4F912C8B1BE3B3'){throw 'Electron archive mismatch'}
if((Get-FileHash -LiteralPath (Join-Path $BloodToolchain 'blood-0.0.26-windows-x86_64.zip') -Algorithm SHA256).Hash -ne '99ce754484151e748bb0a02d67c5e2889c25ba56f1b1a805a28bc4d96d3f3cbb'){throw 'Blood archive mismatch'}
$runtime=Join-Path $root 'runtime'
if(Test-Path -LiteralPath $runtime){throw 'Use fresh runtime path'}
$null=New-Item -ItemType Directory -Force $runtime,"$root\captures-c","$root\captures-d","$root\build","$root\layers","$root\reference"
Expand-Archive -LiteralPath $ElectronArchive -DestinationPath $runtime
foreach($pass in @('c','d')){
 $arg='"'+$root+'\fixture\source-tiles.cjs"'
 if($pass -eq 'd'){$arg+=' --second'}
 $p=Start-Process -FilePath "$runtime\electron.exe" -ArgumentList $arg -WorkingDirectory $root -WindowStyle Hidden -RedirectStandardOutput "$root\$pass.stdout.log" -RedirectStandardError "$root\$pass.stderr.log" -PassThru
 if(!$p.WaitForExit(90000)){Stop-Process -Id $p.Id;throw 'Hidden fixture timeout'}
 $p.Refresh();if($p.ExitCode -ne 0 -or (Get-Content -Raw "$root\$pass.stdout.log") -notmatch 'PASS 24 source-derived dynamic fixtures'){throw 'Hidden fixture failed'}
}
$resolved=(Resolve-Path -LiteralPath $runtime).Path
if($resolved -ne (Join-Path $root 'runtime') -or (Split-Path $resolved -Parent) -ne $root -or ((Get-Item -LiteralPath $resolved).Attributes -band [IO.FileAttributes]::ReparsePoint) -or !(Test-Path -LiteralPath "$resolved\electron.exe")){throw 'Unsafe runtime cleanup'}
Remove-Item -LiteralPath $resolved -Recurse -Force
Push-Location $root
try {
 python compare-runs.py
 python prepare.py
 if($LASTEXITCODE){throw 'Prepare'}
 python prepare-second.py
 if($LASTEXITCODE -or (Get-FileHash prototype\main.blood).Hash -ne (Get-FileHash second-data\phase-generated.blood).Hash){throw 'Source phase key mismatch'}
 $env:BLOOD_JOBS='1';$blood=Join-Path $BloodToolchain 'release/bin/blood.exe'
 if((& $blood --version) -notmatch '^blood 0\.0\.26\b'){throw 'Unpinned Blood'}
 Push-Location prototype
 try {
  foreach($verb in @('check','test','lint')){& $blood --db "$root\isolated-db" $verb;if($LASTEXITCODE){throw "Blood $verb"}}
  & $blood --db "$root\isolated-db" build dotty --emit cdylib --emit-header "$root\build\compositor.h" -o "$root\build\compositor.dll"
  if($LASTEXITCODE){throw 'Native build'}
 } finally{Pop-Location}
 clang-cl /nologo /std:c++20 /EHsc /utf-8 /O2 /MD /W4 /WX /c layered_transport.cpp native_test.cpp /Fo:build\
 if($LASTEXITCODE){throw 'C++ compile'}
 clang-cl /nologo /MD build\layered_transport.obj build\native_test.obj build\compositor.lib /Fe:build\native_test.exe /link user32.lib gdi32.lib
 if($LASTEXITCODE){throw 'Link'}
 & .\build\native_test.exe
 if($LASTEXITCODE){throw 'Native parity first run'}
 Push-Location second-data
 try{& ..\build\native_test.exe;if($LASTEXITCODE){throw 'Native parity second run'}}finally{Pop-Location}
} finally{Pop-Location}
