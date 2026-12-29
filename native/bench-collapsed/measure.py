"""Synthetic Windows process tree resource benchmark, no live app."""
from pathlib import Path
import ctypes as C, ctypes.wintypes as W, subprocess, time, sys, json, statistics, hashlib, zipfile, shutil
from PIL import Image
K=C.WinDLL('kernel32',use_last_error=True);P=C.WinDLL('psapi',use_last_error=True)
K.CreateToolhelp32Snapshot.restype=W.HANDLE
K.OpenProcess.restype=W.HANDLE
K.CloseHandle.argtypes=[W.HANDLE]
K.GetProcessTimes.argtypes=[W.HANDLE,C.POINTER(W.FILETIME),C.POINTER(W.FILETIME),C.POINTER(W.FILETIME),C.POINTER(W.FILETIME)]
class Entry(C.Structure):
 _fields_=[('size',W.DWORD),('usage',W.DWORD),('pid',W.DWORD),('heap',C.c_size_t),('module',W.DWORD),('threads',W.DWORD),('parent',W.DWORD),('priority',W.LONG),('flags',W.DWORD),('name',W.WCHAR*260)]
K.Process32FirstW.argtypes=[W.HANDLE,C.POINTER(Entry)]
K.Process32NextW.argtypes=[W.HANDLE,C.POINTER(Entry)]
class Memory(C.Structure):
 _fields_=[('cb',W.DWORD),('faults',W.DWORD)]+[(s,C.c_size_t) for s in ('peakws','ws','peakpagepool','pagepool','peaknonpagepool','nonpagepool','pagefile','peakpagefile','private')]
P.GetProcessMemoryInfo.argtypes=[W.HANDLE,C.POINTER(Memory),W.DWORD]
def process_tree(pid):
 snap=K.CreateToolhelp32Snapshot(2,0)
 if snap==W.HANDLE(-1).value:raise OSError(C.get_last_error())
 e=Entry();e.size=C.sizeof(e);relations=[]
 try:
  more=K.Process32FirstW(snap,C.byref(e))
  while more:
   relations.append((e.pid,e.parent));more=K.Process32NextW(snap,C.byref(e))
 finally:K.CloseHandle(snap)
 ids={pid}
 while True:
  expanded=ids|{n for n,p in relations if p in ids}
  if expanded==ids:return sorted(ids)
  ids=expanded
def measure(pid):
 entries=[]
 for n in process_tree(pid):
  h=K.OpenProcess(0x410,False,n)
  if not h:continue
  try:
   mem=Memory();mem.cb=C.sizeof(mem);a,b,c,d=(W.FILETIME() for _ in range(4))
   if not P.GetProcessMemoryInfo(h,C.byref(mem),mem.cb) or not K.GetProcessTimes(h,C.byref(a),C.byref(b),C.byref(c),C.byref(d)):continue
   def secs(t):return ((t.dwHighDateTime<<32)+t.dwLowDateTime)/1e7
   entries.append((n,mem.private,mem.ws,secs(c)+secs(d)))
  finally:K.CloseHandle(h)
 if not entries or not any(e[0]==pid for e in entries):raise RuntimeError('fixture root not readable')
 return {'processes':len(entries),'private_mib':sum(e[1] for e in entries)/1048576,'working_mib':sum(e[2] for e in entries)/1048576,'cpu_seconds':sum(e[3] for e in entries),'pids':[e[0] for e in entries]}
def run(tag,args,root):
 log=root/(tag+'.stdout.log');err=root/(tag+'.stderr.log');start=time.perf_counter()
 with log.open('wb') as out,err.open('wb') as stderr:
  p=subprocess.Popen(args,cwd=root,creationflags=subprocess.CREATE_NO_WINDOW|0x4000,stdout=out,stderr=stderr)
  try:
   end=start+60
   while 'READY ' not in log.read_text(encoding='utf-8',errors='replace'):
    if p.poll() is not None or time.perf_counter()>end:raise RuntimeError(f'{tag} failed before start: '+log.read_text(errors='replace')+err.read_text(errors='replace'))
    time.sleep(.05)
   ready=time.perf_counter();samples=[]
   for _ in range(3):
    time.sleep(2);samples.append(measure(p.pid))
   if p.wait(timeout=20)!=0 or 'PASS ' not in log.read_text(errors='replace'):raise RuntimeError(f'{tag} fixture failed')
  finally:
   if p.poll() is None:
    p.terminate()
    try:p.wait(timeout=15)
    except subprocess.TimeoutExpired:print("Fixture termination not confirmed; inspect the exact scratch path before retry",file=sys.stderr)
 result={'startup_ms':(ready-start)*1000,'samples':samples,'median_private_mib':statistics.median(s['private_mib'] for s in samples),'median_working_mib':statistics.median(s['working_mib'] for s in samples),'cpu_seconds_over_4s':samples[-1]['cpu_seconds']-samples[0]['cpu_seconds'] if samples[-1]['pids']==samples[0]['pids'] else None}
 return result
def main():
 root=Path(sys.argv[1]).resolve();archive=Path(sys.argv[2]).resolve()
 assert root.name.startswith('dotty-idle-bench-') and root.parent.name=='dist'
 assert hashlib.sha256(archive.read_bytes()).hexdigest()=='995589212d0daceb6e37e828dcc565765c343aba9bf2b7acbc4f912c8b1be3b3'
 runtime=root/'runtime';assert not runtime.exists()
 with zipfile.ZipFile(archive) as z:
  assert all((runtime/n).resolve().is_relative_to(runtime.resolve()) for n in z.namelist());z.extractall(runtime)
 native=run('native',[str(root/'idle.exe'),str(root/'base.rgba'),str(root/'reference.rgba'),'12'],root)
 electron=run('electron',[str(runtime/'electron.exe'),str(root/'electron-idle.cjs')],root)
 im=Image.open(root/'electron.png').convert('RGBA')
 expected=(root/'reference.rgba').read_bytes()
 if im.size!=(108,145) or im.tobytes()!=expected:
  delta=sum(im.tobytes()[i:i+4]!=expected[i:i+4] for i in range(0,len(expected),4));raise RuntimeError(f'Synthetic baseline pixels differ: {delta}')
 result={'scope':'synthetic 75% exact static mascot, hidden dormant; no account or WebView, no actual full app','native':native,'electron':electron,'pixel_count':len(expected)//4}
 (root/'result.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
 print(json.dumps(result,indent=2))
 assert runtime.resolve().parent==root and runtime.name=='runtime' and not runtime.is_symlink() and (runtime/'electron.exe').is_file()
 shutil.rmtree(runtime)
if __name__=='__main__':main()
