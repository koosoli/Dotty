from pathlib import Path
import hashlib,json,sys
r=Path(sys.argv[1]).resolve();m=json.loads((r/'fixture-warm-owner-provenance.json').read_text());H=lambda x:hashlib.sha256(x.read_bytes()).hexdigest()
assert m['schema']=='dotty-243-warm-owner-hidden-source-fixture-v1' and m['production_enabled'] is False
for n,sha in m['files'].items():
 p=r/n;assert p.is_file() and not p.is_symlink() and p.resolve()==p.absolute() and not (getattr(p.lstat(),'st_file_attributes',0)&0x400) and p.stat().st_nlink==1 and p.stat().st_size<=32*1024*1024 and H(p)==sha,(n,'source drift')
assert H(r/'connected-idle-assets/manifest.json')==m['current_atlas_sha256']=='19713a160790790821594ff62ddd2e42d98f2dee5e3a3f030d7501cd053df4ff' and H(r/'preview-ui-assets/avatar.js')==m['base_avatar_sha256']=='b9421528336d1d9dc554c3349bc3ceb228791cb07c24c7a58ede18768bbd9b87' and H(r/'runtime-core.dll')==m['runtime_sha256'] and H(r/'connected-source-binding.generated.hpp')==m['generated_fixture_binding_sha256'];assert 'productionEnabled=false;' in (r/'connected-source-binding.generated.hpp').read_text();print('PASS exact 243 warm-owner source and current atlas provenance; production disabled')
