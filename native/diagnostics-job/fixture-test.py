from pathlib import Path
import subprocess, ctypes, time, json
root=Path(__file__).parent
exe=root/'dotty-offline-job-fixture.exe'
kernel=ctypes.WinDLL('kernel32',use_last_error=True)
kernel.OpenProcess.argtypes=[ctypes.c_ulong,ctypes.c_int,ctypes.c_ulong]
kernel.OpenProcess.restype=ctypes.c_void_p
kernel.WaitForSingleObject.argtypes=[ctypes.c_void_p,ctypes.c_ulong]
kernel.WaitForSingleObject.restype=ctypes.c_ulong
kernel.CloseHandle.argtypes=[ctypes.c_void_p]
def gone(pid):
    if not pid:return True
    h=kernel.OpenProcess(0x100000,False,pid)
    if not h:return ctypes.get_last_error()==87
    try:return kernel.WaitForSingleObject(h,0)==0
    finally:kernel.CloseHandle(h)
def run(selector,expected=None,timeout=22,folder=root):
    p=subprocess.run([str(folder/exe.name)],input=selector,stdout=subprocess.PIPE,stderr=subprocess.PIPE,timeout=timeout,creationflags=subprocess.CREATE_NO_WINDOW,cwd=folder)
    assert p.returncode==0,(selector,p.returncode,p.stderr)
    assert not p.stderr,(selector,p.stderr)
    fields=dict(x.split('=') for x in p.stdout.decode('ascii').strip().split())
    result={k:int(v) for k,v in fields.items()}
    if expected is not None:
        assert result['status']==expected,(selector,result)
        assert not result['owned'],(selector,result)
        assert gone(result['pid']),(selector,result)
    return result
for selector,status in [(b'0',1),(b'1',2),(b'F',1),(b'N',1),(b'O',-1),(b'M',-1),(b'E',-1),(b'C',-2),(b'B',-2),(b'S',-2),(b'X',-1)]:
    result=run(selector,status)
    print(selector.decode(),result)
    assert result['handles_after']-result['handles_before']<=16,result
    if selector==b'B':assert result['busy']==-5
    if selector==b'0':assert result['exit']==0
    if selector==b'1':assert result['exit']==1
    if status<0:assert result['exit']==0xffffffff

repeat=run(b'R')
assert repeat['repeats']==24 and repeat['warm_success']==1 and repeat['warm_cancel']==-2 and repeat['handles_warm']==repeat['handles_after'],repeat
print('repeat',repeat)
deadline=run(b'T',-3,timeout=22)
assert 15000<=deadline['duration']<16500 and deadline['exit']==0xffffffff,deadline
print('deadline',deadline)
# Exact synthetic host-death process; job object must kill worker on host exit.
user32=ctypes.WinDLL('user32',use_last_error=True)
user32.GetForegroundWindow.restype=ctypes.c_void_p
user32.GetWindowThreadProcessId.argtypes=[ctypes.c_void_p,ctypes.POINTER(ctypes.c_ulong)]
user32.IsWindowVisible.argtypes=[ctypes.c_void_p]
user32.IsWindowVisible.restype=ctypes.c_int
VISIBLE=[]
callback_t=ctypes.WINFUNCTYPE(ctypes.c_int,ctypes.c_void_p,ctypes.c_void_p)
before=user32.GetForegroundWindow()
p=subprocess.Popen([str(exe)],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE,creationflags=subprocess.CREATE_NO_WINDOW,cwd=root)
h=None
try:
    p.stdin.write(b'K');p.stdin.close()
    line=p.stdout.readline().decode('ascii').strip()
    fields={k:int(v) for k,v in (x.split('=') for x in line.split())}
    assert fields['started']==1,fields
    worker=fields['pid']
    h=kernel.OpenProcess(0x100000,False,worker)
    assert h and kernel.WaitForSingleObject(h,0)==258
    @callback_t
    def callback(hwnd,param):
        owner=ctypes.c_ulong()
        user32.GetWindowThreadProcessId(hwnd,ctypes.byref(owner))
        if owner.value in (p.pid,worker) and user32.IsWindowVisible(hwnd):VISIBLE.append(owner.value)
        return 1
    user32.EnumWindows(callback,0)
    assert not VISIBLE
    p.terminate();p.wait(timeout=3)
    assert kernel.WaitForSingleObject(h,3000)==0,'job close failed to reap synthetic worker'
    assert not p.stderr.read()
    print('host-death',{'worker_reaped':True,'visible_windows':0,'foreground_unchanged':before==user32.GetForegroundWindow()})
finally:
    if p.poll() is None:p.terminate();p.wait(timeout=3)
    if h:kernel.CloseHandle(h)
# All guard mutations on copied fixture-only files in new scratch subfolders.
import shutil,tempfile,os
guards=Path(tempfile.mkdtemp(prefix='guard-',dir=root))
worker_name='dotty-offline-fixture-worker.exe'
def folder(name,with_worker=True):
    d=guards/name;d.mkdir()
    shutil.copy2(exe,d/exe.name)
    if with_worker:shutil.copy2(root/worker_name,d/worker_name)
    return d
d=folder('missing',False)
r=run(b'0',-1,folder=d);assert r['pid']==0
d=folder('altered');w=d/worker_name
with w.open('r+b') as f:f.seek(64);value=f.read(1);f.seek(64);f.write(bytes([value[0]^1]))
r=run(b'0',-1,folder=d);assert r['pid']==0
d=folder('hardlink');os.link(d/worker_name,d/'extra-test-owned-link.exe')
r=run(b'0',-1,folder=d);assert r['pid']==0
d=folder('reparse',False)
target=d/'test-owned-target.exe';shutil.copy2(root/worker_name,target)
try:
    os.symlink(target,d/worker_name)
except OSError:
    print('reparse SKIP: Windows symlink creation unavailable')
else:
    r=run(b'0',-1,folder=d);assert r['pid']==0;print('reparse rejected')
print('missing altered hardlink rejected without worker launch')
