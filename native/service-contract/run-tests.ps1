param([Parameter(Mandatory=$true)][string]$AtomicAdapter,[Parameter(Mandatory=$true)][string]$SettingsAdapter,[Parameter(Mandatory=$true)][string]$SettingsSource,[Parameter(Mandatory=$true)][string]$BuildDirectory)
$ErrorActionPreference='Stop'
$env:BLOOD_JOBS='1'
$AtomicAdapter=(Resolve-Path -LiteralPath $AtomicAdapter).Path
$SettingsAdapter=(Resolve-Path -LiteralPath $SettingsAdapter).Path
$SettingsSource=(Resolve-Path -LiteralPath $SettingsSource).Path
if(Test-Path -LiteralPath $BuildDirectory){throw 'Choose fresh ignored build directory'}
$BuildDirectory=[IO.Path]::GetFullPath($BuildDirectory)
New-Item -ItemType Directory -Path "$BuildDirectory" | Out-Null
foreach($f in @('service_contract.py','settings-bridge.cjs','test_service_contract.py')){Copy-Item -LiteralPath "$PSScriptRoot/$f" -Destination "$BuildDirectory/$f"}
python "$BuildDirectory/test_service_contract.py" $AtomicAdapter $SettingsAdapter $SettingsSource
if($LASTEXITCODE -ne 0){throw "Synthetic test failed: $LASTEXITCODE"}
