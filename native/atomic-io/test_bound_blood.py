"""Native Blood bound child FFI tests; no real user folders."""
from pathlib import Path
import ctypes as C,uuid
ROOT=Path(__file__).resolve().parent
SCRATCH=ROOT/'fixtures';assert SCRATCH.resolve().is_relative_to(ROOT)
p=SCRATCH/uuid.uuid4().hex;p.mkdir()
dll=C.WinDLL(str(ROOT/'atomicprobe.dll'))
P16=C.POINTER(C.c_uint16);P8=C.POINTER(C.c_uint8)
def types(name,args,result):
 f=getattr(dll,name);f.argtypes=args;f.restype=result;return f
openbase=types('atomic_base_open',[P16,C.c_size_t],C.c_uint64)
close=types('atomic_base_close',[C.c_uint64],None)
identity=types('atomic_base_identity',[C.c_uint64,P8,C.c_size_t],C.c_uint32)
args=[C.c_uint64,P16,C.c_size_t,P8,C.c_size_t,C.c_uint32,C.POINTER(C.c_uint64)]
probe=types('atomic_output_probe',args,C.c_uint32)
create=types('atomic_output_create',args+[C.c_uint32],C.c_uint32)
publish=types('atomic_publish_bound',[C.c_uint64,P16,C.c_size_t,P8,C.c_size_t,C.c_uint64,P8,C.c_size_t,C.c_uint32,P16,C.c_size_t,P8,C.c_size_t,C.c_uint32],C.c_uint32)
def call(fn,*args):
 dll.blood_thread_enter()
 try:
  r=fn(*args);assert dll.blood_last_trap_code()==0;return r
 finally:dll.blood_thread_leave()
def wide(s):
 b=s.encode('utf-16le');return (C.c_uint16*(len(b)//2)).from_buffer_copy(b)
w=wide(str(p));h=call(openbase,w,len(w));assert h
out=C.c_uint64(123);id=(C.c_uint8*24)();child=0;cid=(C.c_uint8*24)()
try:
 assert call(identity,h,id,24)==0
 assert call(probe,h,w,len(w),id,24,0,C.byref(out))==1 and not out.value and not (p/'outputs').exists()
 assert call(create,h,w,len(w),id,24,0,C.byref(out),0)==2 and not out.value and not (p/'outputs').exists()
 assert call(create,h,w,len(w),id,24,0,C.byref(out),1)==0 and out.value
 child=out.value;assert call(identity,child,cid,24)==0
 assert call(create,h,w,len(w),id,24,0,C.byref(out),1)==4 and not out.value
 name=wide('Dotty-2026-12-29-00000001.txt');data=(C.c_uint8*3)(65,66,67)
 cid[0]^=1
 assert call(publish,h,w,len(w),id,24,child,cid,24,0,name,len(name),data,len(data),1)==3 and not list((p/'outputs').iterdir())
 cid[0]^=1
 assert call(publish,h,w,len(w),id,24,child,cid,24,0,name,len(name),data,len(data),0)==1 and not list((p/'outputs').iterdir())
 assert call(publish,h,w,len(w),id,24,child,cid,24,0,name,len(name),data,len(data),1)==0
 assert (p/'outputs'/'Dotty-2026-12-29-00000001.txt').read_bytes()==b'ABC'
 assert call(publish,h,w,len(w),id,24,child,cid,24,0,name,len(name),data,len(data),1)==7
finally:
 if child:call(close,child)
 call(close,h)
print('PASS: native Blood bound output child FFI, identity, consent, exact no-overwrite publication')
