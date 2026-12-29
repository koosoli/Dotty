"""Source-only exact 97→100 assembly. No build, OS/profile or user data."""
from pathlib import Path
import hashlib,sys,json
p=Path(__file__).resolve().parent
if len(sys.argv)!=4:raise SystemExit('prepare-100.py Repo Base97 Output')
root,base,out=map(lambda x:Path(x).resolve(),sys.argv[1:]);sys.path.insert(0,str(root/'native/runtime-core'))
import version_proof as v
assert out.parent==root/'dist' and out.name.startswith('native-runtime-core-') and not out.exists()
assert base.parent==root/'dist' and base.name=='native-runtime-core-251d4eff8ffe4c3495b8af332d9a2491'
binding=v.validated_runtime(base);assert binding['export_count']==97 and binding['source_build_id']=='61c2a6c4782e1d5bc388f0deacd8261a95e28274f67fd6f84b93a7edde03e505'
desc,_=v.read_source(base);v.verify_assembled(base/'prototype',desc)
new={'connected-idle-schedule.blood':('ed1b3f7dac918bb41c025e1a3098393f0eea164d8105471519cc389763edb04d','dotty_connected_idle_schedule'),'image-delivery.blood':('4a0e34f7c2eeb7de5993c7e13e0a75ef1e3b568bd47a2a17ac9862035c017bf3','dotty_image_delivery'),'receive-reducer.blood':('2f314062643ba4599a1355a404ef2d6d25177423ca6ed7ead65ef5ef99247a7e','dotty_receive_reduce')}
# Exact 97 assembled source, no compiled artifact, generated old identity or
# compiler cache copied. Preserve previous package manifest and all ABI source.
out.mkdir();pkg=out/'prototype';pkg.mkdir()
for item in desc['files']:
 name=item['name'];raw=v.read_regular(v.artifact_path(base/'prototype',name),16*1024*1024);assert hashlib.sha256(raw).hexdigest()==item['sha256'];target=pkg/name;target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(raw)
for name,(sha,export) in new.items():
 raw=v.read_regular(p/name,1024*1024);assert hashlib.sha256(raw).hexdigest()==sha and v.EXPORT_RE.findall(raw.decode('utf-8-sig'))==[export];assert not (pkg/name).exists();(pkg/name).write_bytes(raw)
# The verified base manifest fingerprints its original source generators. This
# assembly adds explicit generator and source provenance; never claims the old
# runtime identity or reuses its compiled artifact.
generators={'base-97/runtime-source-manifest.json':base/v.SOURCE_FILE,'native/runtime-core/version_proof.py':root/'native/runtime-core/version_proof.py','isolated/prepare-100.py':Path(__file__).resolve(),'isolated/run-100.ps1':p/'run-100.ps1'}
newdesc=v.write_source_proof(pkg,out,generators);expected=set(desc['exports'])|{x[1] for x in new.values()};assert set(newdesc['exports'])==expected and len(newdesc['exports'])==100
v.verify_assembled(pkg,newdesc)
(out/'added-source-manifest.json').write_text(json.dumps({name:{'sha256':sha,'export':export} for name,(sha,export) in new.items()},indent=2),encoding='utf-8')
print(out);print('SOURCE ONLY: exact previous 97 plus three verified standalone pure exports; 100 total; no compiled proof yet')
