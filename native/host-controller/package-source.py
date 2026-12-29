from pathlib import Path
import json,zipfile,hashlib
root=Path(__file__).parent
files=list((root/'bridge').iterdir())+list((root/'prototype').glob('*.blood'))+list((root/'fixture').glob('*.cjs'))+[p for p in (root/'app').rglob('*') if p.is_file()]
files += [root/f for f in ('layered_transport.hpp','layered_transport.cpp','interaction.hpp','interaction.cpp','gesture_service.hpp','gesture_service.cpp','host_controller.hpp','host_controller.cpp','controller-test.cpp','prepare.py','verify-frame-assets.py','build-test.ps1','NATIVE-HOST-CONTROLLER.md','package-source.py')]
(root/'source-manifest.json').write_text(json.dumps({p.relative_to(root).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in files},indent=2),encoding='utf-8')
with zipfile.ZipFile(root/'native-host-controller-source.zip','w',zipfile.ZIP_DEFLATED) as z:
 for p in files+[root/'source-manifest.json']:z.write(p,p.relative_to(root).as_posix())
for folder,out in [('frames','native-host-controller-assets.zip'),('reference','native-host-controller-test-oracles.zip')]:
 with zipfile.ZipFile(root/out,'w',zipfile.ZIP_DEFLATED) as z:
  for p in (root/folder).iterdir():z.write(p,p.relative_to(root).as_posix())
