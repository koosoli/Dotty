"""Run only on actual Linux/macOS, using a fresh disposable build folder."""
from pathlib import Path
import ctypes as C,os,sys,uuid,concurrent.futures,stat
root=Path(__file__).resolve().parent
assert sys.platform.startswith('linux') or sys.platform=='darwin'
scratch=(root/'fixtures').resolve()
assert scratch.is_relative_to(root)
scratch.mkdir(mode=0o700,exist_ok=True)
lib=root/('libposix_atomic.dylib' if sys.platform=='darwin' else 'libposix_atomic.so')
dll=C.CDLL(str(lib))
P8=C.POINTER(C.c_uint8)
dll.dotty_posix_open_base.argtypes=[C.c_char_p,C.c_size_t];dll.dotty_posix_open_base.restype=C.c_uint64
dll.dotty_posix_close_base.argtypes=[C.c_uint64];dll.dotty_posix_close_base.restype=None
dll.dotty_posix_base_identity.argtypes=[C.c_uint64,P8,C.c_size_t];dll.dotty_posix_base_identity.restype=C.c_uint32
dll.dotty_posix_publish.argtypes=[C.c_uint64,C.c_char_p,C.c_size_t,P8,C.c_size_t,C.c_uint32,C.c_char_p,C.c_size_t,P8,C.c_size_t,C.c_uint32]
dll.dotty_posix_publish.restype=C.c_uint32
def folder():
 p=scratch/uuid.uuid4().hex;p.mkdir(mode=0o700);return p
def openbase(p):
 b=os.fsencode(p);return dll.dotty_posix_open_base(b,len(b))
def identity(h):
 a=(C.c_uint8*16)();assert dll.dotty_posix_base_identity(h,a,16)==0;return a
def name(i,ext='txt'):return f'Dotty-2026-12-29-{i:08x}.{ext}'
def publish(h,p,i,n,data,kind=0,consent=1,declared=None):
 path=os.fsencode(p);s=n.encode();b=(C.c_uint8*len(data)).from_buffer_copy(data)
 return dll.dotty_posix_publish(h,path,len(path),i,len(i),kind,s,len(s),b,len(b) if declared is None else declared,consent)
checks=[]
def verify(label,ok):
 assert ok,label
 checks.append(label)
base=folder();outside=folder();h=openbase(base);assert h
try:
 i=identity(h)
 verify('consent denied before output creation',publish(h,base,i,name(1),b'x',consent=0)==1 and not (base/'outputs').exists())
 bad=(C.c_uint8*16).from_buffer_copy(bytes(i));bad[0]^=1
 verify('wrong root dev/ino refused',publish(h,base,bad,name(1),b'x')==3 and not (base/'outputs').exists())
 verify('wrong root path refused',publish(h,outside,i,name(1),b'x')==3 and not (outside/'outputs').exists())
 for n in ('../bad.txt','Dotty-2026-12-29-abcdef01.exe','Dotty-2026-12-29-abcdef01.txt:stream','Dotty-2026-12-29-abcdef01.TXT','Dotty-2026-12-29-abcdef01.txt\0'):
  verify('invalid destination '+repr(n),publish(h,base,i,n,b'x')==2)
 verify('empty input refused',publish(h,base,i,name(1),b'')==2)
 verify('oversize refused before dereference',publish(h,base,i,name(1),b'x',declared=16*1024*1024+1)==2)
 verify('wrong workflow extension refused',publish(h,base,i,name(1),b'x',kind=1)==2)
 # POSIX directory movement unlike Windows no-delete-share; identity wins,
 # old canonical path may be replaced; must refuse and not write either root.
 moved=base.with_name(base.name+'-old');base.rename(moved);base.mkdir(mode=0o700)
 verify('same-path root substitution refused',publish(h,base,i,name(1),b'x')==3 and not (base/'outputs').exists() and not (moved/'outputs').exists())
 dll.dotty_posix_close_base(h);h=openbase(base);assert h;i=identity(h)
 code=publish(h,base,i,name(2),b'synthetic\n')
 if sys.platform=='darwin':
  verify('macOS strong primitive unsupported before mkdir',code==10 and not (base/'outputs').exists())
  print(f'PASS: {len(checks)} portable read/identity/refusal checks; macOS publication intentionally unsupported')
 elif code==10:
  verify('Linux filesystem lacks required primitive, no partial output',not (base/'outputs'/name(2)).exists())
  print(f'UNVERIFIED Linux publication: {len(checks)} guard checks only, O_TMPFILE/fd-link unsupported; use a supported local filesystem')
  sys.exit(77)
 else:
  verify('exact native publication',code==0 and (base/'outputs'/name(2)).read_bytes()==b'synthetic\n')
  verify('no staging name exposed',list((base/'outputs').iterdir())==[base/'outputs'/name(2)])
  verify('private file mode and single link',(base/'outputs'/name(2)).stat().st_nlink==1 and stat.S_IMODE((base/'outputs'/name(2)).stat().st_mode)&0o077==0)
  verify('private output dir mode',stat.S_IMODE((base/'outputs').stat().st_mode)&0o077==0)
  verify('existing target refused',publish(h,base,i,name(2),b'change')==7 and (base/'outputs'/name(2)).read_bytes()==b'synthetic\n')
  verify('workflow JSON publication',publish(h,base,i,name(3,'json'),b'{"v":1}',kind=1)==0 and (base/'workflows'/name(3,'json')).read_bytes()==b'{"v":1}')
  sentinel=outside/'sentinel.txt';sentinel.write_bytes(b'outside sentinel')
  os.link(sentinel,base/'outputs'/name(4))
  verify('existing hardlinked target untouched',publish(h,base,i,name(4),b'bad')==7 and sentinel.read_bytes()==b'outside sentinel')
  (base/'outputs'/name(5)).symlink_to(sentinel)
  verify('existing symlink target untouched',publish(h,base,i,name(5),b'bad')==7 and sentinel.read_bytes()==b'outside sentinel' and (base/'outputs'/name(5)).is_symlink())
  with concurrent.futures.ThreadPoolExecutor(2) as pool:
   pair=list(pool.map(lambda value:publish(h,base,i,name(6),value),[b'A'*10000,b'B'*10000]))
  verify('same-name concurrent writes only one succeeds',pair.count(0)==1 and pair.count(7)==1 and (base/'outputs'/name(6)).read_bytes() in (b'A'*10000,b'B'*10000))
  # Child relative symlink and nonprivate group-writable child refusal.
  for kind in ('symlink','writable','file'):
   q=folder();qh=openbase(q);assert qh;qi=identity(qh)
   try:
    if kind=='symlink':(q/'outputs').symlink_to(outside,target_is_directory=True)
    elif kind=='writable':(q/'outputs').mkdir();(q/'outputs').chmod(0o777)
    else:(q/'outputs').write_bytes(b'sentinel')
    verify('unsafe child '+kind,publish(qh,q,qi,name(7),b'bad')==4 and not (outside/name(7)).exists())
   finally:dll.dotty_posix_close_base(qh)
finally:dll.dotty_posix_close_base(h)
alias=folder()/'alias';alias.symlink_to(base,target_is_directory=True)
verify('final symlink root rejected',openbase(alias)==0)
(base/'nested').mkdir(mode=0o700)
verify('symlink ancestor rejected',openbase(alias/'nested')==0)
verify('root path not allowed',openbase('/')==0)
verify('relative and traversal rejected',openbase('relative')==0 and openbase(str(base)+'/../'+base.name)==0)
unsafe=folder();unsafe.chmod(0o777)
verify('group/world-writable base refused',openbase(unsafe)==0)
print(f'PASS: {len(checks)} POSIX guard/publication checks on {sys.platform}; no user paths accessed')
