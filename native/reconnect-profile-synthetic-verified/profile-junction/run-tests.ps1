param([Parameter(Mandatory=$true)][string]$VerifiedPinSource,[Parameter(Mandatory=$true)][string]$VerifiedPinBuild,[Parameter(Mandatory=$true)][string]$BuildDirectory,[string]$Vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207',[string]$SdkVersion='10.0.26100.0')
$ErrorActionPreference='Stop';$env:BLOOD_JOBS='1';$BuildDirectory=[IO.Path]::GetFullPath($BuildDirectory)
if((Test-Path -LiteralPath $BuildDirectory) -or (Split-Path $BuildDirectory -Leaf)-notlike 'agent-docs-reconnect-profile-junction-build*'){throw 'Fresh fixture root required'}
foreach($f in @('official-profile-pin.c','official-profile-pin.fragment.c')){if((Get-FileHash -LiteralPath "$VerifiedPinSource/$f").Hash-ne (Get-FileHash -LiteralPath "$VerifiedPinBuild/$f").Hash){throw 'Verified adapter source mismatch'}}
if((Get-FileHash -LiteralPath "$VerifiedPinSource/official-profile-pin.fragment.c").Hash-ne 'CDCBB477A4461A929A98C65A7527B779DB8EE624D692E3EBE5959CCC5B0CC518'){throw 'Wrong PASS24 static adapter source'}
if((Get-FileHash -LiteralPath "$VerifiedPinBuild/official-profile-pin.obj").Hash-ne '68906160CC5C2B93470703D0D54400C04B045FF6CB48298539515744E6881384'){throw 'Verified adapter object hash mismatch'}
New-Item -ItemType Directory -Path $BuildDirectory|Out-Null;Copy-Item -LiteralPath "$VerifiedPinBuild/official-profile-pin.obj" -Destination $BuildDirectory;Copy-Item -LiteralPath "$PSScriptRoot/official-profile-junction-fixture.cpp" -Destination $BuildDirectory
$sdk=Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Windows Kits/10';$inc="$sdk/Include/$SdkVersion";$lib="$sdk/Lib/$SdkVersion";$env:PATH="$Vc\bin\Hostx64\x64;"+$env:PATH;$env:INCLUDE="$Vc\include;$inc\ucrt;$inc\shared;$inc\um";$env:LIB="$Vc\lib\x64;$lib\ucrt\x64;$lib\um\x64"
Push-Location $BuildDirectory
try{
 & clang-cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD official-profile-junction-fixture.cpp /Foofficial-profile-junction-fixture.obj /Feofficial-profile-junction-fixture.exe /link official-profile-pin.obj kernel32.lib ntdll.lib advapi32.lib
 if($LASTEXITCODE){throw 'compile synthetic junction fixture'}
 python -c "import subprocess,sys; r=subprocess.run(['official-profile-junction-fixture.exe'],creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,text=True,timeout=30); print(r.stdout); print(r.stderr); sys.exit(r.returncode)"
 if($LASTEXITCODE-eq 77){throw 'Reparse gate NOT VERIFIED; no privilege retry'}elseif($LASTEXITCODE){throw 'synthetic junction fixture failed'}
}finally{Pop-Location}
