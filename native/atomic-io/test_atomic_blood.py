from pathlib import Path
import ctypes as C,os,subprocess,concurrent.futures,uuid,time,json
root=Path(__file__).resolve().parent
scratch=(root/'fixtures').resolve()
assert scratch.is_relative_to(root.resolve())
dll=C.WinDLL(str(root/'atomicprobe.dll'))
P16=C.POINTER(C.c_uint16);P8=C.POINTER(C.c_uint8)
dll.atomic_base_open.argtypes=[P16,C.c_size_t];dll.atomic_base_open.restype=C.c_uint64
dll.atomic_base_close.argtypes=[C.c_uint64];dll.atomic_base_close.restype=None
dll.atomic_publish.argtypes=[C.c_uint64,C.c_uint32,P16,C.c_size_t,P8,C.c_size_t,C.c_uint32];dll.atomic_publish.restype=C.c_uint32
dll.atomic_read_leaf.argtypes=[C.c_uint64,P16,C.c_size_t,P8,C.c_size_t,C.POINTER(C.c_uint32)];dll.atomic_read_leaf.restype=C.c_uint32
def call(fn,*args):
 dll.blood_thread_enter()
 try:
  result=fn(*args)
  assert dll.blood_last_trap_code()==0, 'Blood ABI trap'
  return result
 finally:dll.blood_thread_leave()
def u16(s):
 b=s.encode('utf-16le',errors='surrogatepass')
 return (C.c_uint16*(len(b)//2)).from_buffer_copy(b)
def raw(b):return (C.c_uint8*len(b)).from_buffer_copy(b)
def open_base(path):
 a=u16(str(path));return call(dll.atomic_base_open,a,len(a))
def publish(h,name,data,kind=0,consent=1,declared=None):
 a=u16(name);b=raw(data)
 return call(dll.atomic_publish,h,kind,a,len(a),b,len(b) if declared is None else declared,consent)
def read_leaf(h,name,cap=262144):
 a=u16(name);b=(C.c_uint8*cap)();n=C.c_uint32(0)
 code=call(dll.atomic_read_leaf,h,a,len(a),b,cap,C.byref(n))
 return code,bytes(b[:n.value])
def path(name):
 p=(scratch/name).resolve();assert p.is_relative_to(scratch);return p
def newdir(name):p=path(name);p.mkdir();return p
def filename(i,ext='txt'):return f'Dotty-2026-12-29-{i:08x}.{ext}'
def temp(name):return '.'+name+'.tmp'
def junction(path,target):
 assert path.parent.resolve().is_relative_to(scratch) and target.resolve().is_relative_to(scratch)
 # No arbitrary commands: only fixed New-Item Junction with verified scratch paths.
 def q(p):return "'"+str(p).replace("'","''")+"'"
 result=subprocess.run(['powershell','-NoProfile','-NonInteractive','-Command',f"$ErrorActionPreference='Stop'; New-Item -ItemType Junction -Path {q(path)} -Target {q(target)} | Out-Null"],capture_output=True,creationflags=subprocess.CREATE_NO_WINDOW)
 assert result.returncode==0,result.stderr.decode(errors='replace')
base=newdir('base-'+uuid.uuid4().hex)
outside=newdir('outside-'+uuid.uuid4().hex)
h=open_base(base);assert h,"approved scratch root handle unavailable"
tests=[]
def verify(label,ok):
 assert ok,label
 tests.append(label)
try:
 verify('consent denied before output directory creation',publish(h,filename(1),b'no',consent=0)==1 and not (base/'outputs').exists())
 for bad in ['../evil.txt',r'..\evil.txt','Dotty-2026-12-29-abcdef01.txt:stream','Dotty-2026-12-29-abcdef01.exe','Dotty-2026-12-29-abcdef01.TXT','Dotty-2026-12-29-abcdef01.txt.','Dotty-2026-12-29-abcdef01.txt\0']:
  verify('invalid destination name refused: '+repr(bad),publish(h,bad,b'x')==2)
 verify('bounded input rejects zero',publish(h,filename(1),b'')==2)
 verify('bounded input rejects oversized declared count before dereference',publish(h,filename(1),b'x'*(16*1024*1024+1))==2)
 verify('folder enum rejects unknown',publish(h,filename(1),b'x',kind=2)==2)
 verify('workflow requires json extension',publish(h,filename(1),b'x',kind=1)==2)
 code=publish(h,filename(2),b'synthetic\n');print('first publish status',code)
 verify('normal publication',code==0 and (base/'outputs'/filename(2)).read_bytes()==b'synthetic\n')
 verify('no staging temp remains',not (base/'outputs'/temp(filename(2))).exists())
 verify('existing target no overwrite',publish(h,filename(2),b'changed')==7 and (base/'outputs'/filename(2)).read_bytes()==b'synthetic\n')
 verify('workflow json publication',publish(h,filename(3,'json'),b'{"v":1}',kind=1)==0 and (base/'workflows'/filename(3,'json')).read_bytes()==b'{"v":1}')
 sentinel=outside/'untouched.txt';sentinel.write_bytes(b'outside sentinel')
 os.link(sentinel,base/'outputs'/filename(4))
 verify('hardlinked existing target refused',publish(h,filename(4),b'bad')==7 and sentinel.read_bytes()==b'outside sentinel')
 os.link(sentinel,base/'outputs'/temp(filename(5)))
 verify('hardlinked preexisting temp refused',publish(h,filename(5),b'bad')==5 and sentinel.read_bytes()==b'outside sentinel' and not (base/'outputs'/filename(5)).exists())
 with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:
  pair=list(pool.map(lambda value:publish(h,filename(6),value),[b'A'*10000,b'B'*10000]))
 verify('concurrent same-name publication only one succeeds',pair.count(0)==1 and (base/'outputs'/filename(6)).read_bytes() in [b'A'*10000,b'B'*10000] and not (base/'outputs'/temp(filename(6))).exists())
 # Project read-only proof never executes selected source.
 (base/'single.js').write_bytes(b'throw Error("do not execute")')
 verify('single regular source read',read_leaf(h,'single.js')==(0,b'throw Error("do not execute")'))
 os.link(sentinel,base/'linked.js')
 verify('hardlinked source rejected',read_leaf(h,'linked.js')[0]!=0)
 (base/'oversized.js').write_bytes(b'x'*262145)
 verify('oversized source rejected',read_leaf(h,'oversized.js')[0]!=0)
 verify('source traversal rejected',read_leaf(h,'../untouched.txt')[0]!=0)
 (base/'exact.js').write_bytes(b'1')
 verify('case alias rejected by exact leaf',read_leaf(h,'EXACT.js')[0]!=0)
finally:dll.atomic_base_close(h)
jbase=newdir('junction-base-'+uuid.uuid4().hex)
junction(jbase/'outputs',outside)
j=open_base(jbase);assert j
try:verify('junction output folder rejected',publish(j,filename(7),b'bad')==4 and not (outside/filename(7)).exists())
finally:dll.atomic_base_close(j)
alias=scratch/('junction-alias-'+uuid.uuid4().hex)
junction(alias,outside)
verify('junction approved base rejected',open_base(alias)==0)
(outside/'child').mkdir()
verify('junction ancestor rejected even if target child exists',open_base(alias/'child')==0)
casebase=newdir('case-base-'+uuid.uuid4().hex)
(casebase/'OUTPUTS').mkdir()
k=open_base(casebase);assert k
try:verify('noncanonical outputs casing refused',publish(k,filename(8),b'bad')==4 and not (casebase/'OUTPUTS'/filename(8)).exists())
finally:dll.atomic_base_close(k)
verify('root path rejected',open_base('C:\\')==0)
verify('relative base rejected',open_base('relative')==0)
verify('UNC path rejected without open',open_base(r'\\server\share')==0)
verify('reparsed/canonical dot base rejected',open_base(str(base)+r'\..\dummy')==0)
print('Passed',len(tests),'synthetic checks; no real user folders accessed or modified.')
(root/'test-results-blood.json').write_text(json.dumps({'passed':tests,'base':str(base.name),'race_status':pair},indent=2),encoding='utf-8')
