# Shared-profile remote-only observer / reopen lifecycle benchmark

Follow-up to prior shared-profile hidden synthetic test. Same baseline 4eedf98 exact instrumented fixture and original avatar whitelist, remote regular profile DottyFixtureRemote + same named local InPrivate DottyFixtureLocal in one environment. No actual user account, real cookie/profile, external navigation, visible UI, mic, install or shared source changes. The test only uses synthetic DOM and fixed .invalid cookies; retains previous route/source/owner/child/reload/sleep fixture and strict offline flags.

## Additional lifecycle gate tested

After full active fixture and profile isolation, write fixed synthetic remote continuity and local ephemeral cookies using profile-specific CookieManager at never-navigated dotty-cookie.invalid. Confirm distinct values. Invalidate local immutable owner, set panel collapsed, remove exact local event handlers, remove resource filter and CDP receiver, close local controller, release local COM/settings/options, destroy hidden local HWND and verify old owner no longer matches. Keep remote WebView/controller/observer environment and current browser PID. Assert remote continuity cookie remains. Update one synthetic remote DOM assistant text while no local controller exists. Existing observer accepted exactly one new top-frame marker and quiet settle produced no duplicate; explicit status read still works, synthetic send/choice counters both remain exactly one. Hold hidden remote-only process sample.

Reopen explicit same named InPrivate local profile/controller in same environment (fresh hidden HWND). Read back profile name/private, distinct profile path versus remote, exact same browser PID. Old local synthetic cookie **absent** after closing last local private controller, remote continuity cookie intact. Exact remote synthetic cookie cleanup using domain/path. Fresh local controller identity 3 vs old 2, generation 2 vs 1, new owner nonce. Reapply exact local source/resource/popup/permission security and immutable facade with fresh owner. Old owner/generation raw send attempt rejected, no duplicate send. Trusted original local History button renders remote-only update. Original remote observer generation invalidation/reload and guarded sleep release still pass. No fixture foreground/visibility; unrelated foreground changed once (fixture guard passed). Top-frame signals 3, rejected2, navigations2, external blocked0/local blocked0/local denied2. This tests *exact synthetic cookie ephemerality for this InPrivate lifecycle*, not comprehensive cache/storage persistence, real profile compromise, or browser process security isolation. Keep separate environment/profile fallback.

## Results (single fresh run, three samples each stage)

| stage | median private MiB | median summed working set MiB | processes |
|---|---:|---:|---:|
| active two controllers | 184.24 | 406.78 | 9 |
| collapsed, local private closed, remote observer retained | 148.68 | 334.90 | 8 |
| local private reopened | 186.86 | 402.86 | 9 |

Same actual browser PID across three stages (fixture PID tree + exact returned browser tree deduplicated). Remote-only saves 35.56 MiB (~19.3%) against own active stage; ~47.2% below previous separate-environment active baseline 281.63 MiB. Reopen within ~2.62 MiB of initial active private. **Important: connected collapsed cost here ~149 MiB, not fully dormant native mascot's few MiB.** One time/host synthetic workload only, no real connected Electron comparison or production RAM promise; report working set separately (sum includes shared pages). The remote-only observer remained alive and updated correctly; no claim real ChatGPT account/active functionality. Shared browser storage profiles are not separate security processes. Keep independent owner/IPC/source and permissions boundaries, fall back to separate environment if unsupported or isolation check fails. For actual always-connected behavior require real owner-approved account tests and repeated paired workload/RAM/CPU measurements.

## Source-only reproduction

This archive contains prep script, profile helper, reopen-stage source, measurement script, patch and manifest only; no binaries, logs, UDF or cookie records. Existing local baseline dependencies as earlier shared-profile NOTES: repo experimental branch with 4eedf98 committed source, dist/native-panel-bench-d823c436ad2d42d7a309dbffcaca627a and generated fixture dist/native-local-panel-fixture-157fb95a97c546189c5337797f00e819. Prepare copies exact whitelisted original assets, synthetic state and generated source headers only, never profile folders. Reopened source reproduction verified byte-identical tested SHA 4F80EECAC132547A78BC075FB9578C58408FA99F9929BD072C3FE1ECCB0D8F83.

Extract archive to repo/dist/native-panel-share-reopen-prep-a1 (or equivalent child folder). Then:
```powershell
$repo='C:\path\to\Dotty-native-host-v2'
$prep=Join-Path $repo 'dist/native-panel-share-reopen-prep-a1'
$out=Join-Path $repo 'dist/native-panel-share-reopen-fresh-a1'
python (Join-Path $prep 'prepare-reopen.py') $repo $out
if($LASTEXITCODE){throw 'fixture preparation failed'}
$sdk='C:\Program Files (x86)\Windows Kits\10'; $ver='10.0.26100.0'
$wv='C:\path\to\verified\wv2\build\native'
$archive='C:\path\to\cached\wv2.zip'
if((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne 'EF128016DD1E51C59178C827ED5B8AA3322C57AFA8675D930F8109505542AD74'){throw 'SDK archive hash'}
$vc='C:\path\to\MSVC\14.44.35207'
$env:PATH="$vc\bin\Hostx64\x64;"+$env:PATH
$env:INCLUDE="$vc\include;$sdk\Include\$ver\ucrt;$sdk\Include\$ver\shared;$sdk\Include\$ver\um;$sdk\Include\$ver\winrt;$sdk\Include\$ver\cppwinrt;$wv\include"
$env:LIB="$vc\lib\x64;$sdk\Lib\$ver\ucrt\x64;$sdk\Lib\$ver\um\x64"
$env:BLOOD_JOBS='1'
$cl=Join-Path $vc 'bin/Hostx64/x64/cl.exe'
Push-Location $out
try{
 & $cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD /DDOTTY_LOCAL_PRIVATE=1 "/I$out" "/I$out\baseline-source" (Join-Path $out 'instrumented.cpp') "/Fo$out\instrumented.obj" "/Fe$out\instrumented.exe" /link windowsapp.lib ole32.lib runtimeobject.lib user32.lib shell32.lib advapi32.lib (Join-Path $wv 'x64/WebView2LoaderStatic.lib')
 if($LASTEXITCODE){throw 'fixture compile failed'}
}finally{Pop-Location}
python (Join-Path $prep 'measure-reopen.py') $out
```
Only runs hidden synthetic fixture, fresh UDF checked by executable, exact process tree sample and PASS marker. Source-only reproduction does not include actual UDF, cookies, copied user data or executable.
