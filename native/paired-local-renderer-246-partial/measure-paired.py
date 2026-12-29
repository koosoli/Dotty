"""Explicitly approved source-only paired local renderer benchmark. No live profiles."""
from pathlib import Path
import ctypes as C, ctypes.wintypes as W, subprocess, time, sys, json, statistics, hashlib, zipfile, shutil, uuid, io, stat, argparse
K=C.WinDLL('kernel32',use_last_error=True);P=C.WinDLL('psapi',use_last_error=True)
K.CreateToolhelp32Snapshot.restype=W.HANDLE;K.OpenProcess.restype=W.HANDLE;K.CloseHandle.argtypes=[W.HANDLE]
K.GetProcessTimes.argtypes=[W.HANDLE,C.POINTER(W.FILETIME),C.POINTER(W.FILETIME),C.POINTER(W.FILETIME),C.POINTER(W.FILETIME)]
class Entry(C.Structure):
 _fields_=[('size',W.DWORD),('usage',W.DWORD),('pid',W.DWORD),('heap',C.c_size_t),('module',W.DWORD),('threads',W.DWORD),('parent',W.DWORD),('priority',W.LONG),('flags',W.DWORD),('name',W.WCHAR*260)]
K.Process32FirstW.argtypes=[W.HANDLE,C.POINTER(Entry)];K.Process32NextW.argtypes=[W.HANDLE,C.POINTER(Entry)]
class Memory(C.Structure):
 _fields_=[('cb',W.DWORD),('faults',W.DWORD)]+[(s,C.c_size_t) for s in ('peakws','ws','peakpagepool','pagepool','peaknonpagepool','nonpagepool','pagefile','peakpagefile','private')]
P.GetProcessMemoryInfo.argtypes=[W.HANDLE,C.POINTER(Memory),W.DWORD]
def process_tree(pid):
 snap=K.CreateToolhelp32Snapshot(2,0)
 if snap==W.HANDLE(-1).value:raise OSError(C.get_last_error())
 e=Entry();e.size=C.sizeof(e);relations=[]
 try:
  more=K.Process32FirstW(snap,C.byref(e))
  while more:relations.append((e.pid,e.parent));more=K.Process32NextW(snap,C.byref(e))
 finally:K.CloseHandle(snap)
 ids={pid}
 while True:
  expanded=ids|{n for n,p in relations if p in ids}
  if expanded==ids:return ids
  ids=expanded
def ticks(t):return t.dwHighDateTime<<32|t.dwLowDateTime
def measure(root,announced):
 ids=process_tree(root)
 # The isolated runtime announces actual own browser/renderer IDs. Require
 # every announced ID in the launched process tree; refuse ambiguous reuse.
 if not set(announced)<=ids:raise RuntimeError('announced child not in own tree')
 rows=[]
 for pid in sorted(ids):
  h=K.OpenProcess(0x410,False,pid)
  if not h:raise RuntimeError('own child inaccessible')
  try:
   mem=Memory();mem.cb=C.sizeof(mem);a,b,c,d=(W.FILETIME() for _ in range(4))
   if not P.GetProcessMemoryInfo(h,C.byref(mem),mem.cb) or not K.GetProcessTimes(h,C.byref(a),C.byref(b),C.byref(c),C.byref(d)):raise RuntimeError('owned child metrics failed')
   rows.append((pid,ticks(a),mem.private,mem.ws,(ticks(c)+ticks(d))/1e7))
  finally:K.CloseHandle(h)
 return {'identity':[(x[0],x[1]) for x in rows],'private_mib':sum(x[2] for x in rows)/1048576,'working_mib':sum(x[3] for x in rows)/1048576,'cpu_seconds':sum(x[4] for x in rows),'count':len(rows)}
def original_alive(identity):
 pid,created=identity
 handle=K.OpenProcess(0x1000,False,pid)
 if not handle:
  if C.get_last_error()==87:return False # no such PID
  raise RuntimeError('cannot confirm owned helper drain')
 try:
  a,b,c,d=(W.FILETIME() for _ in range(4))
  if not K.GetProcessTimes(handle,C.byref(a),C.byref(b),C.byref(c),C.byref(d)):raise RuntimeError('owned helper identity query failed')
  return ticks(a)==created and ticks(b)==0
 finally:K.CloseHandle(handle)
def wait_owned_drain(identities,timeout=20):
 start=time.perf_counter()
 while any(original_alive(x) for x in identities):
  if time.perf_counter()-start>timeout:raise RuntimeError('owned helper drain not confirmed; stop')
  time.sleep(.2)
 return time.perf_counter()-start
def run(label,args,root):
 log=root/'stdout.txt';err=root/'stderr.txt';start=time.perf_counter()
 with log.open('wb') as out,err.open('wb') as stderr:
  p=subprocess.Popen(args,cwd=root,creationflags=subprocess.CREATE_NO_WINDOW|0x4000,stdout=out,stderr=stderr)
  try:
   while True:
    lines=log.read_text(encoding='utf-8',errors='replace').splitlines()
    ready=next((x for x in lines if x.startswith('READY ')),None)
    if ready:break
    if p.poll() is not None or time.perf_counter()-start>60:raise RuntimeError('fixture readiness failed')
    time.sleep(.05)
   launch=time.perf_counter()-start;probe=json.loads(next(x[6:] for x in lines if x.startswith('PROBE ')));ids=[int(x) for x in ready.split()[1:]]
   time.sleep(3);samples=[];sample_start=time.perf_counter()
   for _ in range(11):samples.append(measure(p.pid,ids));time.sleep(1)
   wall=time.perf_counter()-sample_start-1
   if any(x['identity']!=samples[0]['identity'] for x in samples):raise RuntimeError('owned child churn')
   if p.wait(timeout=20)!=0 or 'PASS hidden' not in log.read_text(errors='replace'):raise RuntimeError('fixture did not cleanly finish')
   drain=wait_owned_drain(samples[-1]['identity'])
  finally:
   if p.poll() is None:p.terminate();p.wait(timeout=15)
 return {'case':label,'startup_seconds':launch,'count':samples[0]['count'],'private_median_mib':statistics.median(x['private_mib'] for x in samples),'working_median_mib':statistics.median(x['working_mib'] for x in samples),'cpu_one_logical_percent':100*(samples[-1]['cpu_seconds']-samples[0]['cpu_seconds'])/wall,'probe':probe,'helper_drain_seconds':drain}
def extract(z,root):
 for i in z.infolist():
  p=(root/i.filename).resolve()
  if not p.is_relative_to(root.resolve()) or stat.S_ISLNK(i.external_attr>>16):raise RuntimeError('unsafe archive member')
 z.extractall(root)
def main():
 ap=argparse.ArgumentParser();ap.add_argument('--execute-approved',action='store_true');ap.add_argument('--base',required=True);ap.add_argument('--build',required=True);ap.add_argument('--legacy-repo',required=True);ap.add_argument('--electron-archive',required=True);ap.add_argument('--runs',type=int,default=3);a=ap.parse_args()
 if not a.execute_approved or a.runs<3:raise RuntimeError('explicit root-approved execution; >=3 runs')
 src=Path(__file__).parent.resolve();base=Path(a.base).resolve();build=Path(a.build).resolve();legacy=Path(a.legacy_repo).resolve();archive=Path(a.electron_archive).resolve()
 if hashlib.sha256(archive.read_bytes()).hexdigest()!='995589212d0daceb6e37e828dcc565765c343aba9bf2b7acbc4f912c8b1be3b3':raise RuntimeError('wrong stock archive')
 # Extract only exact tracked source via git archive, never old app executable/profile.
 old_bytes=subprocess.check_output(['git','-C',str(legacy),'archive','--format=zip','e43a28d','app'])
 results=[]
 for animated in (False,True):
  for i in range(a.runs):
   for native in (bool(i%2),not bool(i%2)):
    root=src.parent/('dotty-bench246-'+uuid.uuid4().hex);root.mkdir()
    state=json.loads((src/'synthetic-seed.json').read_text(encoding='utf-8-sig'));state.update(panel='none',connected=False,ready=False,pose=0,unread=0,newReplyPending=False,busy=False,calling=False,seeing=False,sleeping=False,activityMode='idle',hop=None,reply='')
    state['preferences'].update(size=135,language='de',avatarStyle='bunny',uiStyle='pixel',theme='lilac',animations=animated,greeting=False,hideToolsOnIdle=True,bubbleTone='light')
    (root/'paired-state.json').write_text(json.dumps(state),encoding='utf-8')
    if native:
     for f in ('native-bench246.exe','runtime-core.dll'):shutil.copy2(build/f,root/f)
     shutil.copytree(base/'preview-ui-assets',root/'preview-ui-assets');args=[str(root/'native-bench246.exe'),str(root/'native-profile')]
    else:
     runtime=root/'stock';runtime.mkdir()
     with zipfile.ZipFile(archive) as z:extract(z,runtime)
     if (runtime/'resources/app.asar').exists() or (runtime/'resources/app').exists() or not (runtime/'resources/default_app.asar').is_file():raise RuntimeError('stock entrypoint invalid')
     with zipfile.ZipFile(io.BytesIO(old_bytes)) as z:extract(z,root)
     for f in ('electron-bench246.cjs','preload.cjs'):shutil.copy2(src/f,root/f)
     args=[str(runtime/'electron.exe'),str(root/'electron-bench246.cjs')]
    row=run(('native' if native else 'electron')+('/on' if animated else '/off'),args,root);row['trial']=i;results.append(row)
    peer=next((x for x in results if x['trial']==i and x['case']==('electron' if native else 'native')+('/on' if animated else '/off')),None)
    if peer and peer['probe']!=row['probe']:raise RuntimeError('local source DOM probe mismatch; inspect and do not claim equivalence')
    print(json.dumps(row),flush=True)
 print(json.dumps(results,indent=2))
if __name__=='__main__':main()
