from pathlib import Path
import json,hashlib
root=Path(__file__).parent
manifest=json.loads((root/'frames/manifest.json').read_text())
actual={p.relative_to(root/'app').as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in (root/'app').rglob('*') if p.is_file()}
assert actual==manifest['source_sha256'],'source assets changed'
assert hashlib.sha256(json.dumps(actual,sort_keys=True,separators=(',',':')).encode()).hexdigest()==manifest['source_digest']
for name,digest in manifest['frame_sha256'].items():
 assert Path(name).name==name and '..' not in name
 assert hashlib.sha256((root/'frames'/name).read_bytes()).hexdigest()==digest,name
assert {p.name for p in (root/'frames').iterdir() if p.is_file()}==set(manifest['frame_sha256'])|{'manifest.json'}
print(len(manifest['frame_sha256']),'source-generated frame asset hashes verified')
