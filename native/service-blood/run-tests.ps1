param([Parameter(Mandatory=$true)][string]$Blood,[Parameter(Mandatory=$true)][string]$Reference,[Parameter(Mandatory=$true)][string]$BuildDirectory,[string]$SdkVersion="10.0.26100.0")
$ErrorActionPreference='Stop'
$env:BLOOD_JOBS='1'
$Blood=(Resolve-Path -LiteralPath $Blood).Path
$Reference=(Resolve-Path -LiteralPath $Reference).Path
if(Test-Path -LiteralPath $BuildDirectory){throw 'Choose fresh ignored build directory'}
$BuildDirectory=[IO.Path]::GetFullPath($BuildDirectory)
New-Item -ItemType Directory -Path "$BuildDirectory/prototype" | Out-Null
foreach($f in @('prototype/main.blood','prototype/package.blood','pure_reference.py','native_state.py','test_service_blood.py','test_existing_service_parity.py','c_abi_smoke.c')){Copy-Item -LiteralPath "$PSScriptRoot/$f" -Destination "$BuildDirectory/$f"}
function Assert-Exit {if($LASTEXITCODE -ne 0){throw "Native tool failed: $LASTEXITCODE"}}
Push-Location "$BuildDirectory/prototype"
try{
 & $Blood --db "$BuildDirectory/db" check; Assert-Exit
 & $Blood --db "$BuildDirectory/db" test --engine native; Assert-Exit
 & $Blood --db "$BuildDirectory/db" lint; Assert-Exit
 & $Blood --db "$BuildDirectory/db" build --release --emit cdylib --emit-header "$BuildDirectory/serviceprobe.h" -o "$BuildDirectory/serviceprobe.dll"; Assert-Exit
}finally{Pop-Location}
python "$BuildDirectory/test_service_blood.py"; Assert-Exit
python "$BuildDirectory/test_existing_service_parity.py" "$Reference"; Assert-Exit

# Direct native C client smoke; no Python bridge in the compiled client.
Push-Location $BuildDirectory
try{
 $sdk=Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Windows Kits/10'
 $inc="$sdk/Include/$SdkVersion";$lib="$sdk/Lib/$SdkVersion"
 & clang-cl /nologo /c /Od /GS- /clang:-ffreestanding /clang:-fno-builtin "/I$inc/um" "/I$inc/shared" "/I$inc/ucrt" /Foc_abi_smoke.obj c_abi_smoke.c
 Assert-Exit
 & lld-link /entry:mainCRTStartup /subsystem:console /nodefaultlib /out:c_abi_smoke.exe c_abi_smoke.obj serviceprobe.lib "/libpath:$lib/um/x64" kernel32.lib
 Assert-Exit
 python -c "import subprocess; r=subprocess.run(['c_abi_smoke.exe'],creationflags=subprocess.CREATE_NO_WINDOW); assert r.returncode==0,r.returncode;print('PASS: direct compiled C host lifecycle, no Python API bridge')"
 Assert-Exit
}finally{Pop-Location}
