param([Parameter(Mandatory=$true)][string]$Repo,[Parameter(Mandatory=$true)][string]$Toolchain)
$ErrorActionPreference='Stop';$env:BLOOD_JOBS='1';$Repo=(Resolve-Path -LiteralPath $Repo).Path;$Toolchain=(Resolve-Path -LiteralPath $Toolchain).Path
$archive=Join-Path $Toolchain 'blood-0.0.26-windows-x86_64.zip';if((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne '99ce754484151e748bb0a02d67c5e2889c25ba56f1b1a805a28bc4d96d3f3cbb'){throw 'Pinned Blood compiler archive mismatch'}
$blood=Join-Path $Toolchain 'release/bin/blood.exe';if((& $blood --version) -notmatch '^blood 0\.0\.26\b'){throw 'Unexpected Blood compiler'}
$build=Join-Path $Repo ('dist\agent-film-model-blood-build-'+[Guid]::NewGuid().ToString('N'));$pkg=Join-Path $build 'prototype';New-Item -ItemType Directory -Path $pkg|Out-Null;$db=Join-Path $build 'db';$visual=Join-Path $Repo 'native/visual-model/prototype/visual-model.blood';$film=Join-Path $Repo 'app/film.js'
if((Get-FileHash -LiteralPath $visual).Hash -ne 'E77FC1D894664966E3A3CB63C59F0F3BAB6279315F32099AE3276E06F30A7229' -or (Get-FileHash -LiteralPath $film).Hash -ne 'D0B6F520BB1F9D76D2F99F026E44EFF7C9879CE60D1A9270D533A0E75AB683AC'){throw 'Unreviewed source drift'}
[IO.File]::WriteAllText((Join-Path $pkg 'visual-model.blood'),[IO.File]::ReadAllText($visual)+"`n"+[IO.File]::ReadAllText((Join-Path $PSScriptRoot 'film-model.fragment.blood')));foreach($f in @('entry.blood','package.blood')){Copy-Item -LiteralPath (Join-Path $PSScriptRoot $f) -Destination $pkg}
& node (Join-Path $PSScriptRoot 'film-oracle.cjs') $film "$build\oracle.json";if($LASTEXITCODE){throw 'Film source oracle failed'}
$watch=[Diagnostics.Stopwatch]::StartNew();Push-Location $pkg
try{foreach($verb in 'check','test','lint'){& $blood --db $db $verb;if($LASTEXITCODE){throw "Blood $verb failed"}};& $blood --db $db build film_model_probe --emit cdylib --emit-header "$build\film-model.h" --offline -o "$build\film-model.dll";if($LASTEXITCODE){throw 'Blood native build failed'}}finally{Pop-Location}
$watch.Stop();Write-Output "Pinned single-job check/test/lint/build elapsed $($watch.Elapsed.TotalSeconds) seconds";Get-Item -LiteralPath "$build\film-model.dll" | Select-Object Name,Length
& python (Join-Path $PSScriptRoot 'verify-film.py') "$build\film-model.dll" "$build\oracle.json" $film;if($LASTEXITCODE){throw 'Film differential failed'};Write-Output $build
