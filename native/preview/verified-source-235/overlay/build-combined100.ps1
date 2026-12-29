param([Parameter(Mandatory=$true)][ValidateSet('stage','compile','verify')][string]$Mode)
$ErrorActionPreference='Stop'
$root='C:\Users\mail\OneDrive\Documents\Dotty-native-host-v2'
$base=Join-Path $root 'dist\agent-preview234-hop-fe6fc71ffc7142d6a4ebb6358b711d79'
$overlay=Join-Path $root 'dist\agent-post234-combined'
$r=Join-Path $root 'dist\agent-preview235-combined100'
$runtime=Join-Path $root 'dist\native-runtime-core-316c180a18a94c2795bfd629753ac58d'
function AssertHash($file,$sha){if((Get-FileHash -LiteralPath $file).Hash.ToLowerInvariant() -ne $sha){throw "Pinned input mismatch: $file"}}
AssertHash "$base\DottyNativePreview.exe" 'd0f38610e84230c704433e9ce0cc5ba992b02359285e0107d577f0e171803c69'
AssertHash "$runtime\runtime-core.dll" 'ee347c3216682a4d7c66684d1ef31fdec828cd722042fb300648b167677c8b4d'
if($Mode -eq 'stage'){
 if(Test-Path -LiteralPath $r){throw 'Fresh isolated output required; no overwrite'}
 New-Item -ItemType Directory -Path $r | Out-Null
 Get-ChildItem -LiteralPath $base -File | Where-Object Extension -in '.cpp','.hpp','.c','.h' | Copy-Item -Destination $r
 foreach($file in @('preview-state.json','preview-state-generic.json','synthetic-state.json','synthetic-presets.json','synthetic-png-url.txt')){Copy-Item -LiteralPath "$base\$file" -Destination $r}
 foreach($dir in @('atlas','ui-assets','preview-ui-assets','build')){Copy-Item -LiteralPath "$base\$dir" -Destination $r -Recurse}
 Get-ChildItem -LiteralPath $overlay -File | Where-Object Extension -in '.cpp','.hpp','.h','.js','.cjs' | Copy-Item -Destination $r -Force
 foreach($file in @('runtime-core.dll','runtime-core.h','runtime-core.lib','verified-runtime.json','runtime-source-manifest.json')){Copy-Item -LiteralPath "$runtime\$file" -Destination $r -Force}
 foreach($seed in @('preview-state.json','preview-state-generic.json')){$p="$r\$seed";$s=[IO.File]::ReadAllText($p);if(!$s.Contains('0.14.0-preview.2.3.4')){throw 'Wrong prior seed version'};[IO.File]::WriteAllText($p,$s.Replace('0.14.0-preview.2.3.4','0.14.0-preview.2.3.5'),[Text.UTF8Encoding]::new($false))}
 AssertHash "$r\ui-assets\avatar.js" '1a75994324711c92b3984b577b78e240303aa50f1cf8d04e48dedfa1a2ee3cc2'
 AssertHash "$r\preview-ui-assets\avatar.js" '1a75994324711c92b3984b577b78e240303aa50f1cf8d04e48dedfa1a2ee3cc2'
}
$bind=& python "$root\native\runtime-core\version_proof.py" verify-copy $runtime $r
if($LASTEXITCODE){throw 'Runtime binding verification failed'}
[IO.File]::WriteAllText("$r\runtime-binding.json",($bind -join "`n")+"`n",[Text.UTF8Encoding]::new($false))
if($Mode -eq 'stage'){Write-Host "Prepared staged source only: $r";return}
$vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207';$sdk='C:\Program Files (x86)\Windows Kits\10';$ver='10.0.26100.0';$wv='C:\Users\mail\OneDrive\Documents\Dotty\toolchain\wv2\build\native';$cl="$vc\bin\Hostx64\x64\cl.exe"
$env:PATH="$vc\bin\Hostx64\x64;"+$env:PATH
$env:INCLUDE="$vc\include;$sdk\Include\$ver\ucrt;$sdk\Include\$ver\shared;$sdk\Include\$ver\um;$sdk\Include\$ver\winrt;$sdk\Include\$ver\cppwinrt;$wv\include"
$env:LIB="$vc\lib\x64;$sdk\Lib\$ver\ucrt\x64;$sdk\Lib\$ver\um\x64"
$flags=@('/nologo','/std:c++20','/EHsc','/utf-8','/O1','/MD')
$libs=@('windowsapp.lib','ole32.lib','runtimeobject.lib','user32.lib','shell32.lib','advapi32.lib','gdi32.lib','bcrypt.lib','dcomp.lib','runtime-core.lib','kernel32.lib','ntdll.lib','crypt32.lib','windowscodecs.lib',"$wv\x64\WebView2LoaderStatic.lib")
function Build($name,[string[]]$compilerArgs){& $cl @compilerArgs 2>&1 | Out-File -LiteralPath "$r\build-$name.log" -Encoding utf8;if($LASTEXITCODE){Get-Content -LiteralPath "$r\build-$name.log" -Tail 30;throw "compile failed: $name"};Write-Host "PASS compile $name"}
Set-Location -LiteralPath $r
if($Mode -eq 'compile'){
 Build 'visual' ($flags+@('/c','preview_visual.cpp','/Fopreview_visual.obj'))
 Build 'visual-fixture' ($flags+@('/DDOTTY_VISUAL_TAP_FIXTURE','/c','preview_visual.cpp','/Fopreview-visual-fixture.obj'))
 Build 'interaction' ($flags+@('/c','interaction.cpp','/Fointeraction.obj'))
 Build 'layered' ($flags+@('/c','layered_transport.cpp','/Folayered_transport.obj'))
 Build 'wic' ($flags+@('/c','wic-codec.cpp','/Fowic-codec.obj'))
 & 'D:\Program Files\LLVM\bin\clang-cl.exe' /nologo /O1 /MD /utf-8 /c brain-root.c /Fobrain-root.obj 2>&1 | Out-File -LiteralPath "$r\build-brain.log" -Encoding utf8; if($LASTEXITCODE){throw "brain clang compile failed"}; Write-Host "PASS compile brain"
 Build 'main' ($flags+@('preview-main.cpp','preview_visual.obj','interaction.obj','layered_transport.obj','wic-codec.obj','brain-root.obj','/FeDottyNativePreview.exe','/link','/SUBSYSTEM:WINDOWS')+$libs)
 Build 'host-fixture' ($flags+@('preview-host-lifecycle-fixture.cpp','preview-visual-fixture.obj','interaction.obj','layered_transport.obj','wic-codec.obj','brain-root.obj','/Fepreview-host-lifecycle-fixture.exe','/link')+$libs)
 Build 'runtime-fixture' ($flags+@('runtime-local-panel-fixture.cpp','wic-codec.obj','/Feruntime-local-panel-fixture.exe','/link')+$libs)
 Build 'local-fixture' ($flags+@('preview-local-port-fixture.cpp','/Fepreview-local-port-fixture.exe','/link')+$libs)
 foreach($name in @('connection-guidance','receive-intent','heartbeat')){Build $name ($flags+@("$name-fixture.cpp","/Fe$name-fixture.exe",'/link')+$libs)}
 $proof=@{schema='dotty-native-preview-build-v1';status='compiled-only';host_sha256=(Get-FileHash -LiteralPath "$r\DottyNativePreview.exe").Hash.ToLowerInvariant();runtime_binding=($bind|ConvertFrom-Json)}
 [IO.File]::WriteAllText("$r\host-build-receipt.json",($proof|ConvertTo-Json -Depth 8)+"`n",[Text.UTF8Encoding]::new($false))
 Write-Host 'Compile phase complete; release compiler slot before hidden verification'
 return
}
foreach($name in @('connection-guidance','receive-intent','heartbeat')){ $p=Start-Process -FilePath "$r\$name-fixture.exe" -WindowStyle Hidden -RedirectStandardOutput "$r\$name-fixture.out" -RedirectStandardError "$r\$name-fixture.err" -Wait -PassThru;if($p.ExitCode){throw "$name fixture failed: $($p.ExitCode)"};Get-Content -LiteralPath "$r\$name-fixture.out"}
$sw=[Diagnostics.Stopwatch]::StartNew()
$p=Start-Process -FilePath "$r\DottyNativePreview.exe" -ArgumentList '--fixture' -WindowStyle Hidden -Wait -PassThru
$sw.Stop();Get-ChildItem -LiteralPath $r -Filter 'fixture-log-*.txt' | Sort-Object LastWriteTime | Select-Object -Last 3 | ForEach-Object {Get-Content -LiteralPath $_.FullName}
Write-Host "Full hidden fixture exit=$($p.ExitCode) elapsed=$($sw.Elapsed.TotalSeconds)"
if($p.ExitCode){throw 'Hidden regression proof failed'}