from pathlib import Path
import hashlib,json,sys
root,binding=map(Path,sys.argv[1:]);root=root.resolve();m=json.loads((root/'fixture-resource-provenance.json').read_text());b=json.loads(binding.read_text());H=lambda x:hashlib.sha256(x.read_bytes()).hexdigest()
assert m['schema']=='dotty-hidden-owner-resource-fixture-v1' and m['route_enabled'] is False and b['route_enabled'] is False and m['source_binding_sha256']==H(binding) and m['base_local_source']==b['local_source_sha256']
for n,sha in m['files'].items():
 p=root/n;assert p.is_file() and not p.is_symlink() and p.resolve()==p.absolute() and not (getattr(p.lstat(),'st_file_attributes',0)&0x400) and p.stat().st_nlink==1 and p.stat().st_size<=32*1024*1024 and H(p)==sha,(n,'source drift')
assert m['files']['runtime-core.dll']==b['runtime_dll_sha256'] and m['files']['local-ui-script.h']==b['bootstrap_sha256'] and m['files']['preview-main.cpp']==b['verified_241_main_sha256']
assert {f.relative_to(root/'preview-ui-assets').as_posix():H(f) for f in (root/'preview-ui-assets').rglob('*') if f.is_file()}==b['exact_source']
print('PASS exact 241 hidden local resource fixture provenance, production route disabled')
