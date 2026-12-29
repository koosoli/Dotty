"""Source-only exact 108 + one tested transfer export. No compiler invocation."""
from pathlib import Path
import argparse,hashlib,importlib.util,json,shutil
ap=argparse.ArgumentParser();ap.add_argument('base',type=Path);ap.add_argument('transfer',type=Path);ap.add_argument('version_proof',type=Path);ap.add_argument('out',type=Path);a=ap.parse_args();H=lambda f:hashlib.sha256(f.read_bytes()).hexdigest()
assert not a.out.exists();spec=importlib.util.spec_from_file_location('version_proof',a.version_proof);vp=importlib.util.module_from_spec(spec);spec.loader.exec_module(vp)
old,raw=vp.read_source(a.base);vp.verify_assembled(a.base/'prototype',old);receipt=json.loads((a.base/'verified-runtime.json').read_text());binding=receipt['runtime_binding'];assert receipt['verified_build_info'] and receipt['verified_fixture_suite'] and binding['export_count']==108 and len(old['exports'])==108 and binding['runtime_sha256']==H(a.base/'runtime-core.dll')=='dc3714c105e1fc08dd2baa6ef57fbba976bade170f79e8e0fc772618dfac3c29'
assert set(old['exports']).isdisjoint({'dotty_connected_idle_transfer'})
proof=json.loads((a.transfer/'standalone-proof.json').read_text());assert proof['direct_abi_cases_passed']==51680 and proof['zero_traps'] and proof['build_exit']==0
for name,h in proof['source_sha256'].items():assert H(a.transfer/name)==h
new=a.transfer/'connected-idle-transfer.blood';assert H(new)=='6cd38530a581ccfbb83140f893c2c76b949f09bf7505f13609cfbcd7025ed476'
a.out.mkdir();pkg=a.out/'prototype';pkg.mkdir()
for e in old['files']:
 f=a.base/'prototype'/e['name'];dst=pkg/e['name'];dst.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(f,dst);assert H(dst)==e['sha256']
shutil.copyfile(new,pkg/new.name);generators={'base-108/runtime-source-manifest.json':a.base/'runtime-source-manifest.json','base-108/verified-runtime.json':a.base/'verified-runtime.json','transfer101/standalone-proof.json':a.transfer/'standalone-proof.json','transfer101/verify-transfer.py':a.transfer/'verify-transfer.py','isolated/prepare-109.py':Path(__file__),'native/runtime-core/version_proof.py':a.version_proof};desc=vp.write_source_proof(pkg,a.out,generators);vp.verify_assembled(pkg,desc)
assert set(desc['exports'])==set(old['exports'])|{'dotty_connected_idle_transfer'} and len(desc['exports'])==109
assert all(e in desc['files'] for e in old['files']) and len(desc['files'])==len(old['files'])+1
(a.out/'added-source-manifest.json').write_text(json.dumps({'base108_runtime_sha256':binding['runtime_sha256'],'new_exports':['dotty_connected_idle_transfer'],'source_sha256':H(new),'expected_export_count':109,'standalone_cases':51680,'source_only':True,'compiled':False,'route_enabled':False},indent=2)+'\n');print('PASS immutable source108 + exactly one transfer export ->109; no compile',a.out)
