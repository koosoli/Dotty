param([switch]$Execute,[Parameter(Mandatory=$true)][string]$Candidate,[Parameter(Mandatory=$true)][string]$SourceBinding)
$ErrorActionPreference='Stop';if(!$Execute){throw 'Use only after explicit hidden resource run approval'}
$dir=(Resolve-Path -LiteralPath $Candidate).Path;$owner=(Resolve-Path -LiteralPath $PSScriptRoot).Path;$dist=Split-Path $owner -Parent
if((Split-Path $dir -Parent) -ne $dist -or [IO.Path]::GetFileName($dir) -notmatch '^agent-own241-[a-f0-9]{12}$' -or $dir.Length -gt 110){throw 'Only short isolated hidden resource fixture permitted'}
python (Join-Path $owner 'verify-resource-provenance.py') $dir $SourceBinding;if($LASTEXITCODE){throw 'Exact source provenance failed'}
$exe=Join-Path $dir 'fixture-hidden-resource.exe';if(!(Test-Path -LiteralPath $exe -PathType Leaf)){throw 'Build approved candidate first'}
$id='synthetic-own-'+[guid]::NewGuid().ToString('N');$profile=Join-Path $dir $id;if((Test-Path -LiteralPath $profile) -or $profile.Length -gt 150){throw 'Fresh short synthetic profile required'}
$out=Join-Path $dir ($id+'.stdout.log');$err=Join-Path $dir ($id+'.stderr.log');$w=[Diagnostics.Stopwatch]::StartNew();$p=Start-Process -FilePath $exe -ArgumentList ('"'+$profile+'"') -WorkingDirectory $dir -WindowStyle Hidden -RedirectStandardOutput $out -RedirectStandardError $err -PassThru
if(!$p.WaitForExit(120000)){if(!$p.HasExited){$p.Kill();$p.WaitForExit()};throw 'STOP hidden resource test deadline; no visibility fallback'};$w.Stop();Get-Content -LiteralPath $out,$err;"elapsed=$($w.Elapsed.TotalSeconds) exit=$($p.ExitCode)";if($p.ExitCode -ne 0){throw 'STOP hidden resource proof failed; no visibility fallback'}
