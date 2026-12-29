from pathlib import Path
import hashlib,json,sys
root,binding=map(Path,sys.argv[1:]);m=json.loads((root/'fixture-pair-provenance.json').read_text());b=json.loads(binding.read_text());H=lambda x:hashlib.sha256(x.read_bytes()).hexdigest();assert b['schema']=='dotty-243-shortcut-paired-binding-v1' and m['route_enabled'] is False and b['route_enabled'] is False;role=b['roles'][m['role']];assert role['directory']==root.name and H(root/'fixture-pair-provenance.json')==role['provenance_sha256'] and m['assets']==role['assets']
for n,sha in m['files'].items():
 p=root/n;assert p.is_file() and not p.is_symlink() and p.resolve()==p.absolute() and not (getattr(p.lstat(),'st_file_attributes',0)&0x400) and p.stat().st_nlink==1 and p.stat().st_size<=32*1024*1024 and H(p)==sha,(n,'source drift')
assert m['files']['runtime-core.dll']==b['runtime'] and m['files']['preview-main.cpp']==m['base_main'] and m['files']['local-ui-script.h']==m['local_source']['local-ui-script.h'];print('PASS exact paired fixture source provenance',m['role'])
