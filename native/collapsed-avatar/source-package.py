import hashlib,json,zipfile
from pathlib import Path
root=Path(__file__).parent
files=['generate_grid.py','raster-kernel.blood','source-assets/avatar.html','source-assets/avatar.css','prototype/package.blood','layered_transport.hpp','layered_transport.cpp','collapsed_host.hpp','collapsed_host.cpp','collapsed_test.cpp','compare_native.py','build-test.ps1','NATIVE-COLLAPSED.md','source-package.py']
manifest={'kind':'source-only','archive_contains_runtime':False,'files':{f:hashlib.sha256((root/f).read_bytes()).hexdigest() for f in files}}
(root/'source-manifest.json').write_text(json.dumps(manifest,indent=2),encoding='utf-8')
with zipfile.ZipFile(root/'native-collapsed-source.zip','w',zipfile.ZIP_DEFLATED) as z:
 for f in files+['source-manifest.json']:z.write(root/f,f)
 print(len(z.namelist()),'source-only entries')
