from pathlib import Path
import ctypes as C,uuid,subprocess
from trusted_host_reference import PrivateHost
from default_host_reference import DefaultHost
ROOT=Path(__file__).resolve().parent
SCRATCH=ROOT/'fixtures'
assert SCRATCH.resolve().is_relative_to(ROOT)
def folder():
 p=SCRATCH/uuid.uuid4().hex;p.mkdir();return p
def junction(path,target):
 assert path.parent.resolve().is_relative_to(SCRATCH) and target.resolve().is_relative_to(SCRATCH)
 def q(p):return "'"+str(p).replace("'","''")+"'"
 r=subprocess.run(['powershell','-NoProfile','-NonInteractive','-Command',f"$ErrorActionPreference='Stop'; New-Item -ItemType Junction -Path {q(path)} -Target {q(target)} | Out-Null"],capture_output=True,creationflags=subprocess.CREATE_NO_WINDOW)
 assert not r.returncode,r.stderr
def denied(fn):
 try:fn()
 except (ValueError,OSError):return True
 return False
checks=[]
def verify(label,ok):assert ok,label;checks.append(label)
dll=C.WinDLL(str(ROOT/'adapter.dll'))
host=PrivateHost(dll)
p=folder();host.select(p)
t=host.prepare('txt',b'denied')
verify('absent child no creation before approval',not (p/'outputs').exists())
verify('denial no creation',host.dialog_result(t,False) is None and not (p/'outputs').exists())
t=host.prepare('txt',b'no')
(p/'outputs').mkdir()
verify('absent-output substitution refused',denied(lambda:host.dialog_result(t,True)) and not list((p/'outputs').iterdir()))
t=host.prepare('txt',b'approved')
verify('existing pinned output cannot be moved',denied(lambda:(p/'outputs').rename(p/'old')))
verify('pinned original exact approved output',host.dialog_result(t,True).read_bytes()==b'approved')
p=folder();host.select(p);outside=folder()
t=host.prepare('txt',b'no');junction(p/'outputs',outside)
verify('junction injected after preview refused',denied(lambda:host.dialog_result(t,True)) and not list(outside.iterdir()))
verify('existing junction refused during preview',denied(lambda:host.prepare('txt',b'no')))
p=folder();host.select(p);(p/'OUTPUTS').mkdir()
verify('existing noncanonical case refused at preview',denied(lambda:host.prepare('txt',b'no')))
p=folder();host.select(p);t=host.prepare('json',b'{"v":1}',kind=1);(p/'workflows').mkdir()
verify('absent workflow substitution refused',denied(lambda:host.dialog_result(t,True)) and not list((p/'workflows').iterdir()))
t=host.prepare('json',b'{"v":1}',kind=1)
verify('fresh existing workflow approval',host.dialog_result(t,True).read_bytes()==b'{"v":1}')
host.close()
# The default host must bind nested outputs before the same approval as Dotty.
p=folder();(p/'Dotty').mkdir();default=DefaultHost(dll);default.select_default(p)
t=default.prepare_default('txt',b'no');(p/'Dotty'/'outputs').mkdir()
verify('existing default root missing output substitution refused',denied(lambda:default.dialog_result_default(t,True)) and not list((p/'Dotty'/'outputs').iterdir()))
t=default.prepare_default('txt',b'yes')
verify('default existing output pinned',denied(lambda:(p/'Dotty'/'outputs').rename(p/'Dotty'/'other')))
verify('default bound output commits',default.dialog_result_default(t,True).read_bytes()==b'yes')
default.close()
# Actual native gate refuses wrong root/child IDs, path or kind even if raw ABI
# is called by test host. Not a permission surface for renderer/model.
p=folder();host.select(p)
h=host._open(str(p));rid=host._identity(h)
try:
 code,out=host._output_child(h,str(p),rid,0,create=True,consent=0)
 verify('direct create consent gate',code==2 and out==0 and not (p/'outputs').exists())
 bad=bytes([rid[0]^1])+rid[1:]
 code,out=host._output_child(h,str(p),bad,0,create=True,consent=1)
 verify('direct create root ID gate',code==3 and out==0 and not (p/'outputs').exists())
 code,out=host._output_child(h,str(folder()),rid,0,create=True,consent=1)
 verify('direct create root path gate',code==3 and out==0 and not (p/'outputs').exists())
 code,out=host._output_child(h,str(p),rid,0,create=True,consent=1)
 assert code==0 and out
 try:
  from trusted_host_reference import _utf16
  cid=host._identity(out);wrong=bytes([cid[0]^1])+cid[1:]
  w=_utf16(str(p));name=_utf16('Dotty-2026-12-29-00000001.txt')
  data=(C.c_uint8*1)(65);a=(C.c_uint8*24).from_buffer_copy(rid);b=(C.c_uint8*24).from_buffer_copy(wrong)
  def direct(root_id,child_id,kind=0,consent=1,path=w):
   return dll.dotty_os_publish_bound(h,path,len(path),root_id,24,out,child_id,24,kind,name,len(name),data,1,consent)
  verify('direct bound child identity mismatch refuses',direct(a,b)==3 and not list((p/'outputs').iterdir()))
  b=(C.c_uint8*24).from_buffer_copy(cid);a_bad=(C.c_uint8*24).from_buffer_copy(bad)
  verify('direct bound root identity mismatch refuses',direct(a_bad,b)==3 and not list((p/'outputs').iterdir()))
  verify('direct bound root path mismatch refuses',direct(a,b,path=_utf16(str(folder())))==3 and not list((p/'outputs').iterdir()))
  verify('direct bound consent gate refuses',direct(a,b,consent=0)==1 and not list((p/'outputs').iterdir()))
  verify('direct bound publish exact bytes',direct(a,b)==0 and (p/'outputs'/'Dotty-2026-12-29-00000001.txt').read_bytes()==b'A')
  verify('direct bound no replacement',direct(a,b)==7)
 finally:dll.dotty_os_close_base(out)
finally:dll.dotty_os_close_base(h);host.close()
print(f'PASS: {len(checks)} synthetic bound output-child consent, path and identity checks')
