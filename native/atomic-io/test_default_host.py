from pathlib import Path
import ctypes as C, uuid, concurrent.futures, subprocess, os
from dataclasses import replace
from default_host_reference import DefaultHost
ROOT=Path(__file__).resolve().parent
SCRATCH=ROOT/'fixtures'
SCRATCH.mkdir(exist_ok=True)
assert SCRATCH.resolve().is_relative_to(ROOT)
def folder():
    p=SCRATCH/uuid.uuid4().hex;p.mkdir();return p
def junction(path,target):
    assert path.parent.resolve().is_relative_to(SCRATCH) and target.resolve().is_relative_to(SCRATCH)
    def q(p):return "'"+str(p).replace("'","''")+"'"
    res=subprocess.run(['powershell','-NoProfile','-NonInteractive','-Command',f"$ErrorActionPreference='Stop'; New-Item -ItemType Junction -Path {q(path)} -Target {q(target)} | Out-Null"],capture_output=True,creationflags=subprocess.CREATE_NO_WINDOW)
    assert res.returncode==0,res.stderr
checks=[]
def verify(label,ok):
    assert ok,label
    checks.append(label)
def denied(fn):
    try:fn()
    except (ValueError,OSError):return True
    return False
clock=[10.]
host=DefaultHost(C.WinDLL(str(ROOT/'adapter.dll')),clock=lambda:clock[0])
p=folder();host.select_default(p)
t=host.prepare_default('txt',b'denied')
verify('prepare is read-only',not (p/'Dotty').exists())
verify('denial and replay no creation',host.dialog_result_default(t,False) is None and host.dialog_result_default(t,True) is None and not (p/'Dotty').exists())
t=host.prepare_default('txt',b'expired');clock[0]+=121
verify('expiry no creation',host.dialog_result_default(t,True) is None and not (p/'Dotty').exists())
t=host.prepare_default('txt',b'revoked');host.cancel(t.request)
verify('revocation no creation',host.dialog_result_default(t,True) is None and not (p/'Dotty').exists())
h=host._open(str(p));identity=host._identity(h)
try:
    code,out=host._child(h,str(p),identity,create=True,consent=0)
    verify('native consent gate denies before creation',code==2 and out==0 and not (p/'Dotty').exists())
    wrong=bytes([identity[0]^1])+identity[1:]
    code,out=host._child(h,str(p),wrong,create=True,consent=1)
    verify('native parent identity gate denies before creation',code==3 and out==0 and not (p/'Dotty').exists())
    code,out=host._child(h,str(folder()),identity,create=True,consent=1)
    verify('native canonical path mismatch denies',code==3 and out==0 and not (p/'Dotty').exists())
finally:host._native.dotty_os_close_base(h)
data=bytearray(b'approved payload')
t=host.prepare_default('txt',data);data[:]=b'changed content'
verify('forged preview refused',host.dialog_result_default(replace(t),True) is None and not (p/'Dotty').exists())
path=host.dialog_result_default(t,True)
verify('approved fixed child created and exact frozen output',path.parent==p/'Dotty'/'outputs' and path.read_bytes()==b'approved payload')
verify('replayed approval refused',host.dialog_result_default(t,True) is None and len(list(path.parent.iterdir()))==1)
(p/'Dotty'/'untouched.txt').write_bytes(b'sentinel')
t=host.prepare_default('json',b'{"v":1}',kind=1)
path=host.dialog_result_default(t,True)
verify('existing default root accepted and workflow preserved',path.parent==p/'Dotty'/'workflows' and path.read_bytes()==b'{"v":1}' and (p/'Dotty'/'untouched.txt').read_bytes()==b'sentinel')
p=folder();host.select_default(p)
t=host.prepare_default('txt',b'once')
with concurrent.futures.ThreadPoolExecutor(2) as pool:
    results=list(pool.map(lambda _:host.dialog_result_default(t,True),range(2)))
verify('same ticket concurrent callback one publication',sum(x is not None for x in results)==1 and len(list((p/'Dotty'/'outputs').iterdir()))==1)
p=folder();host.select_default(p)
t=host.prepare_default('txt',b'never')
(p/'Dotty').mkdir()
verify('missing child then concurrent canonical directory refused',denied(lambda:host.dialog_result_default(t,True)) and not (p/'Dotty'/'outputs').exists())
t=host.prepare_default('txt',b'approved after refresh')
verify('fresh preview permits existing exact child',host.dialog_result_default(t,True).read_bytes()==b'approved after refresh')
p=folder();outside=folder();host.select_default(p)
t=host.prepare_default('txt',b'never')
junction(p/'Dotty',outside)
verify('missing child then junction injection rejected',denied(lambda:host.dialog_result_default(t,True)) and not list(outside.iterdir()))
verify('existing junction rejected before approval',denied(lambda:host.prepare_default('txt',b'no')))
p=folder();host.select_default(p);(p/'DOTTY').mkdir()
verify('case alias directory rejected',denied(lambda:host.prepare_default('txt',b'no')) and not list((p/'DOTTY').iterdir()))
p=folder();host.select_default(p);(p/'Dotty').write_bytes(b'sentinel')
verify('file blocks folder without overwrite',denied(lambda:host.prepare_default('txt',b'no')) and (p/'Dotty').read_bytes()==b'sentinel')
p=folder();host.select_default(p);t=host.prepare_default('txt',b'no')
new=folder();host.select_default(new)
verify('workspace switch revokes pending creation',host.dialog_result_default(t,True) is None and not (p/'Dotty').exists() and not (new/'Dotty').exists())
p=folder();host.select_default(p);moved=p.with_name(p.name+'-old');p.rename(moved);p.mkdir()
verify('same-path parent identity replacement refused',denied(lambda:host.prepare_default('txt',b'no')) and not (p/'Dotty').exists() and not (moved/'Dotty').exists())
p=folder();host.select_default(p);(p/'Dotty').mkdir()
t=host.prepare_default('txt',b'pinned')
verify('existing child cannot be moved while approval pending',denied(lambda:(p/'Dotty').rename(p/'other')))
verify('pinned original publishes after approval',host.dialog_result_default(t,True).read_bytes()==b'pinned')
p=folder();host.select_default(p)
t=host.prepare_default('txt',b'one');u=host.prepare_default('txt',b'two')
def invoke(v):
    try:return host.dialog_result_default(v,True)
    except OSError:return None
with concurrent.futures.ThreadPoolExecutor(2) as pool:results=list(pool.map(invoke,[t,u]))
verify('two missing-child tickets race only one creates',sum(x is not None for x in results)==1 and len(list((p/'Dotty'/'outputs').iterdir()))==1)
host.close()
print(f'PASS: {len(checks)} default workspace checks (actual synthetic Windows filesystem)')
