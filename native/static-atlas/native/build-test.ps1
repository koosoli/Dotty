param(
 [Parameter(Mandatory=$true)][string]$Toolchain,
 [string]$References=''
)
$ErrorActionPreference='Stop'
$root=$PSScriptRoot
$archive=Join-Path $Toolchain 'blood-0.0.26-windows-x86_64.zip'
if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne '99ce754484151e748bb0a02d67c5e2889c25ba56f1b1a805a28bc4d96d3f3cbb') { throw 'Blood archive checksum mismatch' }
$blood=Join-Path $Toolchain 'release/bin/blood.exe'
if ((& $blood --version) -notmatch '^blood 0\.0\.26\b') { throw 'Unexpected Blood compiler' }
$env:BLOOD_JOBS='1'
$db=Join-Path $root 'isolated-db'
Push-Location $root
try {
 $null=New-Item -ItemType Directory -Force build,prototype
 python generate_grid.py
 if($LASTEXITCODE){throw 'source generator'}
 Push-Location prototype
 try {
  foreach($verb in @('check','test','lint')) {
   & $blood --db $db $verb
   if($LASTEXITCODE){throw "Blood $verb"}
  }
  & $blood --db $db build dotty --emit cdylib --emit-header "$root\build\avatar.h" -o "$root\build\avatar.dll"
  if($LASTEXITCODE){throw 'native Windows DLL'}
 } finally {Pop-Location}
 clang-cl /nologo /std:c++20 /EHsc /utf-8 /O2 /MD /W4 /WX /c layered_transport.cpp collapsed_host.cpp collapsed_test.cpp /Fo:build\
 if($LASTEXITCODE){throw 'compile host'}
 clang-cl /nologo /MD build\layered_transport.obj build\collapsed_host.obj build\collapsed_test.obj build\avatar.lib /Fe:build\collapsed_test.exe /link user32.lib gdi32.lib
 if($LASTEXITCODE){throw 'link host'}
 & .\build\collapsed_test.exe
 if($LASTEXITCODE){throw 'memory-only test'}
 if($References) {
  python compare_native.py $References
  if($LASTEXITCODE){throw 'reference test'}
 }
} finally {Pop-Location}
