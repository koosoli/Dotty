param([Parameter(Mandatory=$true)][string]$ElectronArchive,
      [Parameter(Mandatory=$true)][string]$BloodToolchain)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $PSScriptRoot).Path
if((Split-Path $root -Leaf) -ne 'agent-native-atlas'){throw 'Extract into a unique ignored agent-native-atlas directory.'}
if((Get-FileHash -LiteralPath $ElectronArchive -Algorithm SHA256).Hash -ne '995589212D0DACEB6E37E828DCC565765C343ABA9BF2B7ACBC4F912C8B1BE3B3'){throw 'Pinned Electron archive checksum mismatch'}
$runtime=Join-Path $root 'runtime'
if(Test-Path -LiteralPath $runtime){throw 'Use fresh scratch; existing runtime not touched'}
$null=New-Item -ItemType Directory -Path $runtime
$null=New-Item -ItemType Directory -Path "$root\captures" -Force
Expand-Archive -LiteralPath $ElectronArchive -DestinationPath $runtime
$proc=Start-Process -FilePath "$runtime\electron.exe" -ArgumentList ('"'+$root+'\fixture\main.cjs"') -WorkingDirectory $root -WindowStyle Hidden -RedirectStandardOutput "$root\atlas.stdout.log" -RedirectStandardError "$root\atlas.stderr.log" -PassThru
if(!$proc.WaitForExit(60000)){Stop-Process -Id $proc.Id;throw 'Fixture timed out'}
$proc.Refresh()
if($proc.ExitCode -ne 0){throw 'Hidden source generator failed'}
Get-Content "$root\atlas.stdout.log"
if((Get-Content -Raw "$root\atlas.stdout.log") -notmatch 'PASS 27 source-derived static paired captures'){throw 'Missing success marker'}
# Remove only this script's newly-created verified extraction -- never source/project/profile.
$resolved=(Resolve-Path -LiteralPath $runtime).Path
if($resolved -ne (Join-Path $root 'runtime') -or (Split-Path $resolved -Parent) -ne $root -or ((Get-Item -LiteralPath $resolved).Attributes -band [IO.FileAttributes]::ReparsePoint) -or !(Test-Path -LiteralPath "$resolved\electron.exe")){throw 'Unsafe runtime cleanup path'}
Remove-Item -LiteralPath $resolved -Recurse -Force
Push-Location $root
try {
 python generate_atlas.py
 if($LASTEXITCODE){throw 'atlas generator'}
 Push-Location native
 try {
  & .\build-test.ps1 -Toolchain $BloodToolchain
  if($LASTEXITCODE){throw 'Blood compile/test'}
  clang-cl /nologo /std:c++20 /EHsc /utf-8 /O2 /MD /W4 /WX /c atlas_host.cpp atlas_test.cpp /Fo:build\
  if($LASTEXITCODE){throw 'atlas compile'}
  clang-cl /nologo /MD build\atlas_host.obj build\atlas_test.obj build\layered_transport.obj build\avatar.lib /Fe:build\atlas_test.exe /link user32.lib gdi32.lib
  if($LASTEXITCODE){throw 'atlas link'}
  & .\build\atlas_test.exe | Tee-Object "$root\atlas-test.log"
  if($LASTEXITCODE){throw 'whole-frame parity'}
 } finally{Pop-Location}
} finally{Pop-Location}
