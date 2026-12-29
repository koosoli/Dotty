"""Synthetic local source fixture proof: exact copied and generated files only.
No device/profile/browser access; no compiler/launch from this verifier.
"""
from pathlib import Path
import argparse,hashlib,json,stat
ap=argparse.ArgumentParser();ap.add_argument('candidate',type=Path);ap.add_argument('binding',type=Path);a=ap.parse_args();root=a.candidate.resolve();m=json.loads((root/'fixture-source-provenance.json').read_text());b=json.loads(a.binding.read_text());assert m['schema']=='dotty-isolated-current-source-fixture-v1' and m['route_enabled'] is False
H=lambda f:hashlib.sha256(f.read_bytes()).hexdigest()
for name,sha in m['files'].items():
 p=root/name;assert p.is_file() and not p.is_symlink() and p.resolve()==p.absolute() and not (getattr(p.lstat(),'st_file_attributes',0)&0x400) and p.stat().st_nlink==1 and p.stat().st_size<=32*1024*1024 and H(p)==sha,(name,'fixture source drift')
assert m['base_local_source']==b['local_source_sha256'] and m['files']['local-ui-script.h']==b['bootstrap_sha256']
assert m['files']['runtime-core.dll']==b.get('runtime_dll_sha256',b.get('runtime100_dll_sha256'))
assert m['files']['settings-panel-capabilities.hpp']==b['settings_capability_sha256']
print('PASS exact isolated fixture source provenance; route disabled')
