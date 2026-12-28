# Windows x64. Run in PowerShell 7 with clang-cl, MSVC, SDK, Node and Blood 0.0.25.
param([string]$Blood = "blood.exe")
$ErrorActionPreference = "Stop"
$repo = Split-Path -Parent $PSScriptRoot
$work = "$repo\toolchain\blood-src"
$dst = "$work\apps\dottylite"
$env:BLOOD_DB = "$repo\toolchain\dotty-db"
function Confirm-NativeExit { if ($LASTEXITCODE -ne 0) { throw "Native build failed ($LASTEXITCODE)" } }
Push-Location $repo
try {
    if (!(Test-Path $work)) {
        git -c core.autocrlf=false clone --depth 1 --branch v0.0.25 --single-branch https://github.com/anomalyco/blood.git $work
        Confirm-NativeExit
    }
    if ((git -C $work rev-parse HEAD) -ne '427981f4d5a53da52eaa1f70b75170bd23c2de46') { throw "Unexpected Blood checkout" }
    if (!(Test-Path toolchain/wv2.zip)) {
        Invoke-WebRequest 'https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/1.0.2903.40/microsoft.web.webview2.1.0.2903.40.nupkg' -OutFile toolchain/wv2.zip
    }
    if ((Get-FileHash toolchain/wv2.zip).Hash -ne 'EF128016DD1E51C59178C827ED5B8AA3322C57AFA8675D930F8109505542AD74') { throw 'Unexpected WebView2 SDK' }
    Expand-Archive toolchain/wv2.zip toolchain/wv2 -Force
    $out = "$repo\dist"
    New-Item -ItemType Directory -Force $out,"$dst\lib","$work\apps\dotty_native_model" | Out-Null
    Copy-Item native/model/*.blood "$work\apps\dotty_native_model" -Force
    Copy-Item lightweight/*.blood $dst -Force
    node lightweight/bridge.cjs dist/scripts.h
    Confirm-NativeExit
    clang-cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD /LD /Idist /Itoolchain/wv2/build/native/include lightweight/windows.cpp "/Fo$out\windows.obj" /link windowsapp.lib user32.lib ole32.lib advapi32.lib toolchain/wv2/build/native/x64/WebView2LoaderStatic.lib "/OUT:$out\DottyWindows.dll" "/IMPLIB:$dst\lib\DottyWindows.lib"
    Confirm-NativeExit
    Set-Location $work
    & $Blood build dottylite.main -o "$out\DottyBlood.exe"
    Confirm-NativeExit
} finally { Pop-Location }
