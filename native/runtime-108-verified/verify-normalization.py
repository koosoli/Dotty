from pathlib import Path
import ctypes as C,struct,sys,hashlib
path=Path(sys.argv[2]).resolve(); data=path.read_bytes();assert hashlib.sha256(data).hexdigest()=='33fe9896a65dcf655b03d8d35089f7839a73520cd7526f2c6abf7e67ebcdff2e'
dll=C.CDLL(str(Path(sys.argv[1]).resolve()));fn=dll.dotty_speech_normalize_utf16;fn.argtypes=[C.POINTER(C.c_uint16),C.c_size_t,C.POINTER(C.c_uint16),C.c_size_t];fn.restype=C.c_uint32;dll.blood_thread_enter.restype=C.c_int32;dll.blood_last_trap_code.restype=C.c_int32;assert dll.blood_thread_enter()==0
try:
 at=0
 def u32():
  global at
  assert at+4<=len(data);n=struct.unpack_from('<I',data,at)[0];at+=4;return n
 def read(maximum):
  global at
  n=u32();assert n<=maximum and at+2*n<=len(data);r=data[at:at+2*n];at+=2*n;return r
 n=u32();assert n==72556;target=(C.c_uint16*36000)()
 for i in range(n):
  raw,expected=read(12000),read(36000);source=(C.c_uint16*(len(raw)//2)).from_buffer_copy(raw);got=fn(source,len(raw)//2,target,36000)
  assert got==len(expected)//2+1 and C.string_at(target,len(expected))==expected and dll.blood_last_trap_code()==0,(i,got,len(expected)//2+1)
 assert at==len(data)
 small=(C.c_uint16*2)(111,222);source=(C.c_uint16*1)(8230);assert fn(source,1,small,2)==0 and list(small)==[111,222] and dll.blood_last_trap_code()==0
 too=(C.c_uint16*12001)();assert fn(too,len(too),small,2)==0 and list(small)==[111,222]
 print('unified exact original ECMAScript UTF16 normalization',n,'cases, malformed bounds')
finally: dll.blood_thread_leave()
