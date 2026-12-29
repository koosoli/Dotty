from pathlib import Path
import os, shutil, subprocess
root = Path(__file__).resolve().parent
def build_hotkey():
    sdk_root=Path(os.environ.get('ProgramFiles(x86)',r'C:\Program Files (x86)'))/'Windows Kits'/'10'
    versions=sorted((sdk_root/'Include').iterdir(),key=lambda x:tuple(int(y) for y in x.name.split('.')) if all(y.isdigit() for y in x.name.split('.')) else (0,),reverse=True)
    sdk=next(v for v in versions if (v/'um'/'windows.h').is_file() and (sdk_root/'Lib'/v.name/'um'/'x64'/'user32.lib').is_file())
    clang=shutil.which('clang-cl');link=shutil.which('lld-link')
    if not clang or not link: raise RuntimeError('clang-cl and lld-link must be installed')
    out=root/'toolchain'/'hotkey';out.mkdir(parents=True,exist_ok=True)
    obj=out/'chord.obj';exe=out/'dotty-chord.exe'
    include=[f'/I{sdk/x}' for x in ('um','shared','ucrt')]
    subprocess.run([clang,'/nologo','/c','/O2','/GS-','/GR-','/Zl','/clang:-ffreestanding','/clang:-fno-builtin',*include,'/Fo'+str(obj),str(root/'hotkey'/'chord.cpp')],check=True)
    subprocess.run([link,'/nologo','/entry:entry','/subsystem:console','/nodefaultlib','/machine:x64','/out:'+str(exe),'/libpath:'+str(sdk_root/'Lib'/sdk.name/'um'/'x64'),str(obj),'user32.lib','kernel32.lib'],check=True)
    subprocess.run([str(exe),'--self-test'],check=True,creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0))
    return exe
if __name__=='__main__': print(build_hotkey())
