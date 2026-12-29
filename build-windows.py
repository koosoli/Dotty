from pathlib import Path
import hashlib, shutil, tempfile, zipfile, urllib.request, json, subprocess, sys
from runpy import run_path

root = Path(__file__).resolve().parent
version = '45.8.2'
appver = json.loads((root/'app'/'package.json').read_text())['version']
name = f'electron-v{version}-win32-x64.zip'
base = f'https://github.com/electron/electron/releases/download/v{version}'
cache = root / 'toolchain' / 'electron'
cache.mkdir(parents=True, exist_ok=True)
for filename in ('SHASUMS256.txt', name):
    p = cache / filename
    if not p.exists():
        urllib.request.urlretrieve(f'{base}/{filename}', p)
expected = next(line.split()[0] for line in (cache/'SHASUMS256.txt').read_text().splitlines() if line.split()[-1].lstrip('*') == name)
with (cache/name).open('rb') as f: actual = hashlib.file_digest(f,'sha256').hexdigest()
pinned = '995589212d0daceb6e37e828dcc565765c343aba9bf2b7acbc4f912c8b1be3b3'
if expected != pinned or actual != pinned:
    raise ValueError('Electron 45.8.2 archive or checksum differs from the verified Windows build')
subprocess.run([sys.executable,str(root/'build-hotkey.py')],check=True)
chord_exe=root/'toolchain'/'hotkey'/'dotty-chord.exe'
sapi_artifacts=run_path(str(root/'build-sapi.py'))['build_sapi'](root)
sapi_names={'dotty-sapi-list.exe','dotty-sapi-list.integrity.json'}
opaque=run_path(str(root/'build-opaque-png.py'))
opaque_artifacts=opaque['worker_artifacts'](root)
opaque_names={opaque['NAME']}
helper_names=sapi_names|opaque_names
out = root/'dist'
out.mkdir(exist_ok=True)
with tempfile.TemporaryDirectory(dir=out) as directory:
    package = Path(directory)/'Dotty'
    package.mkdir()
    with zipfile.ZipFile(cache/name) as z:
        for file in z.infolist():
            target = (package/file.filename).resolve()
            assert target.is_relative_to(package.resolve()), 'Unsafe archive path'
        z.extractall(package)
    (package/'electron.exe').rename(package/'Dotty.exe')
    (package/'resources'/'default_app.asar').unlink(missing_ok=True)
    shutil.copytree(root/'app', package/'resources'/'app', ignore=shutil.ignore_patterns('tests','node_modules','*.log',*helper_names))
    shutil.copy2(chord_exe,package/'resources'/'app'/'dotty-chord.exe')
    for artifact in (*sapi_artifacts,*opaque_artifacts):
        shutil.copy2(artifact,package/'resources'/'app'/artifact.name)
    shutil.copy2(root/'README.md', package/'README.txt')
    for notice in ('LICENSE','NOTICE','CHANGELOG.md'):
        shutil.copy2(root/notice,package/notice)
    shutil.copytree(root/'licenses',package/'licenses',dirs_exist_ok=True)
    output=out/f'Dotty-{appver}-win-x64.zip'
    with zipfile.ZipFile(output,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=3) as z:
        for p in sorted(package.rglob('*')):
            if p.is_file(): z.write(p, p.relative_to(package.parent))
    with zipfile.ZipFile(output) as z:
        assert 'Dotty/Dotty.exe' in z.namelist()
        assert 'Dotty/resources/app/dotty-core.wasm' in z.namelist()
        assert all(('Dotty/resources/app/'+n in z.namelist()) == bool(sapi_artifacts) for n in sapi_names)
        opaque['validate_packaged'](z,'Dotty/resources/app/'+opaque['NAME'],opaque_artifacts)
        assert z.testzip() is None
    with output.open('rb') as f: digest=hashlib.file_digest(f,'sha256').hexdigest()
    (out/f'Dotty-{appver}-SHA256SUMS.txt').write_text(f'{digest}  {output.name}\n')
    print(output.name,output.stat().st_size,digest)
source=out/f'Dotty-{appver}-source.zip'
with zipfile.ZipFile(source,'w',zipfile.ZIP_DEFLATED) as z:
    for p in [root/'TODO.md',root/'speech/player.cpp',root/'tools/diagnostics.cjs',root/'tools/benchmark-core.cjs',root/'tools/benchmark-xlsx.cjs',root/'tools/benchmark-pptx.cjs',root/'tools/benchmark-document-text.cjs',root/'tools/benchmark-patch-preview.cjs',root/'tools/benchmark-scene.cjs',root/'tools/benchmark-speech.cjs',root/'tools/install-tested.ps1',root/'tools/benchmark-build.ps1',root/'tools/visual-parity.py',root/'README.md',root/'LICENSE',root/'NOTICE',root/'CHANGELOG.md',root/'RELEASING.md',root/'.gitignore',root/'.gitattributes',root/'build-windows.py',root/'build-update.py',root/'build-hotkey.py',root/'hotkey/chord.cpp',root/'build-sapi.py',*opaque['source_files'](root),root/'speech/sapi/package.blood',root/'speech/sapi/main.blood',root/'speech/sapi/sapi_list.c',root/'tools/benchmark-sapi.cjs',root/'tools/benchmark-session.cjs',*sorted((root/'prototype').rglob('*')),*sorted((root/'app').rglob('*')),*sorted((root/'docs').rglob('*')),*sorted((root/'licenses').rglob('*')),*sorted((root/'.github').rglob('*'))]:
        if p.is_file() and 'node_modules' not in p.parts and p.name not in helper_names: z.write(p, 'dotty/'+str(p.relative_to(root)))
with zipfile.ZipFile(source) as z: assert z.testzip() is None
print(source.name,source.stat().st_size)

# Small replacement archive for anyone who already has the portable runtime.
patch=out/f'Dotty-{appver}-update.zip'
with zipfile.ZipFile(patch,'w',zipfile.ZIP_DEFLATED) as z:
    for p in (root/'app').rglob('*'):
        if p.is_file() and 'tests' not in p.parts and p.name not in helper_names: z.write(p,'resources/app/'+str(p.relative_to(root/'app')))
    z.write(chord_exe,'resources/app/dotty-chord.exe')
    for artifact in (*sapi_artifacts,*opaque_artifacts): z.write(artifact,'resources/app/'+artifact.name)
    z.write(root/'README.md','README.txt')
    for f in ('LICENSE','NOTICE','CHANGELOG.md'): z.write(root/f,f)
    for f in (root/'licenses').glob('*'): z.write(f,'licenses/'+f.name)
with zipfile.ZipFile(patch) as z:
    assert z.testzip() is None
    assert all(('resources/app/'+n in z.namelist()) == bool(sapi_artifacts) for n in sapi_names)
    opaque['validate_packaged'](z,'resources/app/'+opaque['NAME'],opaque_artifacts)
print(patch.name,patch.stat().st_size)

# SHA-256 for all release archives, not just the portable runtime.
sums=out/f'Dotty-{appver}-SHA256SUMS.txt'
sums.write_text(''.join(f'{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.name}\n' for p in (output,patch,source)))
