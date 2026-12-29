# Local test-install helper. Do not run until all release/visual tests pass.
param(
 [Parameter(Mandatory=$true)][string]$PackageRoot,
 [Parameter(Mandatory=$true)][string]$ExpectedCurrent,
 [Parameter(Mandatory=$true)][string]$ExpectedNew,
 [string]$InstalledRoot=(Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) 'Programs\Dotty')
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $InstalledRoot).Path
$pkg=(Resolve-Path -LiteralPath $PackageRoot).Path
$exe=Join-Path $root 'Dotty.exe'
$resources=Join-Path $root 'resources'
$active=Join-Path $resources 'app'
$source=Join-Path $pkg 'resources\app'
$packageExe=Join-Path $pkg 'Dotty.exe'
$stamp=Get-Date -Format yyyyMMdd-HHmmssfff
$stage=Join-Path $resources "app-stage-$stamp"
$backup=Join-Path $resources "app-before-$ExpectedCurrent-$stamp"
$failed=Join-Path $resources "app-failed-$ExpectedNew-$stamp"
function Assert-Version([string]$directory,[string]$expected) {
 if((Get-Content (Join-Path $directory 'package.json') -Raw|ConvertFrom-Json).version -ne $expected){throw "Unexpected version: $directory"}
}
if($ExpectedCurrent -notmatch '^[a-zA-Z0-9.-]+$' -or $ExpectedNew -notmatch '^[a-zA-Z0-9.-]+$'){throw 'Invalid version argument'}
if((Resolve-Path -LiteralPath $resources).Path -ne $resources -or (Resolve-Path -LiteralPath $active).Path -ne $active -or (Resolve-Path -LiteralPath $source).Path -ne $source){throw 'Unexpected resource path'}
if($source -eq $active -or $pkg -eq $root){throw 'Package must be separate from installation'}
foreach($folder in @($resources,$active,$source)){if((Get-Item -LiteralPath $folder).Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Unexpected reparse point'}}
Assert-Version $active $ExpectedCurrent
Assert-Version $source $ExpectedNew
if((Get-FileHash -LiteralPath $exe).Hash -ne (Get-FileHash -LiteralPath $packageExe).Hash){throw 'Runtime mismatch; installer only updates the existing identical runtime'}
foreach($path in @($stage,$backup,$failed)){if(Test-Path -LiteralPath $path){throw 'Backup collision'}}
Copy-Item -LiteralPath $source -Destination $stage -Recurse
$srcFiles=Get-ChildItem -LiteralPath $source -File -Recurse
$dstFiles=Get-ChildItem -LiteralPath $stage -File -Recurse
if($srcFiles.Count -ne $dstFiles.Count){throw 'Stage file count'}
foreach($f in $srcFiles){
 $to=Join-Path $stage $f.FullName.Substring($source.Length+1)
 if((Get-FileHash -LiteralPath $f.FullName).Hash -ne (Get-FileHash -LiteralPath $to).Hash){throw 'Stage checksum'}
}
Add-Type -TypeDefinition 'using System; using System.Runtime.InteropServices; public class DottyForeground { [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow(); }'
function Stop-OnlyDotty {
 Get-Process -Name Dotty -ErrorAction SilentlyContinue|Where-Object {$_.Path -eq $exe -and $_.MainWindowHandle -ne 0}|ForEach-Object {$_.CloseMainWindow()|Out-Null}
 Start-Sleep -Milliseconds 700
 Get-Process -Name Dotty -ErrorAction SilentlyContinue|Where-Object {$_.Path -eq $exe}|Stop-Process -Force
 Get-Process -Name dotty-chord -ErrorAction SilentlyContinue|Where-Object {$_.Path -eq (Join-Path $active 'dotty-chord.exe')}|Stop-Process -Force
}
$before=[DottyForeground]::GetForegroundWindow()
Stop-OnlyDotty
Rename-Item -LiteralPath $active -NewName (Split-Path -Leaf $backup)
try{Rename-Item -LiteralPath $stage -NewName 'app'}catch{Rename-Item -LiteralPath $backup -NewName 'app';Start-Process -FilePath $exe;throw}
try {
 $p=Start-Process -FilePath $exe -PassThru
 $deadline=(Get-Date).AddSeconds(12)
 $healthy=$false
 do {
   Start-Sleep -Milliseconds 750
   $p.Refresh()
   $running=@(Get-CimInstance Win32_Process|Where-Object {$_.Name -eq 'Dotty.exe' -and $_.ExecutablePath -eq $exe -and $_.CommandLine -notmatch '--type='})
   $healthy=$running.Count -eq 1 -and $running[0].ProcessId -eq $p.Id -and !$p.HasExited -and $p.Responding
 } until($healthy -or $p.HasExited -or (Get-Date) -ge $deadline)
 Assert-Version $active $ExpectedNew
 if(!$healthy){throw ("Unexpected installed Dotty process: count="+$running.Count+" pid="+$p.Id+" exited="+$p.HasExited+" responding="+$p.Responding)}
 [pscustomobject]@{Version=$ExpectedNew;Pid=$p.Id;Responding=$p.Responding;ForegroundUnchanged=($before -eq [DottyForeground]::GetForegroundWindow());Rollback=$backup;ActiveDottyCount=$running.Count}|Format-List
} catch {
 Stop-OnlyDotty
 Rename-Item -LiteralPath $active -NewName (Split-Path -Leaf $failed)
 Rename-Item -LiteralPath $backup -NewName 'app'
 Start-Process -FilePath $exe
 throw
}
