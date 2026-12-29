"""Append exact one pure typed DPS1 encoder to verified117 source; no compile."""
from pathlib import Path
import sys,hashlib,json
if len(sys.argv)!=4:raise SystemExit('prepare-118.py Repo Verified117 Output')
root,base,out=map(lambda x:Path(x).resolve(),sys.argv[1:])
sys.path.insert(0,str(root/'native/runtime-core'));import version_proof as v
p=Path(__file__).resolve().parent
assert out.parent==root/'dist' and out.name.startswith('native-runtime-core-') and not out.exists()
assert base.parent==root/'dist' and base.name=='native-runtime-core-639013d2c43d4e1e80f0ba12480b81d8'
binding=v.validated_runtime(base)
assert binding['export_count']==117 and binding['source_build_id']=='90d9c0652c4d35e84bdb30ff32795de664448da1510503baf6b31a489eb13bed' and binding['runtime_sha256']=='1c11809bb893ece82631ee65fdfc333e56511f7439e228cf4914bb40cea13212'
desc,_=v.read_source(base);v.verify_assembled(base/'prototype',desc)
sha=lambda path:hashlib.sha256(v.read_regular(path,16*1024*1024)).hexdigest()
review=json.loads(v.read_regular(p/'REVIEWED-STANDALONE.json',65536).decode('utf-8-sig'))
assert review['schema']=='dotty-dps1-standalone-review-v1' and review['standalone_verified'] is True and review['synthetic_only'] is True
assert review['base_source_build_id']==binding['source_build_id'] and review['compiler_archive_sha256']==binding['compiler_archive_sha256'] and review['exact_cases']==11447
assert review['approved_integrated_build'] is True,'Parent must explicitly approve isolated integrated build after UI/254 resource priority'
names={'oracle.hpp','local-settings-text-fixture.cpp','settings-encode.fragment.blood','verify-dps1.py','host-benchmark.cpp','VERIFIED-PROOF.md','STANDALONE-PROOF.json'}
assert set(review['files'])==names and all(sha(p/n)==review['files'][n] for n in names)
assert sha(p/'settings-encode.fragment.blood')=='9cfdb829a3d3dc58e3d5dbd9461e8567a33bcaf04fa473b5cea1b2be9fadd212'
assert sha(p/'VERIFIED-PROOF.md')=='15f6e9f81ad5517ab5c12c2ec06bb7ab4ec7920222bbcfb3477fe032a4d9fffc'
assert sha(p/'STANDALONE-PROOF.json')=='d4ceae443c2f42efc72cb5c3c648bf9b64fcc3cf329cd3fff8b9c6f7fe34615b'
proof=json.loads(v.read_regular(p/'STANDALONE-PROOF.json',65536).decode('utf-8-sig'))
assert proof['schema']=='dotty-dps1-encode-standalone-proof-v1' and proof['standalone_verified'] is True and proof['synthetic_only'] is True and proof['exit']==0 and proof['direct_cases']==11447 and proof['host_corpus_cases']==3660 and proof['compiler_archive_sha256']==binding['compiler_archive_sha256'] and proof['source_sha256']==sha(p/'settings-encode.fragment.blood') and proof['fixture_sha256']==sha(p/'verify-dps1.py') and proof['benchmark_source_sha256']==sha(p/'host-benchmark.cpp')
new={'dotty_settings_snapshot_encode'}
assert not new.intersection(desc['exports'])
fragment=v.read_regular(p/'settings-encode.fragment.blood',1024*1024);assert set(v.EXPORT_RE.findall(fragment.decode('utf-8-sig')))==new
out.mkdir();pkg=out/'prototype';pkg.mkdir()
for item in desc['files']:
 name=item['name']; data=v.read_regular(v.artifact_path(base/'prototype',name),16*1024*1024)
 assert hashlib.sha256(data).hexdigest()==item['sha256']
 target=pkg/name;target.parent.mkdir(parents=True,exist_ok=True)
 if name=='settings-snapshot.blood':
  assert hashlib.sha256(data).hexdigest()=='b017a7e3d7feb4bcef63a644ffe70982095585b0bce1926cf55bc2600c68217b'
  # Exact original bytes followed by same CRLF separator as standalone build2.
  combined=data+b'\r\n'+fragment
  assert hashlib.sha256(combined).hexdigest()=='b342f6ba0fe9c2bbf718e49032d88aa2c340d5679f1c6e3bca0fb4683d042e65'
  data=combined
 target.write_bytes(data)
assert sha(pkg/'settings-snapshot.blood')=='b342f6ba0fe9c2bbf718e49032d88aa2c340d5679f1c6e3bca0fb4683d042e65'
generators={'base-117/runtime-source-manifest.json':base/v.SOURCE_FILE,'base-117/verified-runtime.json':base/'verified-runtime.json','native/runtime-core/version_proof.py':root/'native/runtime-core/version_proof.py','isolated/prepare-118.py':Path(__file__).resolve(),'isolated/run-118.ps1':p/'run-118.ps1','isolated/REVIEWED-STANDALONE.json':p/'REVIEWED-STANDALONE.json'}
for n in names:generators['dps1/'+n]=p/n
prior=root/'native/runtime-116-verified'
for n in ['run-116.ps1','film-oracle.cjs','verify-film.py','bubble-estimate-fixture.cpp','panel-timeout-fixture.cpp','reply-fit.hpp','reply-lifecycle.hpp']:generators['prior116/'+n]=prior/n
newdesc=v.write_source_proof(pkg,out,generators)
assert set(newdesc['exports'])==set(desc['exports'])|new and len(newdesc['exports'])==118
v.verify_assembled(pkg,newdesc)
(out/'candidate-only.json').write_text(json.dumps({'base':binding,'candidate_exports':sorted(new),'standalone_proof':'reviewed','full_regressions':'pending','verified':False},indent=2),encoding='utf-8')
print('SOURCE ONLY: exact117 + one verified typed DPS1 encoder, full regressions required',out)