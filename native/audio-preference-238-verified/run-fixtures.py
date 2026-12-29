import json,subprocess,pathlib,time,hashlib,sys
p=pathlib.Path(__file__).resolve().parent
names=['preview-audio-fixture'] if sys.argv[1:]==['--host-only'] else ['normalize-wrapper-fixture','preview-audio-fixture'];results=[]
for n in names:
 f=p/(n+'.exe');t=time.perf_counter();x=subprocess.run([str(f)],cwd=p,capture_output=True,timeout=25,creationflags=subprocess.CREATE_NO_WINDOW,text=True);a={'target':n,'sha256':hashlib.sha256(f.read_bytes()).hexdigest(),'exit':x.returncode,'milliseconds':round((time.perf_counter()-t)*1000,2),'stdout':x.stdout,'stderr':x.stderr};results.append(a);print(json.dumps(a),flush=True)
 if x.returncode:break
(p/'run-results.json').write_text(json.dumps(results,indent=2),encoding='utf-8')
if len(results)!=len(names) or any(t['exit'] for t in results):sys.exit(1)
