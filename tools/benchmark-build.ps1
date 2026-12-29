# Local, non-interactive compile benchmark. No UI, no install and no network.
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$blood=Join-Path $root 'toolchain/blood-0.0.26/release/bin/blood.exe'
if ((& $blood --version) -notmatch '^blood 0\.0\.26\b') { throw 'Expected Blood 0.0.26' }
$env:BLOOD_JOBS='2'
$run=Join-Path $root ('toolchain/benchmark-'+(Get-Date -Format yyyyMMdd-HHmmssfff))
New-Item -ItemType Directory -Path $run | Out-Null
$db=Join-Path $run 'db'; $output=Join-Path $run 'benchmark.wasm'
$results=@()
Push-Location (Join-Path $root 'prototype')
try {
 foreach($mode in @('cold_database','warm_database')) {
  foreach($verb in @('check','test','lint','build')) {
   $argsList=@('--db',$db,$verb)
   if($verb -eq 'build') {$argsList+=@('dotty','--target','wasm32-unknown-unknown','--emit','cdylib','-o',$output)}
   $timer=[Diagnostics.Stopwatch]::StartNew(); $log= & $blood @argsList 2>&1; $timer.Stop()
   if($LASTEXITCODE -ne 0){ throw ($log -join "`n") }
   $results+= [pscustomobject]@{mode=$mode;step=$verb;seconds=[Math]::Round($timer.Elapsed.TotalSeconds,3);output=($log -join ' ')}
  }
 }
} finally {Pop-Location}
[pscustomobject]@{compiler=(& $blood --version);jobs=2;wasm_bytes=(Get-Item -LiteralPath $output).Length;results=$results}|ConvertTo-Json -Depth 4
