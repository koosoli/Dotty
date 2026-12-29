param([switch]$Execute,[Parameter(Mandatory=$true)][string]$Candidate,[Parameter(Mandatory=$true)][string]$SourceBinding)
$ErrorActionPreference='Stop';if(!$Execute){throw 'Use only after explicit approval of hidden source-layer runs and compiler slot'}
$env:BLOOD_JOBS='1';$env:PYTHONDONTWRITEBYTECODE='1';$root=(Resolve-Path -LiteralPath $Candidate).Path;$owner=(Resolve-Path -LiteralPath $PSScriptRoot).Path
$dist=Split-Path (Split-Path $owner -Parent) -Parent;if((Split-Path $root -Parent) -ne $dist -or [IO.Path]::GetFileName($root) -notmatch '^agent-idle241-[a-f0-9]{12}$' -or $root.Length -gt 110){throw 'Only short isolated candidate source directory allowed'}
$binding=Get-Content -LiteralPath $SourceBinding -Raw | ConvertFrom-Json;if($binding.route_enabled -ne $false -or $binding.visual_receipt_sha256){throw 'Expected disabled source binding'}
$assets=Join-Path $root 'preview-ui-assets';$listed=@($binding.exact_source.PSObject.Properties);$actual=@(Get-ChildItem -LiteralPath $assets -File -Recurse);if($listed.Count -ne 9 -or $actual.Count -ne 9){throw 'Closed asset directory mismatch'}
foreach($v in $listed){$f=Join-Path $assets ($v.Name.Replace('/','\'));if((Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash -ne $v.Value){throw 'Source asset digest mismatch'}}
$runtimeSha=if($binding.runtime_dll_sha256){$binding.runtime_dll_sha256}else{$binding.runtime100_dll_sha256};if((Get-FileHash -LiteralPath (Join-Path $root 'local-ui-script.h')).Hash -ne $binding.bootstrap_sha256 -or (Get-FileHash -LiteralPath (Join-Path $root 'runtime-core.dll')).Hash -ne $runtimeSha){throw 'Bootstrap/runtime mismatch'}
if($binding.local_source_sha256){python (Join-Path $PSScriptRoot 'verify-fixture-provenance.py') $root $SourceBinding;if($LASTEXITCODE){throw 'Exact isolated fixture source proof failed'}}
# Compile separately with build-native-oracle.ps1 -Execute; no compiler here.
$exe=Join-Path $root 'fixture-hidden-idle.exe';if(!(Test-Path -LiteralPath $exe -PathType Leaf)){throw 'Build exact reviewed synthetic fixture first'}
$captures=@();foreach($i in 1,2){
 $id='synthetic-idle-'+[guid]::NewGuid().ToString('N');$profile=Join-Path $root $id;if((Test-Path -LiteralPath $profile) -or $profile.Length -gt 150){throw 'Fresh short synthetic profile required'}
 $out=Join-Path $root ($id+'.stdout.log');$err=Join-Path $root ($id+'.stderr.log');$watch=[Diagnostics.Stopwatch]::StartNew();$proc=Start-Process -FilePath $exe -ArgumentList ('"'+$profile+'"') -WorkingDirectory $root -WindowStyle Hidden -RedirectStandardOutput $out -RedirectStandardError $err -PassThru
 if(!$proc.WaitForExit(180000)){if(!$proc.HasExited){$proc.Kill();$proc.WaitForExit()};throw 'STOP hidden source generation deadline; no visibility fallback'};$watch.Stop();Get-Content -LiteralPath $out,$err;"run=$i elapsed=$($watch.Elapsed.TotalSeconds) exit=$($proc.ExitCode)";if($proc.ExitCode -ne 0){throw 'STOP hidden source generation failed; no visibility fallback'}
 $capture=Join-Path $root ('idle-capture-'+$id);if(@(Get-ChildItem -LiteralPath $capture -File).Count -ne 129){throw 'STOP incomplete independent source layers'};$captures+=$capture
}
$out=Join-Path $root ('candidate-current-atlas-'+[guid]::NewGuid().ToString('N'));python (Join-Path $PSScriptRoot 'derive-current-atlas.py') $root $captures[0] $captures[1] (Join-Path $root 'runtime-core.dll') $SourceBinding $out --approved-source-generation;if($LASTEXITCODE){throw 'STOP independent source compositor proof failed; keep DComp'}
"Source-derived candidate only: $out. Live route remains disabled."
