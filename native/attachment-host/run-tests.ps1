param(
 [Parameter(Mandatory=$true)][string]$Repo,
 [Parameter(Mandatory=$true)][string]$Runtime,
 [Parameter(Mandatory=$true)][string]$BloodToolchain,
 [Parameter(Mandatory=$true)][string]$DisabledPickerOracle,
 [Parameter(Mandatory=$true)][string]$DistDirectory,
 [string]$Vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207',
 [string]$SdkVersion='10.0.26100.0'
)
$ErrorActionPreference='Stop';$env:BLOOD_JOBS='1'
$Repo=(Resolve-Path -LiteralPath $Repo).Path;$Runtime=(Resolve-Path -LiteralPath $Runtime).Path;$DistDirectory=(Resolve-Path -LiteralPath $DistDirectory).Path
if((Split-Path $DistDirectory -Leaf) -ne 'dist'){throw 'Choose existing ignored dist parent'}
if((Get-FileHash -LiteralPath (Join-Path $BloodToolchain 'blood-0.0.26-windows-x86_64.zip') -Algorithm SHA256).Hash -ne '99CE754484151E748BB0A02D67C5E2889C25BA56F1B1A805A28BC4D96D3F3CBB'){throw 'Pinned compiler archive mismatch'}
$blood=Join-Path $BloodToolchain 'release/bin/blood.exe'
if((Get-FileHash -LiteralPath $blood -Algorithm SHA256).Hash -ne '580804F535EC219689EB722B37F3D7E0C6D2265040B2DC7744290341782568A4'){throw 'Pinned compiler mismatch'}
# Exact prior verified DISABLED oracle only. Never accept enabled picker.
if((Get-FileHash -LiteralPath $DisabledPickerOracle -Algorithm SHA256).Hash -ne '7218636410D63D9C7967261063389A6DDE752D6651B5AD3220B94029266E7BCF'){throw 'Disabled picker oracle mismatch'}
$build=Join-Path $DistDirectory ('agent-attachment-host-20261229-'+[Guid]::NewGuid().ToString('N'));New-Item -ItemType Directory -Path $build -ErrorAction Stop|Out-Null
foreach($f in @('attachment-host.hpp','attachment-host-fixture.cpp','selected-file-reader.cpp','selected-file-reader.hpp')){Copy-Item -LiteralPath (Join-Path $PSScriptRoot $f) -Destination $build}
foreach($f in @('native/picker/prototype/attachment-picker-wire.blood','native/export-service/native-export-service.hpp','native/wic-codec/wic-codec.cpp','native/wic-codec/wic-codec.h')){Copy-Item -LiteralPath (Join-Path $Repo $f) -Destination $build}
foreach($f in @('runtime-core.h','runtime-core.lib','runtime-core.dll')){Copy-Item -LiteralPath (Join-Path $Runtime $f) -Destination $build};Copy-Item -LiteralPath $DisabledPickerOracle -Destination (Join-Path $build 'picker-disabled.dll')
$proto=Join-Path $build 'wire-prototype';New-Item -ItemType Directory -Path $proto|Out-Null;Copy-Item -LiteralPath (Join-Path $build 'attachment-picker-wire.blood') -Destination (Join-Path $proto 'main.blood');Add-Content -LiteralPath (Join-Path $proto 'main.blood') -Value 'pub fn main() {}' -Encoding utf8
$manifest=@"
Package {
 name: "attachmentwire"
 version: "0.1.0"
 entry: "dottypicker.main"
 caps: []
 ffi: Ffi { symbols: ["dotty_attachment_picker_wire"] }
}
"@
Set-Content -LiteralPath (Join-Path $proto 'package.blood') -Value $manifest -Encoding utf8
Push-Location $proto
try{foreach($verb in 'check','test','lint'){& $blood --db "$build\wire-db" $verb;if($LASTEXITCODE){throw "Blood $verb failed"}};& $blood --db "$build\wire-db" build attachmentwire --emit cdylib --emit-header "$build\attachmentwire.h" -o "$build\attachmentwire.dll";if($LASTEXITCODE){throw 'native wire build'}}finally{Pop-Location}
$sdk=Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Windows Kits/10';$env:PATH="$Vc\bin\Hostx64\x64;"+$env:PATH;$env:INCLUDE="$Vc\include;$sdk\Include\$SdkVersion\ucrt;$sdk\Include\$SdkVersion\shared;$sdk\Include\$SdkVersion\um;$sdk\Include\$SdkVersion\winrt";$env:LIB="$Vc\lib\x64;$sdk\Lib\$SdkVersion\ucrt\x64;$sdk\Lib\$SdkVersion\um\x64"
Push-Location $build
try{
 # Compile-only selected OS file adapter. NEVER link or execute this object.
 & clang-cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD /c selected-file-reader.cpp /Foselected-file-reader.obj;if($LASTEXITCODE){throw 'compile-only selected file adapter'}
 & clang-cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD attachment-host-fixture.cpp wic-codec.cpp /Feattachment-host-fixture.exe /link runtime-core.lib bcrypt.lib normaliz.lib windowscodecs.lib ole32.lib oleaut32.lib;if($LASTEXITCODE){throw 'synthetic native fixture build'}
 $proc=Start-Process -FilePath (Join-Path $build 'attachment-host-fixture.exe') -WindowStyle Hidden -RedirectStandardOutput (Join-Path $build 'native.stdout.log') -RedirectStandardError (Join-Path $build 'native.stderr.log') -Wait -PassThru;Get-Content -LiteralPath (Join-Path $build 'native.stdout.log'),(Join-Path $build 'native.stderr.log');if($proc.ExitCode){throw 'synthetic fixture failed'};Write-Output $build
}finally{Pop-Location}
