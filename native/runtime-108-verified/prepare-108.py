"""Assemble source-only 108 candidate from exact reviewed 100 artifact. No compiler or device."""
from pathlib import Path
import sys,json,hashlib,shutil,re
root,base,out=map(lambda x:Path(x).resolve(),sys.argv[1:4]);candidate=Path(__file__).resolve().parent
assert base.parent==root/'dist' and out.parent==root/'dist' and out.name.startswith('native-runtime-core-') and not out.exists()
sys.path.insert(0,str(root/'native/runtime-core'))
from version_proof import validated_runtime,read_source,verify_assembled,write_source_proof
binding=validated_runtime(base);assert binding['export_count']==100 and binding['runtime_sha256']=='ee347c3216682a4d7c66684d1ef31fdec828cd722042fb300648b167677c8b4d' and binding['source_build_id']=='1a35804a718d2f996d3fdd213f848fb1743edc050302e5410877a164ccb805d3'
desc,_=read_source(base);verify_assembled(base/'prototype',desc)
expected=json.loads((candidate/'expected-108-after-source100.json').read_text());assert len(expected)==108 and set(desc['exports']).issubset(expected)
out.mkdir();pkg=out/'prototype';pkg.mkdir()
# Exact verified source files listed by prior manifest, excluding automatically
# regenerated build-info and all executables/objects/oracles/logs/DB/profiles.
for row in desc['files']:
 name=row['name']; assert name.endswith('.blood') and name!='runtime-build-info.blood';src=base/'prototype'/name;shutil.copy2(src,pkg/name)
package=pkg/'package.blood';text=package.read_text(encoding='utf-8-sig');assert text.count('"voice_*" ]')==1;package.write_text(text.replace('"voice_*" ]','"voice_*", "sapi_stream_*" ]'),encoding='utf-8',newline='\n')
normalizer=candidate/'native/speech-normalize/normalize.blood';stream=root/'native/sapi-long-stream/main.blood'
assert hashlib.sha256(normalizer.read_bytes()).hexdigest()=='8a2ed8eaf1b7621212ff49b1fe0154e560a9be5d3fd1e36458e7ce9fc54c8574'
for src,name in [(normalizer,'speech-normalize.blood'),(stream,'sapi-stream-gate.blood')]: (pkg/name).write_text(src.read_text(encoding='utf-8-sig'),encoding='utf-8',newline='\n')
# The final build/test proof must add its exact run script provenance BEFORE
# compilation; this is source-only assembly and not a verified runtime receipt.
generators={'base-100/runtime-source-manifest.json':base/'runtime-source-manifest.json','isolated/prepare-108.py':Path(__file__).resolve(),'native/runtime-core/version_proof.py':root/'native/runtime-core/version_proof.py'}
if len(sys.argv)>4: generators['isolated/run-108.ps1']=Path(sys.argv[4]).resolve()
# Bind exact tested source and verify each before assembly.
for line in (candidate/'TEST-SOURCE.sha256').read_text().splitlines():
 digest,name=line.split('  ',1);assert '/' not in name and '\\' not in name and hashlib.sha256((candidate/name).read_bytes()).hexdigest()==digest
generators['isolated/TEST-SOURCE.sha256']=candidate/'TEST-SOURCE.sha256' 
write_source_proof(pkg,out,generators)
actual=json.loads((out/'runtime-source-manifest.json').read_text())['exports'];assert actual==expected
print('source-only exact 108 exports, no compilation',out.name,hashlib.sha256((out/'runtime-source-manifest.json').read_bytes()).hexdigest())
