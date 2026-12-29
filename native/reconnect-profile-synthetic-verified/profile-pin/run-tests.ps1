param([Parameter(Mandatory=$true)][string]$BaseSource,[Parameter(Mandatory=$true)][string]$BuildDirectory,[ValidateSet('prepare','compile')][string]$Mode='prepare',[string]$Vc='D:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207',[string]$SdkVersion='10.0.26100.0')
$ErrorActionPreference='Stop';$env:BLOOD_JOBS='1'
$BuildDirectory=[IO.Path]::GetFullPath($BuildDirectory);if((Split-Path $BuildDirectory -Leaf)-notlike 'agent-docs-reconnect-profile-scope-build*'){throw 'Invalid fixture root'}
if($Mode-eq 'prepare'){
 if(Test-Path -LiteralPath $BuildDirectory){throw 'Fresh fixture root required'};New-Item -ItemType Directory -Path $BuildDirectory|Out-Null
 foreach($f in @('adapter.c','private-settings.c','preview-app-root.c')){Copy-Item -LiteralPath "$BaseSource/$f" -Destination $BuildDirectory};foreach($f in @('official-profile-pin.fragment.c','official-profile-pin.c','official-profile-pin-fixture.cpp')){Copy-Item -LiteralPath "$PSScriptRoot/$f" -Destination $BuildDirectory};Write-Output 'Source prepared only';return
}
 if(!(Test-Path -LiteralPath "$BuildDirectory/official-profile-pin-fixture.cpp") -or (Test-Path -LiteralPath "$BuildDirectory/profile-pin-fixtures")){throw 'Invalid or already used fixture root'}
$sdk=Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Windows Kits/10';$inc="$sdk/Include/$SdkVersion";$lib="$sdk/Lib/$SdkVersion";$env:PATH="$Vc\bin\Hostx64\x64;"+$env:PATH;$env:INCLUDE="$Vc\include;$inc\ucrt;$inc\shared;$inc\um";$env:LIB="$Vc\lib\x64;$lib\ucrt\x64;$lib\um\x64"
Push-Location $BuildDirectory
try{
 & clang-cl /nologo /c /Od /MD /GS- /DAPI= /clang:-ffreestanding /clang:-fno-builtin /clang:-std=gnu17 official-profile-pin.c /Foofficial-profile-pin.obj
 if($LASTEXITCODE){throw 'static test adapter compile'}
 & clang-cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD official-profile-pin-fixture.cpp /Foofficial-profile-pin-fixture.obj /Feofficial-profile-pin-fixture.exe /link official-profile-pin.obj kernel32.lib ntdll.lib advapi32.lib
 if($LASTEXITCODE){throw 'synthetic pin fixture compile'}
 python -c "import subprocess; r=subprocess.run(['official-profile-pin-fixture.exe'],creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,text=True,timeout=30); print(r.stdout); print(r.stderr); assert r.returncode==0,r.returncode"
 if($LASTEXITCODE){throw 'synthetic pin fixture'}
}finally{Pop-Location}
