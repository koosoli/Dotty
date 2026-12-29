from pathlib import Path
import json,zipfile,hashlib
root=Path(__file__).parent
files=list((root/'bridge').iterdir())+list((root/'prototype').glob('*.blood'))
files += [root/f for f in ('geometry-reference.cjs','layered_transport.hpp','layered_transport.cpp','interaction.hpp','interaction.cpp','gesture_service.hpp','gesture_service.cpp','service-test.cpp','build-test.ps1','GESTURE-SERVICE.md','package-source.py')]
(root/'source-manifest.json').write_text(json.dumps({p.relative_to(root).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in files},indent=2),encoding='utf-8')
with zipfile.ZipFile(root/'native-gesture-service-source.zip','w',zipfile.ZIP_DEFLATED) as z:
 for p in files+[root/'source-manifest.json']:z.write(p,p.relative_to(root).as_posix())
with zipfile.ZipFile(root/'native-gesture-service-fixtures.zip','w',zipfile.ZIP_DEFLATED) as z:
 for p in (root/'maps').iterdir():z.write(p,p.relative_to(root).as_posix())
