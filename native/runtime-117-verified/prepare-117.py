"""Append exact one pure u16 export to verified 116 source; no compile or host integration."""
from pathlib import Path
import sys,hashlib,json
if len(sys.argv)!=4: raise SystemExit('prepare-117.py Repo Verified116 Output')
root,base,out=map(lambda x:Path(x).resolve(),sys.argv[1:])
sys.path.insert(0,str(root/'native/runtime-core'))
import version_proof as v
p=Path(__file__).resolve().parent
assert out.parent==root/'dist' and out.name.startswith('native-runtime-core-') and not out.exists()
assert base.parent==root/'dist' and base.name=='native-runtime-core-2aca4747d9c14aed999b3a55cb61e140'
binding=v.validated_runtime(base)
assert binding['export_count']==116 and binding['source_build_id']=='f131784a8c717c4764a312caf14b9766075b11755bfb372e87e8406b31de4f06' and binding['runtime_sha256']=='b0d8786265cccb4a3de77a8fa993b93215f5e4590be443d7021c3c29a4a07797'
desc,_=v.read_source(base)
v.verify_assembled(base/'prototype',desc)
sha=lambda path:hashlib.sha256(v.read_regular(path,16*1024*1024)).hexdigest()
review=json.loads(v.read_regular(p/'REVIEWED-STANDALONE.json',65536).decode('utf-8-sig'))
assert review['schema']=='dotty-settings-u16-standalone-review-v1' and review['standalone_verified'] is True and review['synthetic_only'] is True
assert review['base_source_build_id']==binding['source_build_id'] and review['compiler_archive_sha256']==binding['compiler_archive_sha256'] and review['exact_cases']==115214
assert review['approved_integrated_build'] is True,'Parent must explicitly approve isolated integrated build after 249 resource path'
names={'local-settings-text.blood','oracle.hpp','local-settings-text-fixture.cpp','VERIFIED-PROOF.md'}
assert set(review['files'])==names
assert all(sha(p/n)==review['files'][n] for n in names)
assert sha(p/'local-settings-text.blood')=='a58421628eb933c3df27adf5042cf73b6ffaf4084733c9104e3f1946f124880b'
assert sha(p/'VERIFIED-PROOF.md')=='264f80d2c9acbffd2a100a138ef551c9194cb07c3ee4f812f47640c8a72ccf98'
new={'dotty_local_settings_text'}
assert not new.intersection(desc['exports'])
raw=v.read_regular(p/'local-settings-text.blood',1024*1024)
assert set(v.EXPORT_RE.findall(raw.decode('utf-8-sig')))==new
out.mkdir();pkg=out/'prototype';pkg.mkdir()
for item in desc['files']:
 name=item['name']; data=v.read_regular(v.artifact_path(base/'prototype',name),16*1024*1024)
 assert hashlib.sha256(data).hexdigest()==item['sha256']
 target=pkg/name;target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(data)
assert not (pkg/'local-settings-text.blood').exists()
(pkg/'local-settings-text.blood').write_bytes(raw)
generators={'base-116/runtime-source-manifest.json':base/v.SOURCE_FILE,'base-116/verified-runtime.json':base/'verified-runtime.json','native/runtime-core/version_proof.py':root/'native/runtime-core/version_proof.py','isolated/prepare-117.py':Path(__file__).resolve(),'isolated/run-117.ps1':p/'run-117.ps1','isolated/REVIEWED-STANDALONE.json':p/'REVIEWED-STANDALONE.json'}
for n in names: generators['u16/'+n]=p/n
prior=root/'native/runtime-116-verified'
for n in ['run-116.ps1','film-oracle.cjs','verify-film.py','bubble-estimate-fixture.cpp','panel-timeout-fixture.cpp','reply-fit.hpp','reply-lifecycle.hpp']:generators['prior116/'+n]=prior/n
newdesc=v.write_source_proof(pkg,out,generators)
assert set(newdesc['exports'])==set(desc['exports'])|new and len(newdesc['exports'])==117
v.verify_assembled(pkg,newdesc)
(out/'candidate-only.json').write_text(json.dumps({'base':binding,'candidate_exports':sorted(new),'standalone_proof':'reviewed','full_regressions':'pending','verified':False},indent=2),encoding='utf-8')
print('SOURCE ONLY: exact116 + one verified local u16 export, full regressions required',out)