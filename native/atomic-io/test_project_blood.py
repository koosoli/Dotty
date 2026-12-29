"""Native Blood project reader smoke: no writes except creating fixtures."""
from pathlib import Path
import ctypes as C, uuid
ROOT=Path(__file__).resolve().parent
SCRATCH=ROOT/'fixtures'
assert SCRATCH.resolve().is_relative_to(ROOT)
p=SCRATCH/uuid.uuid4().hex;p.mkdir();(p/'src').mkdir()
raw=b'\xef\xbb\xbfthrow Error("do not execute")\r\n'
(p/'src'/'Test.JS').write_bytes(raw)
(p/'src'/'binary.js').write_bytes(b'\0')
dll=C.WinDLL(str(ROOT/'atomicprobe.dll'))
P16=C.POINTER(C.c_uint16);P8=C.POINTER(C.c_uint8)
def types(name,args,result):
    f=getattr(dll,name);f.argtypes=args;f.restype=result;return f
openbase=types('atomic_project_open',[P16,C.c_size_t],C.c_uint64)
close=types('atomic_base_close',[C.c_uint64],None)
identity=types('atomic_base_identity',[C.c_uint64,P8,C.c_size_t],C.c_uint32)
read=types('atomic_project_read',[C.c_uint64,P16,C.c_size_t,P8,C.c_size_t,P16,C.c_size_t,P8,C.c_size_t,C.POINTER(C.c_uint32),P8,C.c_size_t],C.c_uint32)
def call(fn,*args):
    dll.blood_thread_enter()
    try:
        r=fn(*args);assert dll.blood_last_trap_code()==0;return r
    finally:dll.blood_thread_leave()
def wide(s):
    b=s.encode('utf-16le');return (C.c_uint16*(len(b)//2)).from_buffer_copy(b)
w=wide(str(p));h=call(openbase,w,len(w));assert h
id=(C.c_uint8*24)();fid=(C.c_uint8*24)();out=(C.c_uint8*262144)();n=C.c_uint32()
try:
    assert call(identity,h,id,24)==0
    rel=wide('src/Test.JS')
    assert call(read,h,w,len(w),id,24,rel,len(rel),out,len(out),C.byref(n),fid,24)==0
    assert bytes(out[:n.value])==raw and bytes(fid)!=bytes(24)
    rel=wide('src/binary.js')
    assert call(read,h,w,len(w),id,24,rel,len(rel),out,len(out),C.byref(n),fid,24)==7 and n.value==0 and bytes(fid)==bytes(24)
    rel=wide('src/../Test.JS')
    assert call(read,h,w,len(w),id,24,rel,len(rel),out,len(out),C.byref(n),fid,24)==2 and n.value==0
finally:call(close,h)
print('PASS: native Blood nested project FFI, exact UTF8/BOM/CRLF, NUL and traversal rejection')
