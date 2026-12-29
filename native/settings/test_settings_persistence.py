"""Synthetic durability proof using previously validated atomic export ABI.

The output directory and names are *test stand-ins only*. Production settings
must use a fixed private profile settings namespace/ACL, not user Downloads
or an output/workflow folder. No existing profile touched; no permission
grants derived from snapshots. No real settings data.
"""
from pathlib import Path
import ctypes as C,sys,uuid,json,base64,hashlib
ROOT=Path(__file__).resolve().parent
SCRATCH=ROOT/'fixtures'
assert SCRATCH.resolve().is_relative_to(ROOT)
adapter=Path(sys.argv[1]).resolve()
assert adapter.name=='adapter.dll' and 'dist' in adapter.parts and adapter.is_file()
dll=C.WinDLL(str(adapter))
P16=C.POINTER(C.c_uint16);P8=C.POINTER(C.c_uint8)
dll.dotty_os_open_base.argtypes=[P16,C.c_size_t];dll.dotty_os_open_base.restype=C.c_uint64
dll.dotty_os_close_base.argtypes=[C.c_uint64];dll.dotty_os_close_base.restype=None
dll.dotty_os_publish.argtypes=[C.c_uint64,C.c_uint32,P16,C.c_size_t,P8,C.c_size_t,C.c_uint32];dll.dotty_os_publish.restype=C.c_uint32
def wide(s):
 b=s.encode('utf-16le');return (C.c_uint16*(len(b)//2)).from_buffer_copy(b)
root=SCRATCH/uuid.uuid4().hex;root.mkdir()
w=wide(str(root));h=dll.dotty_os_open_base(w,len(w));assert h
def name(seq):return f'Dotty-2026-12-29-{seq:08x}.txt'
def envelope(seq,raw):
 assert 0<len(raw)<=262144
 return json.dumps({'v':1,'seq':seq,'sha256':hashlib.sha256(raw).hexdigest(),'bytes':base64.b64encode(raw).decode()},separators=(',',':')).encode()
def publish(seq,raw,consent=1):
 a=wide(name(seq));encoded=envelope(seq,raw);b=(C.c_uint8*len(encoded)).from_buffer_copy(encoded)
 return dll.dotty_os_publish(h,0,a,len(a),b,len(b),consent)
def recover(seq):
 path=root/'outputs'/name(seq)
 raw=path.read_bytes()
 if len(raw)>360000:raise ValueError('oversize')
 obj=json.loads(raw)
 if set(obj)!=set(('v','seq','sha256','bytes')) or obj['v']!=1 or obj['seq']!=seq:raise ValueError('schema')
 data=base64.b64decode(obj['bytes'],validate=True)
 if not 0<len(data)<=262144 or hashlib.sha256(data).hexdigest()!=obj['sha256']:raise ValueError('digest')
 return data
try:
 raw=(SCRATCH/'settings.json').read_bytes() # generated fixture only
 assert publish(1,raw,0)==1 and not (root/'outputs').exists()
 assert publish(1,raw)==0 and recover(1)==raw
 next_raw=raw.replace(b'"size": 101',b'"size": 102')
 assert next_raw!=raw
 assert publish(2,next_raw)==0 and recover(2)==next_raw and recover(1)==raw
 assert publish(2,raw)==7 and recover(2)==next_raw
 # Partial unrelated staging entry is not a committed generation.
 partial=root/'outputs'/'.interrupted.tmp';partial.write_bytes(b'partial')
 assert recover(2)==next_raw
 latest=root/'outputs'/name(2);saved=latest.read_bytes()
 corrupted=json.loads(saved);corrupted['sha256']='0'*64
 latest.write_text(json.dumps(corrupted),encoding='utf-8')
 try:recover(2)
 except ValueError:pass
 else:raise AssertionError('corrupted newest generation accepted')
 # Don't grant stale microphone access or automatically overwrite corrupt
 # newest record. User's native host must report recovery and revoke consent.
 assert recover(1)==raw and latest.read_bytes()!=saved
finally:dll.dotty_os_close_base(h)
print('PASS: synthetic native atomic immutable generations, exact JSON, no overwrite, interruption and digest corruption detection')
