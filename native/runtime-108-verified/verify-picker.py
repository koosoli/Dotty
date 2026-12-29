"""Pure wire differential only: exact pinned disabled old picker, unified runtime candidate. No picker calls, device or path reads."""
from pathlib import Path
import ctypes as C,struct,random,hashlib,sys
oldpath,newpath=map(lambda x:Path(x).resolve(),sys.argv[1:]);assert oldpath.name=='picker-disabled.dll' and hashlib.sha256(oldpath.read_bytes()).hexdigest()=='7218636410d63d9c7967261063389a6dde752d6651b5ad3220b94029266e7bcf'
old=C.CDLL(str(oldpath));new=C.CDLL(str(newpath));arg=[C.c_uint32,C.c_void_p,C.c_size_t];a=old.dotty_picker_wire_valid;b=new.dotty_attachment_picker_wire
for f in (a,b):f.argtypes=arg;f.restype=C.c_uint32
for e in (old,new):e.blood_thread_enter.restype=C.c_int32;e.blood_last_trap_code.restype=C.c_int32;assert e.blood_thread_enter()==0
rng=random.Random(0x5D71);checks=0
def wire(paths,folder=False):
 data=bytearray(b'DPK1'+struct.pack('<HH',len(paths),0))
 for value in paths:
  raw=value.encode('utf-16-le',errors='surrogatepass');data+=struct.pack('<BBH',3 if folder else 1,0,len(raw)//2)+raw
 return bytes(data)
def compare(purpose,data,expected=None):
 global checks
 buf=C.create_string_buffer(data,max(1,len(data)));x=a(purpose,buf,len(data));assert old.blood_last_trap_code()==0 and bytes(buf.raw[:len(data)])==data;y=b(purpose,buf,len(data));assert new.blood_last_trap_code()==0 and bytes(buf.raw[:len(data)])==data
 assert bool(x)==bool(y),(checks,purpose,len(data),x,y)
 if expected is not None:assert bool(y)==expected,(checks,purpose,len(data),y,expected)
 checks+=1
modes=[(0,1,True),(1,1,False),(2,20,False),(3,1,True),(4,1,False),(5,1,False),(6,1,False),(7,4,False)]
samples=[r'C:\synthetic\file.js',r'D:\synthetic\ä日.png',r'\\server\share\x.json',r'\\?\C:\synthetic\file.txt',r'C:\synthetic\file:stream','C:\\synthetic\\unpaired\ud800','E:\\synthetic\\combining e\u0301']
try:
 for purpose,max_count,folder in modes:
  for i in range(120):
   n=rng.randrange(1,max_count+1);paths=[rng.choice(samples)+str(i)+str(j) for j in range(n)];data=wire(paths,folder)
   compare(purpose,data,True);compare(purpose,data[:-1],False);compare(purpose,data+b'\0',False);corrupt=bytearray(data);corrupt[7]=1;compare(purpose,bytes(corrupt),False);compare(purpose,wire(paths,not folder),False)
  compare(purpose,wire([],folder),False);compare(purpose,wire(['X']*(max_count+1),folder),False);compare(purpose,wire(['A\0B'],folder),False)
 maximum=wire(['C:\\'+'x'*32764]*20);assert len(maximum)==1310768;compare(2,maximum,True);compare(2,maximum+b'\0',False);compare(8,wire(['X']),False)
 while checks<6500:
  purpose,max_count,folder=rng.choice(modes);data=bytearray(wire([rng.choice(samples)+str(checks) for _ in range(rng.randrange(1,max_count+1))],folder));kind=checks%4
  if kind==0:data[rng.randrange(len(data))]^=rng.randrange(1,256)
  elif kind==1:data=data[:rng.randrange(len(data))]
  elif kind==2:purpose=8+rng.randrange(100)
  else:data=bytearray(rng.getrandbits(8) for _ in range(rng.randrange(0,128)))
  compare(purpose,bytes(data))
 assert checks==6500;print('PASS 6500 exact disabled-old/unified DPK1 wire comparisons incl maximum 1,310,768 bytes; no enabled picker or OS call')
finally:
 new.blood_thread_leave();old.blood_thread_leave()
