param([Parameter(Mandatory=$true)][ValidateSet('compile','finish-compile','copy-fix','verify')][string]$Mode,
      [Parameter(Mandatory=$true)][string]$ReviewedRuntime)
$ErrorActionPreference='Stop'
$root='C:\Users\mail\OneDrive\Documents\Dotty-native-host-v2'
$r=Join-Path $root 'dist\agent-preview258-main-retirement-source'
$runtime=[IO.Path]::GetFullPath($ReviewedRuntime)
function RequireHash([string]$path,[string]$expected){if((Get-FileHash -LiteralPath $path).Hash.ToLowerInvariant() -ne $expected){throw "exact 258 source pin mismatch: $([IO.Path]::GetFileName($path))"}}
RequireHash "$runtime\runtime-core.dll" '406964af68f9a952123f0ffc85441cc7e8215706e3d91164bfdec40f97b413d1'
RequireHash "$runtime\runtime-core.h" '3d6323dc92f63e9a4a126e98556f153186d324b9aae89acf9aef1e210af0aecf'
RequireHash "$runtime\runtime-core.lib" '06f4dea99038e8e393041cafdb75591bd11523f39e623f90b497a8007a8e6f7d'
RequireHash "$runtime\verified-runtime.json" 'e69ec167cbc89a3c318e7eb2c4ff080470578894260874a5df3035e169ed9602'
RequireHash "$r\native-settings.hpp" '4aa8c34d6870bd3173ef6548bc9cfca50264f086ee903c19f0cc1dc3a24d9f54'
RequireHash "$r\settings-u16-abi.hpp" 'ad1fcac03d0f6263c5b8098af0cdc19cfc6f0678d172d28a85c4e9a31cd2a28f'
RequireHash "$r\preview-main.cpp" 'dfff01fb8ae253151d81be9fd24dd3c9400e6380f7336d32757c4b48c885004b'
RequireHash "$r\local-ui-bridge.js" 'dccf30888077073c224f3c5650840ad232444d5de33ae8d627dddec178e1b0fa'
RequireHash "$r\local-ui-script.h" '67e776e1e25f1b4954cc7e3c676d80a9282b3fdd5a03ca461e7f88c41d6cbe66'
RequireHash "$r\preview-state.json" '041599f33affdef3ebb902162da18e807e87420d2c58aa60bcda959bfd3de421'
RequireHash "$r\preview-state-generic.json" '32587bbcc405131255f6ca1951030b943c2b1cfbdb96ff36f95a38dbe6188aed'
RequireHash "$r\quiet-source-binding.generated.hpp" '0e0a785938b331c0e1d326ba551f30c588f4347230c4099013758d4b263dbaa9'
RequireHash "$r\disconnected-quiet-assets\manifest.json" '054bf3fda14a70d4f928f69fee230c453e9cdd42f82b1847abbeaebf7c08ae54'
$bind=& python "$root\native\runtime-core\version_proof.py" verify-copy $runtime $r
if($LASTEXITCODE){throw 'Reviewed runtime binding verification failed'}
[IO.File]::WriteAllText("$r\runtime-binding.json",($bind -join "`n")+"`n",[Text.UTF8Encoding]::new($false))
$vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207';$sdk='C:\Program Files (x86)\Windows Kits\10';$ver='10.0.26100.0';$wv='C:\Users\mail\OneDrive\Documents\Dotty\toolchain\wv2\build\native';$cl="$vc\bin\Hostx64\x64\cl.exe"
$env:PATH="$vc\bin\Hostx64\x64;"+$env:PATH
$env:INCLUDE="$vc\include;$sdk\Include\$ver\ucrt;$sdk\Include\$ver\shared;$sdk\Include\$ver\um;$sdk\Include\$ver\winrt;$sdk\Include\$ver\cppwinrt;$wv\include"
$env:LIB="$vc\lib\x64;$sdk\Lib\$ver\ucrt\x64;$sdk\Lib\$ver\um\x64"
$flags=@('/nologo','/std:c++20','/EHsc','/utf-8','/O1','/MD','/DDOTTY_SETTINGS_U16_VERIFIED117=1','/DDOTTY_SETTINGS_DPS1_VERIFIED118=1')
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
 Build 'main-retirement' ($flags+@('main-retirement-fixture.cpp','/Femain-retirement-fixture.exe','/link')+$libs)
 Build 'auth-popup-retirement' ($flags+@('auth-popup-retirement-fixture.cpp','/Feauth-popup-retirement-fixture.exe','/link')+$libs)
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
foreach($name in @('quiet-cold-gate','lazy-native-owner','local-retirement','google-refusal-reset','auth-popup-retirement','main-retirement')){$p=Start-Process -FilePath "$r\$name-fixture.exe" -WindowStyle Hidden -RedirectStandardOutput "$r\$name-fixture.out" -RedirectStandardError "$r\$name-fixture.err" -Wait -PassThru;if($p.ExitCode){throw "$name fixture failed: $($p.ExitCode)"};Write-Host "PASS $name pure synthetic gate"}
$p=Start-Process -FilePath "$r\browser-handoff-fixture.exe" -WindowStyle Hidden -RedirectStandardOutput "$r\browser-handoff-fixture.out" -RedirectStandardError "$r\browser-handoff-fixture.err" -Wait -PassThru;if($p.ExitCode){throw "browser handoff fixture failed: $($p.ExitCode)"};Write-Host 'PASS fixed official browser destination and explicit owner admission'
$p=Start-Process -FilePath "$r\official-release-layout-fixture.exe" -WindowStyle Hidden -RedirectStandardOutput "$r\official-release-layout-fixture.out" -RedirectStandardError "$r\official-release-layout-fixture.err" -Wait -PassThru;if($p.ExitCode){throw "official release layout fixture failed: $($p.ExitCode)"};Write-Host 'PASS 6400 exact dynamic browser/release row layouts'
$releaseRoot=Join-Path $r ('synthetic-official-release-'+[guid]::NewGuid().ToString('N'));$p=Start-Process -FilePath "$r\preview-official-release-fixture.exe" -ArgumentList ('"'+$releaseRoot+'"') -WindowStyle Hidden -RedirectStandardOutput "$r\preview-official-release-fixture.out" -RedirectStandardError "$r\preview-official-release-fixture.err" -Wait -PassThru;if($p.ExitCode){throw "official release actual blank fixture failed: $($p.ExitCode)"};Write-Host 'PASS actual hidden blank controller Close, exact readback, no navigation/profile deletion'
$sw=[Diagnostics.Stopwatch]::StartNew()
$p=Start-Process -FilePath "$r\DottyNativePreview.exe" -ArgumentList '--fixture' -WindowStyle Hidden -Wait -PassThru
$sw.Stop();Get-ChildItem -LiteralPath $r -Filter 'fixture-log-*.txt' | Sort-Object LastWriteTime | Select-Object -Last 3 | ForEach-Object {Get-Content -LiteralPath $_.FullName}
Write-Host "Full hidden fixture exit=$($p.ExitCode) elapsed=$($sw.Elapsed.TotalSeconds)"
if($p.ExitCode){throw 'Hidden regression proof failed'}