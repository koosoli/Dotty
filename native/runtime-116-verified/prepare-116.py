"""Exact113 + reviewed standalone dictation(2) + timeline(1), source only.
Fails until independently verified standalone receipts explicitly pinned in REVIEWED-STANDALONE.json. No compiler or runtime claim.
"""
from pathlib import Path
import sys,hashlib,json
if len(sys.argv)!=7:raise SystemExit('prepare-116.py Repo Verified113 DictationSource TimelineSource TimelineReceipt Output')
root,base,d,t,tr,out=map(lambda x:Path(x).resolve(),sys.argv[1:]);sys.path.insert(0,str(root/'native/runtime-core'));import version_proof as v
p=Path(__file__).resolve().parent
assert out.parent==root/'dist' and out.name.startswith('native-runtime-core-') and not out.exists()
assert base.parent==root/'dist' and base.name=='native-runtime-core-7ea0e4b07dbf4e64b683f80e212e7f40'
binding=v.validated_runtime(base);assert binding['export_count']==113 and binding['source_build_id']=='e2339c075c19476dfeae36aba6dbbfee0bc74e59dd0b1c1557b4e75a02916608' and binding['runtime_sha256']=='3e7c2c9d2ef7928767cf7f14d4184409d91d23922280e5f767ace5f1c307dfee'
desc,_=v.read_source(base);v.verify_assembled(base/'prototype',desc)
# The explicit reviewed receipt is intentionally absent until both standalone
# proofs have actually passed and root accepts the exact source/proof hashes.
review=json.loads(v.read_regular(p/'REVIEWED-STANDALONE.json',65536).decode('utf-8-sig'))
assert review['schema']=='dotty-reviewed-standalone-v1' and review['base_source_build_id']==binding['source_build_id'] and review['approved'] is True
sha=lambda path:hashlib.sha256(v.read_regular(path,16*1024*1024)).hexdigest()
assert sha(d/'main.blood')==review['dictation_source_sha256'] and sha(d/'standalone-proof.json')==review['dictation_receipt_sha256']
assert sha(t/'film-timeline.blood')==review['timeline_source_sha256'] and sha(tr)==review['timeline_receipt_sha256']
dp=json.loads(v.read_regular(d/'standalone-proof.json',65536).decode('utf-8-sig'))
assert dp['schema']=='dotty-dictation-plan-standalone-proof-v1' and dp['standalone_verified'] is True and dp['synthetic_only'] is True and dp['exit']==0 and dp['compiler_archive_sha256']==binding['compiler_archive_sha256'] and dp['source_sha256']==review['dictation_source_sha256']=='8b0a3fb70418e815d17d22473afaafb9dc9665c1eb1371fffd499066db63369c' and dp['fixture_sha256']==sha(d/'differential.cpp')=='ba8307a523db1f1019002be86de202cdc19bfbbd7225f0e6bf18428e87bcfcdb' and dp['exact_native_trim_cases']==161106 and dp['exact_native_insert_cases']==292900
assert sha(d/'standalone-proof.json')=='c58f0a08b805aab3fd4e9b56a0c0b28e01122ad1bd7683407e77fe630955d17e'
tp=json.loads(v.read_regular(tr,65536).decode('utf-8-sig'))
assert tp['schema']=='dotty-film-timeline-standalone-proof-v1' and tp['standalone_verified'] is True and tp['source_sha256']==review['timeline_source_sha256'] and tp['exact_original_js_events']==51360 and tp['no_partial_write_guards']==10 and tp['synthetic_only'] is True and tp['compiler_archive_sha256']==binding['compiler_archive_sha256']
assert review['timeline_source_sha256']=='d88516111a7e109be3fd8c739ee740d12fec3a588e0e7578c9c1cd4d613ae7d9' and review['timeline_cases']==51360 and review['timeline_guards']==10
out.mkdir();pkg=out/'prototype';pkg.mkdir()
for item in desc['files']:
 name=item['name'];raw=v.read_regular(v.artifact_path(base/'prototype',name),16*1024*1024);assert hashlib.sha256(raw).hexdigest()==item['sha256'];target=pkg/name;target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(raw)
exports=set()
for source,name,expected in [(d/'main.blood','dictation-plan.blood',{'dotty_dictation_transcript_range','dotty_dictation_insert_plan'}),(t/'film-timeline.blood','film-timeline.blood',{'dotty_film_timeline_step'})]:
 raw=v.read_regular(source,1024*1024);assert set(v.EXPORT_RE.findall(raw.decode('utf-8-sig')))==expected and not (pkg/name).exists();(pkg/name).write_bytes(raw);exports|=expected
assert not exports.intersection(desc['exports'])
generators={'base-113/runtime-source-manifest.json':base/v.SOURCE_FILE,'base-113/verified-runtime.json':base/'verified-runtime.json','native/runtime-core/version_proof.py':root/'native/runtime-core/version_proof.py','isolated/prepare-116.py':Path(__file__).resolve(),'isolated/run-116.ps1':p/'run-116.ps1','isolated/REVIEWED-STANDALONE.json':p/'REVIEWED-STANDALONE.json','dictation/standalone-proof.json':d/'standalone-proof.json','dictation/differential.cpp':d/'differential.cpp','dictation/transcript_policy.h':d/'transcript_policy.h','dictation/recognizer_adapter.h':d/'recognizer_adapter.h','timeline/standalone-proof.json':tr,'timeline/timeline-oracle.cjs':t/'timeline-oracle.cjs','timeline/verify-timeline.py':t/'verify-timeline.py'}
for n in ['film-model.fragment.blood','film-oracle.cjs','verify-film.py','bubble-estimate-fixture.cpp','panel-timeout-fixture.cpp','reply-fit.hpp','reply-lifecycle.hpp']:generators['prior113/'+n]=p/n
newdesc=v.write_source_proof(pkg,out,generators);assert set(newdesc['exports'])==set(desc['exports'])|exports and len(newdesc['exports'])==116
v.verify_assembled(pkg,newdesc);(out/'candidate-only.json').write_text(json.dumps({'base':binding,'candidate_exports':sorted(exports),'standalone_proof':'reviewed','full_regressions':'pending','verified':False},indent=2),encoding='utf-8');print('SOURCE ONLY: exact113 + reviewed three exports, full regressions required',out)
