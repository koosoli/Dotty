from pathlib import Path
import ctypes as C, uuid, concurrent.futures
from dataclasses import replace
from trusted_host_reference import PrivateHost
ROOT=Path(__file__).resolve().parent
SCRATCH=ROOT/'fixtures'
SCRATCH.mkdir(exist_ok=True)
assert SCRATCH.resolve().is_relative_to(ROOT)
def folder():
    p=SCRATCH/uuid.uuid4().hex;p.mkdir();return p
a,b=folder(),folder()
clock=[10.]
host=PrivateHost(C.WinDLL(str(ROOT/'adapter.dll')),clock=lambda:clock[0])
host.select(a)
source=bytearray(b'approved payload')
x=host.prepare('txt',source)
source[:] = b'mutated payload!'
assert not (a/'outputs').exists()
assert host.dialog_result(replace(x,filename='bad.txt'),True) is None
assert host.dialog_result(replace(x),True) is None
target=host.dialog_result(x,True)
assert target.read_bytes()==b'approved payload'
assert host.dialog_result(x,True) is None
assert len(list((a/'outputs').iterdir()))==1
cancelled=host.prepare('txt',b'cancel')
assert host.dialog_result(cancelled,False) is None
assert host.dialog_result(cancelled,True) is None
expired=host.prepare('txt',b'expired')
clock[0]+=121
assert host.dialog_result(expired,True) is None
switched=host.prepare('txt',b'switched')
host.select(b)
assert host.dialog_result(switched,True) is None and not (b/'outputs').exists()
revoked=host.prepare('txt',b'revoked')
host.cancel(revoked.request)
assert host.dialog_result(revoked,True) is None
parallel=host.prepare('txt',b'once')
with concurrent.futures.ThreadPoolExecutor(2) as pool:
    results=list(pool.map(lambda _:host.dialog_result(parallel,True),range(2)))
assert sum(x is not None for x in results)==1
assert len(list((b/'outputs').iterdir()))==1
recipe=host.prepare('json',b'{"v":1}',kind=1)
assert host.dialog_result(recipe,True).read_bytes()==b'{"v":1}'
host.close()
# A path string alone is not consent: substitute a new object before preparation.
c=folder()
host.select(c)
moved=c.with_name(c.name+'-old')
c.rename(moved)
c.mkdir()
try:
    host.prepare('txt',b'wrong directory')
    raise AssertionError('replacement directory accepted')
except ValueError:pass
assert not (c/'outputs').exists()
host.close()
print('PASS: frozen bytes; exact preview; denial, replay, expiry, workspace switch, revoke, race, workflow; actual filesystem')
