from pathlib import Path
import json,zipfile,hashlib
root=Path(__file__).parent
files=[p for p in (root/'app').rglob('*') if p.is_file()]
files+=list((root/'fixture').glob('*.cjs'))+list((root/'prototype').glob('*.blood'))
files += [root/f for f in ('prepare.py','analyze.py','analyze_refined.py','compare-runs.py','layered_transport.hpp','layered_transport.cpp','native_test.cpp','build-test.ps1','NATIVE-DYNAMIC.md','package-source.py')]
(root/'source-manifest.json').write_text(json.dumps({p.relative_to(root).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in files},indent=2),encoding='utf-8')
with zipfile.ZipFile(root/'native-dynamic-source.zip','w',zipfile.ZIP_DEFLATED) as z:
 for p in files+[root/'source-manifest.json']:z.write(p,p.relative_to(root).as_posix())
with zipfile.ZipFile(root/'dynamic-source-layers.zip','w',zipfile.ZIP_DEFLATED) as z:
 for p in (root/'layers').iterdir():z.write(p,p.relative_to(root).as_posix())
print('Source package excludes runtime/profile/generated layer data/full references; layer package excludes full references')
