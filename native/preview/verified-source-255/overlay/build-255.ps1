param([Parameter(Mandatory=$true)][ValidateSet('compile','finish-compile','copy-fix','verify')][string]$Mode,
      [Parameter(Mandatory=$true)][string]$ReviewedRuntime)
$ErrorActionPreference='Stop'
$root='C:\Users\mail\OneDrive\Documents\Dotty-native-host-v2'
$r=Join-Path $root 'dist\agent-preview255-auth-reset-source'
$runtime=[IO.Path]::GetFullPath($ReviewedRuntime)
function RequireHash([string]$path,[string]$expected){if((Get-FileHash -LiteralPath $path).Hash.ToLowerInvariant() -ne $expected){throw "exact 255 source pin mismatch: $([IO.Path]::GetFileName($path))"}}
RequireHash "$runtime\runtime-core.dll" '1c11809bb893ece82631ee65fdfc333e56511f7439e228cf4914bb40cea13212'
RequireHash "$runtime\runtime-core.h" '44f9872a877d9fc46494055c161ac3ead6c17bcfc473e987ee3472ea97e1b260'
RequireHash "$runtime\runtime-core.lib" '7c82a2146773671cd2f42f24711d31accb09d8293bb7062b249a02b9d81980bd'
RequireHash "$runtime\verified-runtime.json" '31087336cc2ba92ba1ed4ad69c287cc1d40bf62a1d8df629d411874b283efcad'
RequireHash "$r\native-settings.hpp" '8dcea509985a21f3d536a3e4a8e311487aa2578ae22c1e9fdbbc803d0ddf8e29'
RequireHash "$r\settings-u16-abi.hpp" 'ad1fcac03d0f6263c5b8098af0cdc19cfc6f0678d172d28a85c4e9a31cd2a28f'
RequireHash "$r\preview-main.cpp" '176bfefc670ed16ec4a2ad7171aa57d62101aad1f396f61c832c2c15fb29888e'
RequireHash "$r\local-ui-bridge.js" 'dccf30888077073c224f3c5650840ad232444d5de33ae8d627dddec178e1b0fa'
RequireHash "$r\local-ui-script.h" '67e776e1e25f1b4954cc7e3c676d80a9282b3fdd5a03ca461e7f88c41d6cbe66'
RequireHash "$r\preview-state.json" '09f69f89eb33463d781e829f7ac55e7eaa7795a254ac2a72c7cd3ea86e26edd8'
RequireHash "$r\preview-state-generic.json" '44dbf5bb6548614cd95131dc8acdb902fb6f067aab1d68b96509084ed6877e9e'
RequireHash "$r\quiet-source-binding.generated.hpp" '664a070d10488c2951b7b7b240423f495fdb74b28797ac74e3f489bbce721834'
RequireHash "$r\disconnected-quiet-assets\manifest.json" '6727a74f266afc7b1bca7e136e7657cec9a6764e6bfd6f5f6f867bcbed42770c'
$bind=& python "$root\native\runtime-core\version_proof.py" verify-copy $runtime $r
if($LASTEXITCODE){throw 'Reviewed runtime binding verification failed'}
[IO.File]::WriteAllText("$r\runtime-binding.json",($bind -join "`n")+"`n",[Text.UTF8Encoding]::new($false))
$vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207';$sdk='C:\Program Files (x86)\Windows Kits\10';$ver='10.0.26100.0';$wv='C:\Users\mail\OneDrive\Documents\Dotty\toolchain\wv2\build\native';$cl="$vc\bin\Hostx64\x64\cl.exe"
$env:PATH="$vc\bin\Hostx64\x64;"+$env:PATH
$env:INCLUDE="$vc\include;$sdk\Include\$ver\ucrt;$sdk\Include\$ver\shared;$sdk\Include\$ver\um;$sdk\Include\$ver\winrt;$sdk\Include\$ver\cppwinrt;$wv\include"
$env:LIB="$vc\lib\x64;$sdk\Lib\$ver\ucrt\x64;$sdk\Lib\$ver\um\x64"
$flags=@('/nologo','/std:c++20','/EHsc','/utf-8','/O1','/MD','/DDOTTY_SETTINGS_U16_VERIFIED117=1')
$libs=@('windowsapp.lib','ole32.lib','runtimeobject.lib','user32.lib','shell32.lib','advapi32.lib','gdi32.lib','bcrypt.lib','dcomp.lib','runtime-core.lib','kernel32.lib','ntdll.lib','crypt32.lib','windowscodecs.lib',"$wv\x64\WebView2LoaderStatic.lib")
function Build($name,[string[]]$compilerArgs){& $cl @compilerArgs 2>&1 | Out-File -LiteralPath "$r\build-$name.log" -Encoding utf8;if($LASTEXITCODE){Get-Content -LiteralPath "$r\build-$name.log" -Tail 30;throw "compile failed: $name"};Write-Host "PASS compile $name"}
Set-Location -LiteralPath $r
if($Mode -eq 'copy-fix'){
 Build 'main' ($flags+@('/DDOTTY_PREVIEW_TIMING_OWNER','preview-main.cpp','preview_visual.obj','interaction.obj','layered_transport.obj','wic-codec.obj','brain-root.obj','/FeDottyNativePreview.exe','/link','/SUBSYSTEM:WINDOWS')+$libs)
 Build 'host-fixture' ($flags+@('/DDOTTY_PREVIEW_TIMING_OWNER','preview-host-lifecycle-fixture.cpp','preview-visual-fixture.obj','interaction.obj','layered_transport.obj','wic-codec.obj','brain-root.obj','/Fepreview-host-lifecycle-fixture.exe','/link')+$libs)
 Build 'official-release' ($flags+@('/DDOTTY_PREVIEW_TIMING_OWNER','preview-official-release-fixture.cpp','preview-visual-fixture.obj','interaction.obj','layered_transport.obj','wic-codec.obj','brain-root.obj','/Fepreview-official-release-fixture.exe','/link')+$libs)
 Build 'fake-dictation-owner' ($flags+@('/DDOTTY_PREVIEW_TIMING_OWNER','preview-dictation-fixture.cpp','preview-visual-fixture.obj','interaction.obj','layered_transport.obj','wic-codec.obj','brain-root.obj','fake_recognizer.obj','/Fepreview-dictation-fixture.exe','/link')+$libs)
 Build 'fake-audio-owner' ($flags+@('/DDOTTY_PREVIEW_TIMING_OWNER','preview-audio-preferences-fixture.cpp','preview-visual-fixture.obj','interaction.obj','layered_transport.obj','wic-codec.obj','brain-root.obj','/Fepreview-audio-preferences-fixture.exe','/link')+$libs)
 Build 'setup-chrome' ($flags+@('/DDOTTY_PREVIEW_TIMING_OWNER','preview-setup-chrome-fixture.cpp','preview-visual-fixture.obj','interaction.obj','layered_transport.obj','wic-codec.obj','brain-root.obj','/Fepreview-setup-chrome-fixture.exe','/link')+$libs)
 $proof=@{schema='dotty-native-preview-build-v1';status='compiled-only';host_sha256=(Get-FileHash -LiteralPath "$r\DottyNativePreview.exe").Hash.ToLowerInvariant();runtime_binding=($bind|ConvertFrom-Json)}
 [IO.File]::WriteAllText("$r\host-build-receipt.json",($proof|ConvertTo-Json -Depth 8)+"`n",[Text.UTF8Encoding]::new($false))
 Write-Host 'Corrected copy main-based targets compiled'
 return
}
if($Mode -in @('compile','finish-compile')){
 if($Mode -eq 'compile'){
 Build 'visual' ($flags+@('/c','preview_visual.cpp','/Fopreview_visual.obj'))
 Build 'visual-fixture' ($flags+@('/DDOTTY_VISUAL_TAP_FIXTURE','/c','preview_visual.cpp','/Fopreview-visual-fixture.obj'))
 Build 'interaction' ($flags+@('/c','interaction.cpp','/Fointeraction.obj'))
 Build 'layered' ($flags+@('/c','layered_transport.cpp','/Folayered_transport.obj'))
 Build 'wic' ($flags+@('/c','wic-codec.cpp','/Fowic-codec.obj'))
 & 'D:\Program Files\LLVM\bin\clang-cl.exe' /nologo /O1 /MD /utf-8 /c brain-root.c /Fobrain-root.obj 2>&1 | Out-File -LiteralPath "$r\build-brain.log" -Encoding utf8; if($LASTEXITCODE){throw "brain clang compile failed"}; Write-Host "PASS compile brain"
 Build 'main' ($flags+@('/DDOTTY_PREVIEW_TIMING_OWNER','preview-main.cpp','preview_visual.obj','interaction.obj','layered_transport.obj','wic-codec.obj','brain-root.obj','/FeDottyNativePreview.exe','/link','/SUBSYSTEM:WINDOWS')+$libs)
 Build 'host-fixture' ($flags+@('/DDOTTY_PREVIEW_TIMING_OWNER','preview-host-lifecycle-fixture.cpp','preview-visual-fixture.obj','interaction.obj','layered_transport.obj','wic-codec.obj','brain-root.obj','/Fepreview-host-lifecycle-fixture.exe','/link')+$libs)
 Build 'runtime-fixture' ($flags+@('runtime-local-panel-fixture.cpp','wic-codec.obj','/Feruntime-local-panel-fixture.exe','/link')+$libs)
 Build 'local-fixture' ($flags+@('preview-local-port-fixture.cpp','/Fepreview-local-port-fixture.exe','/link')+$libs)
 foreach($name in @('connection-guidance','receive-intent','heartbeat','visible-auth-return','navigation-diagnostic','heartbeat-auth-projection','route-feedback','reply-lifecycle','deferred-joy','minimum-layout','auth-popup-policy','drag-cursor-placement','receive-observer-owner','modifier-chord','timing-pointer','timing-transaction','timing-host241')){Build $name ($flags+@("$name-fixture.cpp","/Fe$name-fixture.exe",'/link')+$libs)}
 Build 'native-capability-form' ($flags+@('native-capability-form-fixture.cpp','/Fenative-capability-form-fixture.exe','/link')+$libs)
 Build 'native-timing-store' ($flags+@('native-timing-store-fixture.cpp','brain-root.obj','/Fenative-timing-store-fixture.exe','/link')+$libs)
 Build 'timing-existing' ($flags+@('timing-existing-fixture.cpp','brain-root.obj','/Fetiming-existing-fixture.exe','/link')+$libs)
 Build 'timing-storage' ($flags+@('timing-storage243-fixture.cpp','brain-root.obj','/Fetiming-storage243-fixture.exe','/link')+$libs)
 Build 'settings-binding' ($flags+@('preview-settings-binding-fixture.cpp','brain-root.obj','/Fepreview-settings-binding-fixture.exe','/link')+$libs)
 Build 'quiet-selected-loader' ($flags+@('quiet-selected-loader-fixture.cpp','preview-visual-fixture.obj','interaction.obj','layered_transport.obj','/Fequiet-selected-loader-fixture.exe','/link')+$libs)
 Build 'quiet-cold-gate' ($flags+@('quiet-cold-gate-fixture.cpp','/Fequiet-cold-gate-fixture.exe','/link')+$libs)
 Build 'google-refusal-reset' ($flags+@('google-refusal-reset-fixture.cpp','/Fegoogle-refusal-reset-fixture.exe','/link')+$libs)
 Build 'local-retirement' ($flags+@('local-retirement-fixture.cpp','/Felocal-retirement-fixture.exe','/link')+$libs)
 Build 'lazy-native-owner' ($flags+@('lazy-native-owner-fixture.cpp','/Felazy-native-owner-fixture.exe','/link')+$libs)
 Build 'browser-handoff' ($flags+@('browser-handoff-fixture.cpp','/Febrowser-handoff-fixture.exe','/link')+$libs)
 Build 'official-release-layout' ($flags+@('official-release-layout-fixture.cpp','/Feofficial-release-layout-fixture.exe','/link')+$libs)
 Build 'official-release' ($flags+@('/DDOTTY_PREVIEW_TIMING_OWNER','preview-official-release-fixture.cpp','preview-visual-fixture.obj','interaction.obj','layered_transport.obj','wic-codec.obj','brain-root.obj','/Fepreview-official-release-fixture.exe','/link')+$libs)
 Build 'local-layout-diagnostic' ($flags+@('local-layout-diagnostic-fixture.cpp','/Felocal-layout-diagnostic-fixture.exe','/link')+$libs)
 Build 'layout-broker-adapter' ($flags+@('layout-broker-adapter-fixture.cpp','/Felayout-broker-adapter-fixture.exe','/link')+$libs)
 Build 'fake-recognizer' (@('/nologo','/W4','/WX','/O1','/MD','/TC','/c','adapters/fake_recognizer.c','/Fofake_recognizer.obj'))
 Build 'fake-dictation-owner' ($flags+@('/DDOTTY_PREVIEW_TIMING_OWNER','preview-dictation-fixture.cpp','preview-visual-fixture.obj','interaction.obj','layered_transport.obj','wic-codec.obj','brain-root.obj','fake_recognizer.obj','/Fepreview-dictation-fixture.exe','/link')+$libs)
 Build 'fake-audio-owner' ($flags+@('/DDOTTY_PREVIEW_TIMING_OWNER','preview-audio-preferences-fixture.cpp','preview-visual-fixture.obj','interaction.obj','layered_transport.obj','wic-codec.obj','brain-root.obj','/Fepreview-audio-preferences-fixture.exe','/link')+$libs)
 }
 Build 'actual-short-capacity' ($flags+@('/W4','/WX','/DDOTTY_EXPECT_RELEASE=1','actual-short-capacity-fixture.cpp','/Feactual-short-capacity-fixture.exe','/link')+$libs)
 Build 'setup-chrome' ($flags+@('/DDOTTY_PREVIEW_TIMING_OWNER','preview-setup-chrome-fixture.cpp','preview-visual-fixture.obj','interaction.obj','layered_transport.obj','wic-codec.obj','brain-root.obj','/Fepreview-setup-chrome-fixture.exe','/link')+$libs)
 $proof=@{schema='dotty-native-preview-build-v1';status='compiled-only';host_sha256=(Get-FileHash -LiteralPath "$r\DottyNativePreview.exe").Hash.ToLowerInvariant();runtime_binding=($bind|ConvertFrom-Json)}
 [IO.File]::WriteAllText("$r\host-build-receipt.json",($proof|ConvertTo-Json -Depth 8)+"`n",[Text.UTF8Encoding]::new($false))
 Write-Host 'Compile phase complete; release compiler slot before hidden verification'
 return
}
foreach($name in @('connection-guidance','receive-intent','heartbeat','visible-auth-return','navigation-diagnostic','heartbeat-auth-projection','route-feedback','reply-lifecycle','deferred-joy','minimum-layout','auth-popup-policy','drag-cursor-placement','receive-observer-owner','modifier-chord','timing-pointer','timing-transaction','timing-host241')){ $p=Start-Process -FilePath "$r\$name-fixture.exe" -WindowStyle Hidden -RedirectStandardOutput "$r\$name-fixture.out" -RedirectStandardError "$r\$name-fixture.err" -Wait -PassThru;if($p.ExitCode){throw "$name fixture failed: $($p.ExitCode)"};Get-Content -LiteralPath "$r\$name-fixture.out"}
$timingFixtureRun=Join-Path $r ('t-'+[guid]::NewGuid().ToString('N')); New-Item -ItemType Directory -Path $timingFixtureRun | Out-Null; Copy-Item -LiteralPath "$r\native-timing-store-fixture.exe","$r\runtime-core.dll" -Destination $timingFixtureRun;
$p=Start-Process -FilePath "$timingFixtureRun\native-timing-store-fixture.exe" -WindowStyle Hidden -RedirectStandardOutput "$r\native-timing-store-fixture.out" -RedirectStandardError "$r\native-timing-store-fixture.err" -Wait -PassThru
if($p.ExitCode){Get-Content -LiteralPath "$r\native-timing-store-fixture.err";throw "timing store fixture failed: $($p.ExitCode)"};Get-Content -LiteralPath "$r\native-timing-store-fixture.out"
foreach($name in @('timing-existing','timing-storage243')){
 $testAnchor=Join-Path $r ('synthetic-'+$name+'-'+[guid]::NewGuid().ToString('N'))
 $p=Start-Process -FilePath "$r\$name-fixture.exe" -ArgumentList ('"'+$testAnchor+'"') -WindowStyle Hidden -RedirectStandardOutput "$r\$name-fixture.out" -RedirectStandardError "$r\$name-fixture.err" -Wait -PassThru
 if($p.ExitCode){Get-Content -LiteralPath "$r\$name-fixture.err";throw "$name fixture failed: $($p.ExitCode)"};Get-Content -LiteralPath "$r\$name-fixture.out"
}
$anchor=Join-Path $r ('synthetic-settings-chord-'+[guid]::NewGuid().ToString('N'))
$p=Start-Process -FilePath "$r\preview-settings-binding-fixture.exe" -ArgumentList ('"'+$anchor+'"') -WindowStyle Hidden -RedirectStandardOutput "$r\preview-settings-binding-fixture.out" -RedirectStandardError "$r\preview-settings-binding-fixture.err" -Wait -PassThru
if($p.ExitCode){Get-Content -LiteralPath "$r\preview-settings-binding-fixture.err";throw "settings binding fixture failed: $($p.ExitCode)"};Get-Content -LiteralPath "$r\preview-settings-binding-fixture.out"
foreach($name in @('native-capability-form','preview-setup-chrome','local-layout-diagnostic','layout-broker-adapter','preview-dictation','preview-audio-preferences','actual-short-capacity')){
 $p=Start-Process -FilePath "$r\$name-fixture.exe" -WindowStyle Hidden -RedirectStandardOutput "$r\$name-fixture.out" -RedirectStandardError "$r\$name-fixture.err" -Wait -PassThru
 if($p.ExitCode){Get-Content -LiteralPath "$r\$name-fixture.err";throw "$name fixture failed: $($p.ExitCode)"}
 Get-Content -LiteralPath "$r\$name-fixture.out"
}
$selectedRun=Join-Path $r ('q-'+[guid]::NewGuid().ToString('N'));New-Item -ItemType Directory -Path $selectedRun|Out-Null;foreach($n in 'quiet-selected-loader-fixture.exe','runtime-core.dll','atlas','ui-assets','disconnected-quiet-assets'){Copy-Item -LiteralPath (Join-Path $r $n) -Destination $selectedRun -Recurse};$leaf=Join-Path $selectedRun 'disconnected-quiet-assets\disconnected-quiet-bunny-96-135-lilac-de-light-webview.scene.pbgra';$b=[IO.File]::ReadAllBytes($leaf);$b[0]=$b[0]-bxor 1;[IO.File]::WriteAllBytes($leaf,$b);$p=Start-Process -FilePath "$selectedRun\quiet-selected-loader-fixture.exe" -ArgumentList '--selected-corrupt' -WindowStyle Hidden -RedirectStandardOutput "$r\quiet-selected-loader-fixture.out" -RedirectStandardError "$r\quiet-selected-loader-fixture.err" -Wait -PassThru;if($p.ExitCode){throw "quiet selected corrupt fixture failed: $($p.ExitCode)"};Write-Host 'PASS selected quiet leaf corruption denied; other exact key remains eligible, no unused raw read at metadata lookup'
foreach($name in @('quiet-cold-gate','lazy-native-owner','local-retirement','google-refusal-reset')){$p=Start-Process -FilePath "$r\$name-fixture.exe" -WindowStyle Hidden -RedirectStandardOutput "$r\$name-fixture.out" -RedirectStandardError "$r\$name-fixture.err" -Wait -PassThru;if($p.ExitCode){throw "$name fixture failed: $($p.ExitCode)"};Write-Host "PASS $name pure synthetic gate"}
$p=Start-Process -FilePath "$r\browser-handoff-fixture.exe" -WindowStyle Hidden -RedirectStandardOutput "$r\browser-handoff-fixture.out" -RedirectStandardError "$r\browser-handoff-fixture.err" -Wait -PassThru;if($p.ExitCode){throw "browser handoff fixture failed: $($p.ExitCode)"};Write-Host 'PASS fixed official browser destination and explicit owner admission'
$p=Start-Process -FilePath "$r\official-release-layout-fixture.exe" -WindowStyle Hidden -RedirectStandardOutput "$r\official-release-layout-fixture.out" -RedirectStandardError "$r\official-release-layout-fixture.err" -Wait -PassThru;if($p.ExitCode){throw "official release layout fixture failed: $($p.ExitCode)"};Write-Host 'PASS 6400 exact dynamic browser/release row layouts'
$releaseRoot=Join-Path $r ('synthetic-official-release-'+[guid]::NewGuid().ToString('N'));$p=Start-Process -FilePath "$r\preview-official-release-fixture.exe" -ArgumentList ('"'+$releaseRoot+'"') -WindowStyle Hidden -RedirectStandardOutput "$r\preview-official-release-fixture.out" -RedirectStandardError "$r\preview-official-release-fixture.err" -Wait -PassThru;if($p.ExitCode){throw "official release actual blank fixture failed: $($p.ExitCode)"};Write-Host 'PASS actual hidden blank controller Close, exact readback, no navigation/profile deletion'
$sw=[Diagnostics.Stopwatch]::StartNew()
$p=Start-Process -FilePath "$r\DottyNativePreview.exe" -ArgumentList '--fixture' -WindowStyle Hidden -Wait -PassThru
$sw.Stop();Get-ChildItem -LiteralPath $r -Filter 'fixture-log-*.txt' | Sort-Object LastWriteTime | Select-Object -Last 3 | ForEach-Object {Get-Content -LiteralPath $_.FullName}
Write-Host "Full hidden fixture exit=$($p.ExitCode) elapsed=$($sw.Elapsed.TotalSeconds)"
if($p.ExitCode){throw 'Hidden regression proof failed'}