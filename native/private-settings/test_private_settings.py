from pathlib import Path
import ctypes as C,uuid,subprocess
ROOT=Path(__file__).resolve().parent
SCRATCH=ROOT/'fixtures';SCRATCH.mkdir(exist_ok=True)
assert SCRATCH.resolve().is_relative_to(ROOT)
def folder():
 p=SCRATCH/uuid.uuid4().hex;p.mkdir();return p
dll=C.WinDLL(str(ROOT/'private-settings.dll'))
U=C.c_uint64;P8=C.POINTER(C.c_uint8);P16=C.POINTER(C.c_uint16)
def fn(name,args,result=C.c_uint32):
 f=getattr(dll,name);f.argtypes=args;f.restype=result;return f
openbase=fn('dotty_os_open_base',[P16,C.c_size_t],U);close=fn('dotty_os_close_base',[U],None)
identity=fn('dotty_os_base_identity',[U,P8,C.c_size_t])
base=[U,P16,C.c_size_t,P8,C.c_size_t]
full=base+[U,P8,C.c_size_t]
probe=fn('dotty_preview_settings_probe',base+[C.POINTER(U),C.c_uint32,C.c_uint32])
lockfn=fn('dotty_preview_settings_lock',full+[C.POINTER(U),C.c_uint32])
listfn=fn('dotty_preview_settings_list',full+[U,C.POINTER(U),C.c_size_t,C.POINTER(C.c_uint32),C.POINTER(C.c_uint32)])
readfn=fn('dotty_preview_settings_read',full+[U,U,P8,C.c_size_t,C.POINTER(C.c_uint32)])
pubfn=fn('dotty_preview_settings_publish',full+[U,U,P8,C.c_size_t,C.c_uint32])
genid=fn('dotty_preview_settings_generation_id',full+[U,U,P8,C.c_size_t])
prunefn=fn('dotty_preview_settings_prune_oldest',full+[U,U,P8,C.c_size_t,C.c_uint32])
def wide(s):
 b=str(s).encode('utf-16le');return (C.c_uint16*(len(b)//2)).from_buffer_copy(b)
def ident(h):
 b=(C.c_uint8*24)();assert identity(h,b,24)==0;return b
def name(seq):return f'PreviewSettings-{seq:016x}.json'
def bytes_(b):return (C.c_uint8*len(b)).from_buffer_copy(b)
checks=[]
def verify(label,ok):assert ok,label;checks.append(label)
p=folder();w=wide(p);h=openbase(w,len(w));assert h
rid=ident(h);args=(h,w,len(w),rid,24);d=U();lock=U()
try:
 verify('absent no creation before authority',probe(*args,C.byref(d),0,0)==1 and not d.value and not (p/'DottyPreviewSettings').exists())
 verify('creation denied without explicit authority',probe(*args,C.byref(d),1,0)==2 and not d.value)
 assert probe(*args,C.byref(d),1,1)==0 and d.value
 directory=p/'DottyPreviewSettings';assert directory.is_dir()
 did=ident(d.value);f=(*args,d.value,did,24)
 out=U()
 verify('exclusive namespace create refuses existing',probe(*args,C.byref(out),1,1)==4 and not out.value)
 verify('writer lock consent gate',lockfn(*f,C.byref(lock),0)==2 and not lock.value and not (directory/'.writer.lock').exists())
 assert lockfn(*f,C.byref(lock),1)==0 and lock.value
 verify('second writer lock refused',lockfn(*f,C.byref(out),1)==4 and not out.value)
 def ls():
  seq=(U*8)();n=C.c_uint32();st=C.c_uint32();code=listfn(*f,lock.value,seq,8,C.byref(n),C.byref(st))
  return code,list(seq[:n.value]),st.value
 def pub(seq,b,consent=1):a=bytes_(b);return pubfn(*f,lock.value,seq,a,len(a),consent)
 def read(seq):
  b=(C.c_uint8*262144)();n=C.c_uint32();code=readfn(*f,lock.value,seq,b,len(b),C.byref(n))
  return code,bytes(b[:n.value])
 verify('empty dedicated generation namespace',ls()==(0,[],0))
 verify('publish denied no generation before consent',pub(1,b'no',0)==1 and ls()==(0,[],0))
 verify('first immutable private generation',pub(1,b'one')==0 and read(1)==(0,b'one'))
 verify('second immutable private generation',pub(2,b'two')==0 and read(2)==(0,b'two') and read(1)==(0,b'one'))
 verify('bounded ordered listing',ls()==(0,[1,2],0))
 verify('duplicate generation refusal',pub(2,b'change')==10 and read(2)==(0,b'two'))
 verify('rollback lower generation refusal',pub(1,b'change')==10 and read(1)==(0,b'one'))
 # A renamed prior actual private generation simulates an interrupted staging
 # file. Enumeration must not treat it as committed or automatically delete.
 stage=directory/('.'+name(2)+'.tmp');(directory/name(2)).rename(stage)
 verify('private interrupted stage listed separately, untouched',ls()==(0,[1],1) and stage.read_bytes()==b'two')
 stage.rename(directory/name(2))
 # Foreign sibling name or inherited ACL record must stop enumeration.
 bad=directory/'foreign.json';bad.write_bytes(b'foreign')
 verify('unrecognized namespace entry refused',ls()[0]==5 and bad.read_bytes()==b'foreign');bad.unlink()
 foreign=directory/name(3);foreign.write_bytes(b'inherited ACL')
 verify('generation with inherited ACL rejected',ls()[0]==5 and read(3)[0]!=0);foreign.unlink()
 # Actual generated private file can be tampered ACL on fixture only; native
 # read/list must detect unprotected DACL, no automatic repair.
 damaged=directory/name(2)
 assert damaged.resolve().is_relative_to(SCRATCH)
 # Native ACL API on this exact synthetic file only. The PowerShell
 # security module is unavailable in this environment.
 adv=C.WinDLL('advapi32');kernel=C.WinDLL('kernel32');ptr=C.c_void_p
 adv.GetNamedSecurityInfoW.argtypes=[C.c_wchar_p,C.c_uint32,C.c_uint32,C.POINTER(ptr),C.POINTER(ptr),C.POINTER(ptr),C.POINTER(ptr),C.POINTER(ptr)];adv.GetNamedSecurityInfoW.restype=C.c_uint32
 adv.SetNamedSecurityInfoW.argtypes=[C.c_wchar_p,C.c_uint32,C.c_uint32,ptr,ptr,ptr,ptr];adv.SetNamedSecurityInfoW.restype=C.c_uint32
 kernel.LocalFree.argtypes=[ptr];kernel.LocalFree.restype=ptr
 acl=ptr();sd=ptr()
 assert adv.GetNamedSecurityInfoW(str(damaged),1,4,None,None,C.byref(acl),None,C.byref(sd))==0
 try:assert adv.SetNamedSecurityInfoW(str(damaged),1,4|0x20000000,None,None,acl,None)==0
 finally:kernel.LocalFree(sd)
 verify('generation ACL downgrade rejected',read(2)[0]!=0 and ls()[0]!=0 and read(1)==(0,b'one'))
 # Only synthetic corrupted record cleanup by explicit fixture owner, not store.
 damaged.unlink()
 # Existing lock file cannot be reopened while held.
 verify('lock remains exclusive',lockfn(*f,C.byref(out),1)==4)
 for seq in range(2,9):assert pub(seq,str(seq).encode())==0
 verify('max eight immutable records cap',ls()==(0,list(range(1,9)),0) and pub(9,b'nine')==10)
 oldid=(C.c_uint8*24)();assert genid(*f,lock.value,1,oldid,24)==0
 verify('prune denied without explicit retention permission',prunefn(*f,lock.value,1,oldid,24,0)==1 and read(1)==(0,b'one'))
 wrong=(C.c_uint8*24).from_buffer_copy(bytes(oldid));wrong[0]^=1
 verify('wrong oldest identity cannot prune',prunefn(*f,lock.value,1,wrong,24,1)==6 and read(1)==(0,b'one'))
 verify('only oldest eligible',prunefn(*f,lock.value,8,oldid,24,1)==10 and read(8)==(0,b'8'))
 verify('explicit verified oldest handle retention',prunefn(*f,lock.value,1,oldid,24,1)==0 and not (directory/name(1)).exists() and ls()==(0,list(range(2,9)),0))
 verify('new immutable generation fits after authorized prune',pub(9,b'nine')==0 and read(9)==(0,b'nine'))
 for seq in range(2,7):
  b=(C.c_uint8*24)();assert genid(*f,lock.value,seq,b,24)==0 and prunefn(*f,lock.value,seq,b,24,1)==0
 verify('latest three generation floor protected',ls()==(0,[7,8,9],0))
 b=(C.c_uint8*24)();assert genid(*f,lock.value,7,b,24)==0
 verify('cannot prune when latest-three floor reached',prunefn(*f,lock.value,7,b,24,1)==10 and ls()==(0,[7,8,9],0))
finally:
 if lock.value:close(lock.value)
 if d.value:close(d.value)
 close(h)
# Independently created inherited ACL directory cannot impersonate private store.
p=folder();(p/'DottyPreviewSettings').mkdir();w=wide(p);h=openbase(w,len(w));assert h
try:
 rid=ident(h);out=U()
 verify('inherited ACL namespace refused',probe(h,w,len(w),rid,24,C.byref(out),0,0)==4 and not out.value)
finally:close(h)
print(f'PASS: {len(checks)} actual native private namespace ACL, lock, bounded selection/recovery and immutable generation checks')
