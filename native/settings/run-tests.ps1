param([Parameter(Mandatory=$true)][string]$Blood,[Parameter(Mandatory=$true)][string]$BuildDirectory,[string]$AtomicAdapter="")
$ErrorActionPreference='Stop'
$env:BLOOD_JOBS='1'
$Blood=(Resolve-Path -LiteralPath $Blood).Path
if(Test-Path -LiteralPath $BuildDirectory){throw 'Choose fresh ignored build directory'}
$BuildDirectory=[IO.Path]::GetFullPath($BuildDirectory)
New-Item -ItemType Directory -Path "$BuildDirectory/prototype","$BuildDirectory/reference" | Out-Null
foreach($f in @('prototype/main.blood','prototype/package.blood','reference/preferences-reference.cjs','reference/policy.cjs','reference/shortcuts.cjs','settings-frame.cjs','test_settings.cjs','test_settings_blood.py','test_settings_persistence.py')){Copy-Item -LiteralPath "$PSScriptRoot/$f" -Destination "$BuildDirectory/$f"}
function Assert-Exit {if($LASTEXITCODE -ne 0){throw "Native tool failed: $LASTEXITCODE"}}
Push-Location $BuildDirectory
try{
 node test_settings.cjs; Assert-Exit
 Push-Location prototype
 try{
  & $Blood --db "$BuildDirectory/db" check; Assert-Exit
  & $Blood --db "$BuildDirectory/db" test --engine native; Assert-Exit
  & $Blood --db "$BuildDirectory/db" lint; Assert-Exit
  & $Blood --db "$BuildDirectory/db" build --release --emit cdylib --emit-header "$BuildDirectory/settingsprobe.h" -o "$BuildDirectory/settingsprobe.dll"; Assert-Exit
 }finally{Pop-Location}
 python test_settings_blood.py; Assert-Exit
 if($AtomicAdapter){python test_settings_persistence.py $AtomicAdapter; Assert-Exit}
}finally{Pop-Location}
