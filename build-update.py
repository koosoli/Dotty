from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import json, hashlib, subprocess, sys
root=Path(__file__).resolve().parent
ver=json.loads((root/'app/package.json').read_text())['version']
if sys.platform=='win32': subprocess.run([sys.executable,str(root/'build-hotkey.py')],check=True)
chord_exe=root/'toolchain'/'hotkey'/'dotty-chord.exe'
out=root/'dist';out.mkdir(exist_ok=True)
update=out/f'Dotty-{ver}-update.zip'
with ZipFile(update,'w',ZIP_DEFLATED) as z:
 for p in (root/'app').rglob('*'):
  if p.is_file() and 'tests' not in p.parts and 'node_modules' not in p.parts:z.write(p,'resources/app/'+str(p.relative_to(root/'app')))
 if chord_exe.is_file(): z.write(chord_exe,'resources/app/dotty-chord.exe')
 z.write(root/'README.md','README.txt')
 for f in ('LICENSE','NOTICE','CHANGELOG.md'): z.write(root/f,f)
 for f in (root/'licenses').glob('*'): z.write(f,'licenses/'+f.name)
source=out/f'Dotty-{ver}-source.zip'
with ZipFile(source,'w',ZIP_DEFLATED) as z:
 for p in [root/'TODO.md',root/'speech/player.cpp',root/'tools/diagnostics.cjs',root/'README.md',root/'LICENSE',root/'NOTICE',root/'CHANGELOG.md',root/'RELEASING.md',root/'.gitignore',root/'build-update.py',root/'build-windows.py',root/'build-hotkey.py',root/'hotkey/chord.cpp',*sorted((root/'docs').rglob('*')),*sorted((root/'licenses').rglob('*')),*sorted((root/'.github').rglob('*')),*sorted((root/'prototype').rglob('*')),*sorted((root/'app').rglob('*'))]:
  if p.is_file() and 'node_modules' not in p.parts:z.write(p,'dotty/'+str(p.relative_to(root)))
for p in [update,source]:
 with ZipFile(p) as z:assert z.testzip() is None
 print(p.name,p.stat().st_size,hashlib.sha256(p.read_bytes()).hexdigest())
