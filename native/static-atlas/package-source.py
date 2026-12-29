from pathlib import Path
import zipfile,hashlib,json
root=Path(__file__).parent
files=[p for p in (root/'app').rglob('*') if p.is_file()]
files+=list((root/'fixture').glob('*.cjs'))
files += [root/'native'/f for f in ('generate_grid.py','raster-kernel.blood','source-assets/avatar.html','source-assets/avatar.css','prototype/package.blood','layered_transport.hpp','layered_transport.cpp','collapsed_host.hpp','collapsed_host.cpp','collapsed_test.cpp','compare_native.py','build-test.ps1','atlas_host.hpp','atlas_host.cpp','atlas_test.cpp')]
files += [root/f for f in ('generate_atlas.py','compare_earlier.py','build-atlas.ps1','NATIVE-STATIC-ATLAS.md','package-source.py')]
manifest={p.relative_to(root).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in files}
(root/'source-manifest.json').write_text(json.dumps(manifest,indent=2),encoding='utf-8')
with zipfile.ZipFile(root/'native-atlas-source.zip','w',zipfile.ZIP_DEFLATED) as z:
 for p in files+[root/'source-manifest.json']:z.write(p,p.relative_to(root).as_posix())
 print(len(z.namelist()),'source entries', (root/'native-atlas-source.zip').stat().st_size,'bytes')
# Data-only atlas package, no full-rendered oracle images.
with zipfile.ZipFile(root/'atlas-generated-layers.zip','w',zipfile.ZIP_DEFLATED) as z:
 for p in (root/'atlas').iterdir():z.write(p,p.relative_to(root).as_posix())
print('generated atlas data package', (root/'atlas-generated-layers.zip').stat().st_size,'bytes')
