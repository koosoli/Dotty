"""Candidate source-only exact 108 -> 110 assembly. No compile, no verification receipt."""
from pathlib import Path
import sys,hashlib,json
if len(sys.argv)!=4:raise SystemExit('prepare-film110.py Repo Verified108 Output')
root,base,out=map(lambda x:Path(x).resolve(),sys.argv[1:]);sys.path.insert(0,str(root/'native/runtime-core'));import version_proof as v
p=Path(__file__).resolve().parent
assert out.parent==root/'dist' and out.name.startswith('native-runtime-core-') and not out.exists()
assert base.parent==root/'dist' and base.name=='native-runtime-core-2ca4b057317d465293caa0b676f53d6c'
binding=v.validated_runtime(base);assert binding['export_count']==108 and binding['source_build_id']=='5094f787c54fc96955d411030bab449a612f8267c5c7e1ef95533d4ec008c2c9' and binding['runtime_sha256']=='dc3714c105e1fc08dd2baa6ef57fbba976bade170f79e8e0fc772618dfac3c29'
desc,_=v.read_source(base);v.verify_assembled(base/'prototype',desc)
out.mkdir();pkg=out/'prototype';pkg.mkdir()
for item in desc['files']:
 name=item['name'];raw=v.read_regular(v.artifact_path(base/'prototype',name),16*1024*1024);assert hashlib.sha256(raw).hexdigest()==item['sha256'];target=pkg/name;target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(raw)
target=pkg/'visual-model.blood';raw=v.read_regular(target,1024*1024);fragment=v.read_regular(p/'film-model.fragment.blood',1024*1024)
assert hashlib.sha256(raw).hexdigest()=='e77fc1d894664966e3a3cb63c59f0f3bab6279315f32099ae3276e06f30a7229'
assert hashlib.sha256(fragment).hexdigest()=='9fe88df5650fd2f71259e10bd12a3a39e082cdf5d36a8f60438822b9119fb5f1'
exports={'dotty_film_model','dotty_film_sample'};assert set(v.EXPORT_RE.findall(fragment.decode('utf-8-sig')))==exports
target.write_bytes(raw+b'\n'+fragment)
generators={'base-108/runtime-source-manifest.json':base/v.SOURCE_FILE,'native/runtime-core/version_proof.py':root/'native/runtime-core/version_proof.py','isolated/prepare-film110.py':Path(__file__).resolve(),'isolated/film-model.fragment.blood':p/'film-model.fragment.blood','isolated/film-oracle.cjs':p/'film-oracle.cjs','isolated/verify-film.py':p/'verify-film.py'}
newdesc=v.write_source_proof(pkg,out,generators);assert set(newdesc['exports'])==set(desc['exports'])|exports and len(newdesc['exports'])==110
v.verify_assembled(pkg,newdesc)
(out/'candidate-only.json').write_text(json.dumps({'base':binding,'candidate_exports':sorted(exports),'standalone_film_proof':'pending','full_regressions':'pending','verified':False},indent=2),encoding='utf-8')
print('SOURCE ONLY: exact 108 + 2 uncompiled film exports; requires standalone proof and full unified regressions; no verified runtime',out)
