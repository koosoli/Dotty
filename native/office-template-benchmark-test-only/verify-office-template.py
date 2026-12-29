import ctypes as C,base64,json,pathlib,sys
dll,oracle=map(pathlib.Path,sys.argv[1:]);data=json.loads(oracle.read_text(encoding='utf-8'));e=C.CDLL(str(dll.resolve()));e.blood_thread_enter.restype=C.c_int32;e.blood_thread_leave.restype=None;e.blood_last_trap_code.restype=C.c_int32;assert e.blood_thread_enter()==0
U8=C.c_uint8;U32=C.c_uint32;SZ=C.c_size_t;U64=C.c_uint64
e.dotty_office_template_frame.argtypes=[U32,C.POINTER(U8),SZ,C.POINTER(U8),SZ];e.dotty_office_template_frame.restype=U64
archive=getattr(e,'dotty_office_archive',None)
if archive:archive.argtypes=[C.POINTER(U8),SZ,C.POINTER(U8),SZ];archive.restype=U64
checks=zips=reject=0
try:
 for i,c in enumerate(data['cases']):
  raw=base64.b64decode(c['input']);a=(U8*len(raw)).from_buffer_copy(raw);out=(U8*65536)(*([165]*65536));before=bytes(out)
  got=e.dotty_office_template_frame(c['kind'],a,len(raw),out,len(out));assert e.blood_last_trap_code()==0
  if c['frame'] is None:assert got==0 and bytes(out)==before,(i,got);reject+=1;continue
  expected=base64.b64decode(c['frame']);assert got==len(expected) and bytes(out[:got])==expected,(i,got,len(expected));checks+=1
  small=(U8*len(expected))(*([165]*len(expected)));prior=bytes(small);assert e.dotty_office_template_frame(c['kind'],a,len(raw),small,len(expected)-1)==0 and bytes(small)==prior
  if archive:
   dest=(U8*65536)();n=archive(out,got,dest,len(dest));z=base64.b64decode(c['zip']);assert n==len(z) and bytes(dest[:n])==z,(i,n,len(z));zips+=1
 for kind,raw in [(0,b''),(3,b'abc'),(2,b''),(2,b'\x01\x00\x00'),(2,b'\0\0\0\0'),(2,b'\x05\0\0\0x'),(2,b'\x01\0\0\0x'*9),(1,b'x'*65537)]:
  a=(U8*len(raw)).from_buffer_copy(raw);d=(U8*32)(*([165]*32));before=bytes(d);assert e.dotty_office_template_frame(kind,a,len(raw),d,len(d))==0 and bytes(d)==before and e.blood_last_trap_code()==0
 print(f'PASS {checks} exact OOXML template frames, {reject} bound refusals, {checks+8} no-partial-write guards; {zips} exact whole ZIP (same unified archive export if available)')
finally:e.blood_thread_leave()
