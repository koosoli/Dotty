"""Sample native dual-WebView synthetic fixture only; no real user profile."""
from pathlib import Path
import ctypes as C, ctypes.wintypes as W, importlib.util,sys,time,json,subprocess,statistics,uuid
spec=importlib.util.spec_from_file_location('measured',Path(__file__).resolve().parents[2]/'native/bench-collapsed/measure.py')
m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
def measure_roots(roots):
 ids=set()
 for pid in roots:ids.update(m.process_tree(pid))
 rows=[]
 for pid in sorted(ids):
  handle=m.K.OpenProcess(0x410,False,pid)
  if not handle:continue
  try:
   mem=m.Memory();mem.cb=C.sizeof(mem);a,b,c,d=(W.FILETIME() for _ in range(4))
   if not m.P.GetProcessMemoryInfo(handle,C.byref(mem),mem.cb) or not m.K.GetProcessTimes(handle,C.byref(a),C.byref(b),C.byref(c),C.byref(d)):continue
   def secs(t):return ((t.dwHighDateTime<<32)+t.dwLowDateTime)/1e7
   rows.append((pid,mem.private,mem.ws,secs(c)+secs(d)))
  finally:m.K.CloseHandle(handle)
 if not any(row[0]==roots[0] for row in rows):raise RuntimeError('own fixture process gone')
 return {'processes':len(rows),'private_mib':sum(x[1] for x in rows)/1048576,'working_mib':sum(x[2] for x in rows)/1048576,'cpu_seconds':sum(x[3] for x in rows),'remote_browser_pid_alive':any(x[0]==roots[1] for x in rows)}
def main():
 root=Path(sys.argv[1]).resolve();assert root.name.startswith('native-panel-share-') and root.parent.name=='dist'
 profile=root/('runtime-fixture-profile-'+uuid.uuid4().hex)
 assert not profile.exists()
 stdout=root/'stdout.log';stderr=root/'stderr.log'
 start=time.perf_counter();result={'scope':'synthetic hidden dual-native WebView controllers, same environment and distinct named profiles, no actual account/UI; exact returned browser PID deduplicated'}
 with stdout.open('wb') as out,stderr.open('wb') as err:
  p=subprocess.Popen([str(root/'instrumented.exe'),str(profile)],cwd=root,creationflags=subprocess.CREATE_NO_WINDOW|0x4000,stdout=out,stderr=err)
  try:
   for label in ('ACTIVE','REMOTE','REOPEN'):
    deadline=time.perf_counter()+90
    while True:
     matches=[l for l in stdout.read_text(encoding='utf-8',errors='replace').splitlines() if l.startswith('MEASURE_'+label+' ')]
     if matches:break
     if p.poll() is not None or time.perf_counter()>deadline:raise RuntimeError(f'{label} stage failed: '+stderr.read_text(errors='replace'))
     time.sleep(.1)
    remote,local=map(int,matches[0].split()[1:]);assert remote==local;log=stdout.read_text(encoding='utf-8',errors='replace');assert 'PROFILE_ISOLATION_OK' in log;assert label=='ACTIVE' or 'REMOTE_ONLY_OBSERVER_OK' in log;assert label!='REOPEN' or 'REOPEN_OWNER_COOKIE_OK' in log;roots=[p.pid,remote,local];samples=[]
    for i in range(3):time.sleep(1.7);samples.append(measure_roots(roots))
    result[label.lower()]={'elapsed_to_stage_seconds':time.perf_counter()-start,'median_private_mib':statistics.median(s['private_mib'] for s in samples),'median_working_mib':statistics.median(s['working_mib'] for s in samples),'samples':samples,'browser_pid':remote,'same_browser':remote==local}
   if p.wait(timeout=45)!=0 or 'Integrated exact local avatar WebView fixture passed:' not in stdout.read_text(errors='replace'):raise RuntimeError('Native actual fixture failed')
  finally:
   if p.poll() is None:p.terminate();p.wait(timeout=15)
 print(json.dumps(result,indent=2));(root/'result.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
if __name__=='__main__':main()
