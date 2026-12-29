from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import json, hashlib, subprocess, sys
from runpy import run_path
root=Path(__file__).resolve().parent
ver=json.loads((root/'app/package.json').read_text())['version']
if sys.platform=='win32': subprocess.run([sys.executable,str(root/'build-hotkey.py')],check=True)
chord_exe=root/'toolchain'/'hotkey'/'dotty-chord.exe'
sapi_artifacts=run_path(str(root/'build-sapi.py'))['build_sapi'](root) if sys.platform=='win32' else ()
sapi_names={'dotty-sapi-list.exe','dotty-sapi-list.integrity.json'}
opaque=run_path(str(root/'build-opaque-png.py'))
opaque_artifacts=opaque['worker_artifacts'](root)
opaque_names={opaque['NAME']}
helper_names=sapi_names|opaque_names
out=root/'dist';out.mkdir(exist_ok=True)
update=out/f'Dotty-{ver}-update.zip'
with ZipFile(update,'w',ZIP_DEFLATED) as z:
 for p in (root/'app').rglob('*'):
  if p.is_file() and 'tests' not in p.parts and 'node_modules' not in p.parts and p.name not in helper_names:z.write(p,'resources/app/'+str(p.relative_to(root/'app')))
 if chord_exe.is_file(): z.write(chord_exe,'resources/app/dotty-chord.exe')
 for artifact in (*sapi_artifacts,*opaque_artifacts):z.write(artifact,'resources/app/'+artifact.name)
 z.write(root/'README.md','README.txt')
 for f in ('LICENSE','NOTICE','CHANGELOG.md'): z.write(root/f,f)
 for f in (root/'licenses').glob('*'): z.write(f,'licenses/'+f.name)
source=out/f'Dotty-{ver}-source.zip'
with ZipFile(source,'w',ZIP_DEFLATED) as z:
 for p in [root/'TODO.md',root/'speech/player.cpp',root/'tools/diagnostics.cjs',root/'tools/benchmark-core.cjs',root/'tools/benchmark-build.ps1',root/'tools/benchmark-xlsx.cjs',root/'tools/benchmark-pptx.cjs',root/'tools/benchmark-document-text.cjs',root/'tools/benchmark-patch-preview.cjs',root/'tools/benchmark-scene.cjs',root/'tools/benchmark-speech.cjs',root/'tools/install-tested.ps1',root/'tools/visual-parity.py',root/'README.md',root/'LICENSE',root/'NOTICE',root/'CHANGELOG.md',root/'RELEASING.md',root/'.gitignore',root/'build-update.py',root/'build-windows.py',root/'build-hotkey.py',root/'hotkey/chord.cpp',root/'build-sapi.py',*opaque['source_files'](root),root/'speech/sapi/package.blood',root/'speech/sapi/main.blood',root/'speech/sapi/sapi_list.c',root/'tools/benchmark-sapi.cjs',root/'tools/benchmark-session.cjs',*sorted((root/'docs').rglob('*')),*sorted((root/'licenses').rglob('*')),*sorted((root/'.github').rglob('*')),*sorted((root/'prototype').rglob('*')),*sorted((root/'app').rglob('*'))]:
  if p.is_file() and 'node_modules' not in p.parts and p.name not in helper_names:z.write(p,'dotty/'+str(p.relative_to(root)))
for p in [update,source]:
 with ZipFile(p) as z:
  assert z.testzip() is None
  if p==update: assert all(('resources/app/'+n in z.namelist()) == bool(sapi_artifacts) for n in sapi_names)
  if p==update: opaque['validate_packaged'](z,'resources/app/'+opaque['NAME'],opaque_artifacts)
 print(p.name,p.stat().st_size,hashlib.sha256(p.read_bytes()).hexdigest())
