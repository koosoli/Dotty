# Shared WebView2 environment with two named synthetic profiles (experimental)

Source-only experiment based on exact root 4eedf98 instrumented synthetic fixture, not production. No sign-in, actual account, real cookie/profile copy, remote site navigation, visible UI, mic or installation. Fresh UDF beside isolated executable only. Existing original avatar assets staged from fixed whitelist, no app root mapping. Existing exact hidden route/source/owner/facade/child/reload and guarded sleep checks unchanged. Offline browser options, denied all remote resources, CSP, permission/new window denial, local resource whitelist, remote WebMessage disabled, host objects disabled. Official profile operations on synthetic .invalid domain only, no navigation/network. These are storage isolation tests, not a browser process/security sandbox boundary.

## Official Microsoft API

https://learn.microsoft.com/en-us/microsoft-edge/webview2/concepts/multi-profile-support : multiple named profiles under one UDF, dedicated browser data storage (cookies/settings/cache), avoid separate browser instances.
https://learn.microsoft.com/en-us/microsoft-edge/webview2/concepts/process-model : one browser process collection per UDF; process allocation is not one renderer per WebView. A common browser process is not a security boundary.
https://learn.microsoft.com/en-us/microsoft-edge/webview2/reference/win32/icorewebview2_13 : profile readback matches controller options.
https://learn.microsoft.com/en-us/microsoft-edge/webview2/reference/win32/icorewebview2cookiemanager : per-profile cookie manager and scoped exact deletion.

Pinned SDK 1.0.2903.40 local header confirms ICoreWebView2Environment10.CreateCoreWebView2ControllerOptions / CreateCoreWebView2ControllerWithOptions, ProfileName, IsInPrivateModeEnabled; ICoreWebView2_13.get_Profile, ProfilePath, PreferredColorScheme; ICoreWebView2_2.get_CookieManager. Remote controller named DottyFixtureRemote regular, local DottyFixtureLocal either regular (default build) or private (/DDOTTY_LOCAL_PRIVATE=1). Both use same fresh environment. No default profile fallback if APIs unavailable.

## Actual synthetic proof

Read back both exact profile names/private flags and canonical distinct absolute existing profile paths under fresh UDF. Require same nonzero browser PID from both controllers. Cookie manager creates fixed secure HttpOnly cookie at never-navigated dotty-cookie.invalid, same cookie name/domain/path in each profile:
- both empty initially; write remote value, local remains empty;
- write local value, read both different values;
- update remote, local value remains unchanged;
- exact domain/path delete local, bounded readback polls local absent and remote unchanged at every check; delete remote, local remains absent;
- different profile preferred color scheme dark/light read back independently, restore previous synthetic values.

First regular run used DeleteCookies(name,uri), failed local delete check; no measurement accepted. Final exact DeleteCookiesWithDomainAndPath + bounded asynchronous readback passed independent values/no cross-talk. No test reads other domains or full cookie stores. Real profile/session isolation, process compromise, shared environment browser options, disk/cache persistence from InPrivate, OS-level sandbox/security not proven. Profile isolation is **not** a browser-process security boundary. Keep separate environment/config fallback on any interface/profile mismatch and retain strict per-controller source/IPC/permission boundaries. Do not copy real cookies. Prefer local InPrivate for stateless local UI experiment if future physical production validation passes, not claim no filesystem writes.

Both regular+regular and regular+local InPrivate final cases passed original full hidden fixture: route rejected actual about:blank, immutable local facade and owner, child message spoof rejected, real original avatar mini send exactly once, choice exactly once, history/cosmetic save, observer accepted two top markers/rejected two forged/child, reload invalidates generation, guarded remote sleep closes controller. Both hidden/no fixture focus, no intercepted external nav/resource, local denied1. Regular no unrelated foreground changes; private had unrelated foreground changes (fixture guard still passed). Same shared browser remains when remote closes, local remains operational.

## Resource results (single fresh fixture run each; three samples per stage, not real connected app)

| Mode | Active private MiB / processes | Active working set MiB | Local-only after closing remote private MiB / processes | Local working set MiB |
|---|---:|---:|---:|---:|
| Existing separate env (baseline) | 281.63 / 14 | 617.54 | 149.79 / 8 | 338.98 |
| Shared two regular profiles | 187.11 / 9 | 406.70 | 166.26 / 8 | 358.93 |
| Shared remote regular + local InPrivate | 185.79 / 9 | 407.03 | 163.08 / 8 | 357.02 |

Active shared regular reduces private by 94.52 MiB (33.56%), InPrivate by 95.84 MiB (34.03%). Local-only retained shared browser cost increases private by 16.48 MiB (11.0%) or 13.29 MiB (8.87%), respectively. Existing baseline remote browser exited; shared browser survives after remote controller released. Do not interpret remote_browser_pid_alive as remote controller alive (same browser serves local). Root exact fixture+returned browser PID process tree set deduplicated; no other processes summed. Same source hash for two builds (254d73fc9c890c61492a4999e1e170bd1da99b2af48c799b2ee1249a725359ea), only local private compile define changes. No controlled repeated paired benchmark or real account/connected Electron comparison; memory depends on load. Fully dormant native tiny mascot is a different stage. Need measure remote-only observer retained, reopen local panel, idle and actual user workload separately.

## Reproduce from local existing baseline

Source-only prepare.py, profile-helpers.inc, instrumented-profile.patch, measure.py, NOTES.md, manifest. Preparation copies only whitelisted UI assets and synthetic state from exact baseline dist/native-panel-bench-d823c436ad2d42d7a309dbffcaca627a, generated scripts.h/local-ui-script.h from dist/native-local-panel-fixture-157fb95a97c546189c5337797f00e819, reads five C++ sources via git show 4eedf98 (no branch changes). No copied profile directories, generated binary, log, cookie data or results JSON. Verify trusted base fixture exists; generate baseline using native/webview2/build-local-panel.ps1 and native/bench-panel/prepare.py if missing. The provided prepare script regenerates byte-identical tested instrumented source. Paths relative to existing experimental repo; extract source package under repo/dist/native-panel-share-prep-a1 (or equivalent child folder; measurement helper imports repo/native/bench-collapsed/measure.py). Output fresh child named native-panel-share-* under repo/dist only.

Build with already installed pinned WebView2 SDK archive SHA EF128016DD1E51C59178C827ED5B8AA3322C57AFA8675D930F8109505542AD74, MSVC 14.44.35207, Windows SDK 10.0.26100.0, runtime 159.0.4402.78 on tested Windows x64. No SDK fetch/install. From PowerShell:
```powershell
$repo='C:\path\to\Dotty-native-host-v2'
$prep=Join-Path $repo 'dist/native-panel-share-prep-a1'
$out=Join-Path $repo 'dist/native-panel-share-fresh-a1'
python (Join-Path $prep 'prepare.py') $repo $out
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
 & $cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD "/I$out" "/I$out\baseline-source" (Join-Path $out 'instrumented.cpp') "/Fo$out\instrumented.obj" "/Fe$out\instrumented.exe" /link windowsapp.lib ole32.lib runtimeobject.lib user32.lib shell32.lib advapi32.lib (Join-Path $wv 'x64/WebView2LoaderStatic.lib')
 if($LASTEXITCODE){throw 'fixture compile failed'}
}finally{Pop-Location}
python (Join-Path $prep 'measure.py') $out
```
For local private add /DDOTTY_LOCAL_PRIVATE=1 compiler argument and reproduce in another fresh output folder. measure.py starts hidden exact fixture with fresh synthetic UDF, verifies PROFILE_ISOLATION_OK and identical browser PID, samples returned PID trees, requires existing final PASS marker, terminates only exact fixture on failure. No visible UI or live profile.
