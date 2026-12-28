param([int]$ProcessId,[int]$Seconds=12)
$ErrorActionPreference='Stop'
$p=Get-Process -Id $ProcessId
if($p.ProcessName -ne 'DottyBlood'){throw 'Expected DottyBlood'}

$ids=@($p.Id)
foreach($i in 1..4){$next=@();foreach($id in $ids){$next+=@(Get-CimInstance Win32_Process -Filter "ParentProcessId = $id AND Name = 'msedgewebview2.exe'" -Property ProcessId|ForEach-Object {$_.ProcessId})};$ids=@(($ids+$next)|Sort-Object -Unique)}
$cpu=@{}
foreach($proc in Get-Process -Id $ids -ErrorAction SilentlyContinue){$cpu[$proc.Id]=$proc.CPU}
$timer=[Diagnostics.Stopwatch]::StartNew()
$gpu=@{}
$filter=($ids|ForEach-Object {"Name LIKE 'pid_$($_)_%'"}) -join ' OR '
$samples=0
while($timer.Elapsed.TotalSeconds -lt $Seconds){
Start-Sleep -Seconds 2
try {
$engines=Get-CimInstance Win32_PerfFormattedData_GPUPerformanceCounters_GPUEngine -Filter $filter -Property Name,UtilizationPercentage
foreach($engine in $engines){
if($engine.Name -match '^pid_(\d+)_'){
$id=[int]$Matches[1];$gpu[$id]+=$engine.UtilizationPercentage
}}
$samples++
}catch{}
}
$elapsed=$timer.Elapsed.TotalSeconds
foreach($group in @('DottyBlood','msedgewebview2')){
$procs=@(Get-Process -Id $ids -ErrorAction SilentlyContinue|Where-Object {$_.ProcessName -eq $group -and $cpu.ContainsKey($_.Id)})
if(!$procs.Count){continue}
$total=0;$g=0;$ws=0;$private=0
foreach($proc in $procs){$total+=($proc.CPU-$cpu[$proc.Id]);$g+=$gpu[$proc.Id];$ws+=$proc.WorkingSet64;$private+=$proc.PrivateMemorySize64}
[pscustomobject]@{Time=(Get-Date -Format s);Group=$group;Count=$procs.Count;WorkingMiB=[math]::Round($ws/1MB,1);PrivateMiB=[math]::Round($private/1MB,1);CPU=[math]::Round($total*100/$elapsed/[Environment]::ProcessorCount,3);GPUengineSum=if($samples){[math]::Round($g/$samples,2)}else{'N/A'};Seconds=[math]::Round($elapsed,1)}
}