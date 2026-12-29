"""Candidate source-only exact 109 -> 113 assembly. No compile, no verification receipt."""
from pathlib import Path
import sys,hashlib,json
if len(sys.argv)!=4:raise SystemExit('prepare-113.py Repo Verified109 Output')
root,base,out=map(lambda x:Path(x).resolve(),sys.argv[1:]);sys.path.insert(0,str(root/'native/runtime-core'));import version_proof as v
p=Path(__file__).resolve().parent
assert out.parent==root/'dist' and out.name.startswith('native-runtime-core-') and not out.exists()
assert base.parent==root/'dist' and base.name=='native-runtime-core-04a44e11b5584348aaa76b32b0e6f475'
binding=v.validated_runtime(base);assert binding['export_count']==109 and binding['source_build_id']=='8a3d9de137d5ad55178a64214fa10f16d7c223a6f7afb49d906497e9ca6cbdb5' and binding['runtime_sha256']=='b13d295552a0a3b2e00bd7ebfe8c03d53c4fe32dabbac925602184f17a3c2af3'
desc,_=v.read_source(base);v.verify_assembled(base/'prototype',desc)
out.mkdir();pkg=out/'prototype';pkg.mkdir()
for item in desc['files']:
 name=item['name'];raw=v.read_regular(v.artifact_path(base/'prototype',name),16*1024*1024);assert hashlib.sha256(raw).hexdigest()==item['sha256'];target=pkg/name;target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(raw)
target=pkg/'visual-model.blood';raw=v.read_regular(target,1024*1024);fragment=v.read_regular(p/'film-model.fragment.blood',1024*1024)
assert hashlib.sha256(raw).hexdigest()=='e77fc1d894664966e3a3cb63c59f0f3bab6279315f32099ae3276e06f30a7229'
assert hashlib.sha256(fragment).hexdigest()=='9fe88df5650fd2f71259e10bd12a3a39e082cdf5d36a8f60438822b9119fb5f1'
exports={'dotty_film_model','dotty_film_sample'};assert set(v.EXPORT_RE.findall(fragment.decode('utf-8-sig')))==exports
target.write_bytes(raw+b'\n'+fragment)
# Bind the standalone proof receipts and exact source, never their binaries.
receipts={
 'film-standalone-proof.json':('f3f6a6a380a3efbe73929fe99e3f433b86fc1f25937398dad2d3952a8ebb25a0','film-model.fragment.blood'),
 'bubble-estimate-standalone-proof.json':('bed12d94586f56e8b0b309c83c0c28e7723b7e9ac85e83794c58ea612a1ab4fe','bubble-estimate.blood'),
 'panel-timeout-standalone-proof.json':('a15a786ca830d901e092239e60aeb37f68ab709eff268b485d5e5625188ad537','panel-timeout.blood')}
for n,(h,_) in receipts.items():assert hashlib.sha256(v.read_regular(p/n,1024*1024)).hexdigest()==h
for n,h,e in [('bubble-estimate.blood','ce97f2f44fed73efc8ef1be4cb48de5c2f707ecf0f21bf82fd42c95067dfb2db','dotty_bubble_estimate'),('panel-timeout.blood','db143d7d83e12f655232fbb9973d1474955d1c893de2744faa67b014c43aabc2','dotty_panel_timeout_step')]:
 raw=v.read_regular(p/n,1024*1024);assert hashlib.sha256(raw).hexdigest()==h and v.EXPORT_RE.findall(raw.decode('utf-8-sig'))==[e] and not (pkg/n).exists();(pkg/n).write_bytes(raw);exports.add(e)

generators={'base-109/runtime-source-manifest.json':base/v.SOURCE_FILE,'native/runtime-core/version_proof.py':root/'native/runtime-core/version_proof.py','isolated/prepare-113.py':Path(__file__).resolve(),'isolated/film-model.fragment.blood':p/'film-model.fragment.blood','isolated/film-oracle.cjs':p/'film-oracle.cjs','isolated/verify-film.py':p/'verify-film.py'}
generators['base-109/verified-runtime.json']=base/'verified-runtime.json'
for n in receipts:generators['isolated/'+n]=p/n
generators['isolated/run-113.ps1']=p/'run-113.ps1'
for n in ['bubble-estimate-fixture.cpp','panel-timeout-fixture.cpp','reply-fit.hpp','reply-lifecycle.hpp']:generators['isolated/'+n]=p/n
newdesc=v.write_source_proof(pkg,out,generators);assert set(newdesc['exports'])==set(desc['exports'])|exports and len(newdesc['exports'])==113
v.verify_assembled(pkg,newdesc)
(out/'candidate-only.json').write_text(json.dumps({'base':binding,'candidate_exports':sorted(exports),'standalone_all_four_proof':'passed','full_regressions':'pending','verified':False},indent=2),encoding='utf-8')
print('SOURCE ONLY: exact 109 + four standalone-verified exports; requires full unified regressions; no verified runtime',out)
