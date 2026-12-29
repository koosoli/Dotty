import json,subprocess,pathlib,time,hashlib,sys
p=pathlib.Path(__file__).resolve().parent
names=['benchmark-unified','fixture','enable-ledger-fixture','capability-projection-fixture','voice-settings-operational-fixture','audio-control-gesture-fixture']
proof=json.loads((p/'verified-runtime.json').read_text(encoding='utf-8-sig'))
for n in ('runtime-core.dll','runtime-core.lib','runtime-core.h','runtime-source-manifest.json'):
    assert hashlib.sha256((p/n).read_bytes()).hexdigest()==proof['artifacts'][n]['sha256']
r=[]
for name in names:
    f=p/(name+'.exe'); start=time.perf_counter()
    x=subprocess.run([str(f)],cwd=p,capture_output=True,timeout=25 if name=='benchmark-unified' else 5,creationflags=subprocess.CREATE_NO_WINDOW,text=True)
    elapsed=(time.perf_counter()-start)*1000
    record={'target':name,'sha256':hashlib.sha256(f.read_bytes()).hexdigest(),'exit':x.returncode,'milliseconds':round(elapsed,2),'stdout':x.stdout,'stderr':x.stderr}
    r.append(record); print(json.dumps(record,ensure_ascii=True),flush=True)
    if x.returncode: break
(p/'run-results.json').write_text(json.dumps(r,indent=2),encoding='utf-8')
if len(r)!=len(names) or any(t['exit'] for t in r): sys.exit(1)
