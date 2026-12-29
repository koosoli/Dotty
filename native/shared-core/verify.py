"""Native DLL ABI parity against synthetic current WASM oracle."""
import ctypes as C,sys,json,base64,hashlib,struct
from pathlib import Path
dll=C.CDLL(str(Path(sys.argv[1]).resolve()));oracle=json.loads(Path(sys.argv[2]).read_text(encoding='utf-8'))
types={'u8':C.c_uint8,'u16':C.c_uint16,'u32':C.c_uint32,'i32':C.c_int32,'u64':C.c_uint64,'f64':C.c_double}
dll.blood_thread_enter.restype=C.c_int32;dll.blood_last_trap_code.restype=C.c_int32;assert dll.blood_thread_enter()==0
covered=set()
for c in oracle['cases']:
 args=[];argtypes=[];keepers=[];outputs=[]
 for a in c['args']:
  t=types[a['type']]
  if 'mode' not in a:
   args.append(t(float(a['value']) if a['type']=='f64' else int(a['value'])));argtypes.append(t);continue
  length=a['length'];size=C.sizeof(t)*length
  raw=base64.b64decode(a['data'],validate=True) if a['mode']=='in' else b'\xa5'*size
  assert len(raw)==size
  keep=(t*max(length,1))();C.memmove(C.addressof(keep),raw,size)
  keepers.append(keep);args.extend([C.cast(keep,C.POINTER(t)),C.c_size_t(length)]);argtypes.extend([C.POINTER(t),C.c_size_t])
  if a['mode']=='out':outputs.append((keep,size))
 f=getattr(dll,c['name']);f.argtypes=argtypes;f.restype=types[c['ret']];actual=f(*args);expected=c['expected'];assert dll.blood_last_trap_code()==0,c['name']
 if c['ret']=='f64':assert struct.pack('<d',actual)==struct.pack('<d',expected),(c['name'],actual,expected)
 else:assert actual==int(expected),(c['name'],actual,expected)
 assert [hashlib.sha256(C.string_at(C.addressof(k),n)).hexdigest() for k,n in outputs]==c['out'],c['name']
 covered.add(c['name'])
assert sorted(covered)==oracle['exports']
dll.blood_thread_leave()
print('PASS native DLL exact WASM ABI parity:',len(oracle['cases']),'calls across',len(covered),'exports; no OS/profile/browser/audio access')
