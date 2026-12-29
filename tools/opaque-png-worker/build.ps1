# Rebuild the isolated Stdio-only opaque PNG worker from pinned source.
# Usage: powershell -File build.ps1 -OfficialCheckout PATH -CompilerArchive ZIP -BuildDirectory NEW_DIR
# No network or app installation; prints a candidate artifact path + hash for review.
param(
 [Parameter(Mandatory=$true)][string]$OfficialCheckout,
 [Parameter(Mandatory=$true)][string]$CompilerArchive,
 [Parameter(Mandatory=$true)][string]$BuildDirectory
)
$ErrorActionPreference='Stop'
$lock=Get-Content (Join-Path $PSScriptRoot 'source-lock.json') -Raw|ConvertFrom-Json
$repo=(Resolve-Path -LiteralPath $OfficialCheckout).Path
$zip=(Resolve-Path -LiteralPath $CompilerArchive).Path
if((Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash -ne $lock.compiler.archiveSha256){throw 'Pinned compiler archive hash differs'}
foreach($entry in $lock.sources.PSObject.Properties){
 if((Get-FileHash -LiteralPath (Join-Path $PSScriptRoot $entry.Name) -Algorithm SHA256).Hash -ne $entry.Value){throw "Worker source hash differs: $($entry.Name)"}
}
$commit= & git -C $repo rev-parse "$($lock.upstream.commit)^{commit}"
if($LASTEXITCODE -ne 0 -or $commit -ne $lock.upstream.commit){throw 'Pinned Blood commit not found in supplied official checkout'}
foreach($entry in $lock.upstream.packageTrees.PSObject.Properties){
 $tree= & git -C $repo rev-parse "$($lock.upstream.commit):$($entry.Name)"
 if($LASTEXITCODE -ne 0 -or $tree -ne $entry.Value){throw "Pinned dependency tree differs: $($entry.Name)"}
}
if(Test-Path -LiteralPath $BuildDirectory){throw 'BuildDirectory must be new; nothing will be overwritten'}
$build=(New-Item -ItemType Directory -Path $BuildDirectory).FullName
# Both archives are pinned by content above, and the dependency tree is Git-archived
# from the immutable commit rather than copying the mutable checkout.
Expand-Archive -LiteralPath $zip -DestinationPath (Join-Path $build 'compiler')
$tool=Join-Path $build 'compiler/bin/blood.exe'
if((Get-FileHash -LiteralPath $tool -Algorithm SHA256).Hash -ne $lock.compiler.exeSha256){throw 'Compiler executable hash differs'}
if((& $tool --version) -notmatch '^blood 0\.0\.26\b'){throw 'Compiler version differs'}
$archive=Join-Path $build 'pinned-deps.zip'
& git -C $repo archive --format=zip "--output=$archive" $lock.upstream.commit pkg/image pkg/verify
if($LASTEXITCODE -ne 0){throw 'Pinned dependency archive failed'}
Expand-Archive -LiteralPath $archive -DestinationPath (Join-Path $build 'upstream')
New-Item -ItemType Directory -Path (Join-Path $build 'deps')|Out-Null
Copy-Item -LiteralPath (Join-Path $build 'upstream/pkg/image') -Destination (Join-Path $build 'deps/image') -Recurse
Copy-Item -LiteralPath (Join-Path $build 'upstream/pkg/verify') -Destination (Join-Path $build 'deps/verify') -Recurse
New-Item -ItemType Directory -Path (Join-Path $build 'worker')|Out-Null
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'main.blood'),(Join-Path $PSScriptRoot 'package.blood') -Destination (Join-Path $build 'worker')
[IO.File]::WriteAllText((Join-Path $build 'workspace.blood'),'Workspace { members: ["worker", "deps/image", "deps/verify"] }',[Text.UTF8Encoding]::new($false))
$env:BLOOD_JOBS='1'
$db=Join-Path $build 'worker-db'
$out=Join-Path $build 'dotty-opaque-worker.exe'
Push-Location $build
try{
 & $tool --db $db check opaqueworker
 if($LASTEXITCODE -ne 0){throw 'Blood worker check failed'}
 & $tool --db $db lint opaqueworker
 if($LASTEXITCODE -ne 0){throw 'Blood worker lint failed'}
 & $tool --db $db build opaqueworker.main -o $out
 if($LASTEXITCODE -ne 0){throw 'Blood worker build failed'}
}finally{Pop-Location}
$hash=(Get-FileHash -LiteralPath $out -Algorithm SHA256).Hash.ToLowerInvariant()
[pscustomobject]@{Artifact=$out;Bytes=(Get-Item -LiteralPath $out).Length;SHA256=$hash;ExactlyMatchesTestedArtifact=$hash -eq $lock.testedArtifact.sha256}|Format-List
# Native PE linker timestamps may differ. Never rewrite the runtime allow-hash
# or replace the packaged worker automatically; review/test the freshly built
# artifact before updating the testedArtifact lock and the host wrapper.
