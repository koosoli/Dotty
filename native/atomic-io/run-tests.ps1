param(
  [Parameter(Mandatory=$true)][string]$Blood,
  [Parameter(Mandatory=$true)][string]$BuildDirectory,
  [string]$SdkVersion='10.0.26100.0'
)
$ErrorActionPreference='Stop'
$env:BLOOD_JOBS='1'
$Blood=(Resolve-Path -LiteralPath $Blood).Path
# Must be a fresh, dedicated ignored build folder. No project/user/profile files.
if(Test-Path -LiteralPath $BuildDirectory){throw 'Choose a new disposable build folder'}
$source=$PSScriptRoot
$BuildDirectory=[IO.Path]::GetFullPath($BuildDirectory)
New-Item -ItemType Directory -Path "$BuildDirectory/prototype","$BuildDirectory/fixtures" | Out-Null
foreach($f in @('prototype/adapter.c','prototype/main.blood','prototype/package.blood','test_atomic.py','test_atomic_blood.py','trusted_host_reference.py','test_trusted_host.py','default_host_reference.py','test_default_host.py','test_default_blood.py','project_read_reference.py','test_project_read.py','test_project_blood.py','project-preview-reference.cjs','test_project_preview.cjs','test_project_preview.py','test_bound_output.py','test_bound_blood.py')){
  Copy-Item -LiteralPath "$source/$f" -Destination "$BuildDirectory/$f"
}
function Assert-Exit { if($LASTEXITCODE -ne 0){throw "Native tool failed: $LASTEXITCODE"} }
$kit=Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Windows Kits/10'
$inc=Join-Path $kit "Include/$SdkVersion"; $lib=Join-Path $kit "Lib/$SdkVersion"
Push-Location $BuildDirectory
try {
  & clang-cl /nologo /c /Od /GS- /clang:-ffreestanding /clang:-fno-builtin /clang:-std=gnu17 "/I$inc/um" "/I$inc/shared" "/I$inc/ucrt" /Foadapter.obj prototype/adapter.c
  Assert-Exit
  & lld-link /dll /noentry /nodefaultlib /out:adapter.dll adapter.obj "/libpath:$lib/um/x64" kernel32.lib ntdll.lib
  Assert-Exit
  python test_atomic.py; Assert-Exit
  python test_trusted_host.py; Assert-Exit
  python test_default_host.py; Assert-Exit
  python test_project_read.py; Assert-Exit
  python test_project_preview.py; Assert-Exit
  python test_bound_output.py; Assert-Exit
  Push-Location prototype
  try {
    & $Blood --db "$BuildDirectory/db" check; Assert-Exit
    & $Blood --db "$BuildDirectory/db" test --engine native; Assert-Exit
    & $Blood --db "$BuildDirectory/db" lint; Assert-Exit
    & $Blood --db "$BuildDirectory/db" build --release --emit cdylib --emit-header "$BuildDirectory/atomicprobe.h" -o "$BuildDirectory/atomicprobe.dll"; Assert-Exit
  }finally{Pop-Location}
  python test_atomic_blood.py; Assert-Exit
  python test_default_blood.py; Assert-Exit
  python test_project_blood.py; Assert-Exit
  python test_bound_blood.py; Assert-Exit
}finally{Pop-Location}
