"""Synthetic fixture only: existing original JS generated DPS1 frames."""
from pathlib import Path
import ctypes as C,struct,json,sys,random
dll=C.WinDLL(str(Path(sys.argv[1]).resolve()))
types=[C.c_uint8,C.c_uint16,C.c_uint8,C.c_uint16,C.c_uint64,C.c_uint16,C.c_uint16]
args=[]
for t in types: args.extend([C.POINTER(t),C.c_size_t])
args.extend([C.POINTER(C.c_uint8),C.c_size_t])
dll.dotty_settings_snapshot_encode.argtypes=args;dll.dotty_settings_snapshot_encode.restype=C.c_uint32
dll.settings_snapshot_valid.argtypes=[C.POINTER(C.c_uint8),C.c_size_t];dll.settings_snapshot_valid.restype=C.c_uint32
dll.blood_thread_enter.restype=C.c_int32
assert dll.blood_thread_enter()==0
def decode(b):
 assert b[:4]==b'DPS1'
 flags=list(b[4:29]);nums=list(struct.unpack_from('<7H',b,29));enums=list(b[43:52])
 panels=[]
 for at in range(52,87,5):panels.extend(struct.unpack_from('<BHH',b,at))
 coords=[]
 for at in (87,96):coords.extend(struct.unpack_from('<BQ',b,at))
 lengths=[];text=[];at=105
 for _ in range(7):
  n=struct.unpack_from('<H',b,at)[0];at+=2;lengths.append(n);text.extend(struct.unpack_from('<'+str(n)+'H',b,at));at+=2*n
 assert at==len(b)
 return [flags,nums,enums,panels,coords,lengths,text]
def old_frame(fields):
 f,n,e,p,c,l,t=fields
 b=bytearray(b'DPS1'+bytes(f)+struct.pack('<7H',*n)+bytes(e))
 for i in range(0,21,3):b.extend(struct.pack('<BHH',*p[i:i+3]))
 for i in (0,2):b.extend(struct.pack('<BQ',*c[i:i+2]))
 j=0
 for count in l:b.extend(struct.pack('<H',count));b.extend(struct.pack('<'+str(count)+'H',*t[j:j+count]));j+=count
 assert j==len(t)
 return bytes(b)
def valid(b):
 a=(C.c_uint8*len(b)).from_buffer_copy(b)
 x=dll.settings_snapshot_valid(a,len(a));assert dll.blood_last_trap_code()==0
 return x==1
def encode(fields,cap,want):
 a=[(t*len(v))(*v) for t,v in zip(types,fields)]
 out=(C.c_uint8*(cap+2))(*([0xa5]*(cap+2)))
 arg=[]
 for x in a:arg.extend([x,len(x)])
 result=dll.dotty_settings_snapshot_encode(*arg,out,cap);assert dll.blood_last_trap_code()==0
 if want is None:assert result==0 and bytes(out)==b'\xa5'*(cap+2)
 else:assert result==len(want) and bytes(out[:result])==want and bytes(out[result:])==b'\xa5'*(cap+2-result) and valid(want)
 return result
def clone(x):return [v.copy() for v in x]
try:
 frames=[bytes.fromhex(f) for f in json.loads(Path(sys.argv[2]).read_text(encoding='utf-8-sig'))]
 assert len(frames)==3660
 count=0
 for b in frames:
  f=decode(b);assert old_frame(f)==b and valid(b);encode(f,len(b)+1,b);encode(f,len(b)-1,None);count+=2
 seed=decode(frames[0])
 # Exact max frame with signed-zero/large finite IEEE754 and synthetic surrogates.
 f=clone(seed);f[4]=[1,0x8000000000000000,1,0x7fefffffffffffff];f[5]=[40,40,32768,20,8000,160,1024];f[6]=[0xd800,0,0xdc00,0xffff]*(sum(f[5])//4)
 b=old_frame(f);assert len(b)==84223 and valid(b);encode(f,len(b),b);encode(f,len(b)-1,None);count+=2
 for group in range(7):
  f=clone(seed);f[group]=f[group][:-1];encode(f,120,None);count+=1
  f=clone(seed);f[group].append(0);encode(f,120,None);count+=1
 for group,positions,vals in [(0,range(25),[2,255]),(1,range(7),[65535]),(2,range(9),[255]),(3,range(0,21,3),[2,256,65535]),(4,(0,2),[2,256,2**64-1]),(5,range(7),[65535])]:
  for at in positions:
   for value in vals:
    f=clone(seed);f[group][at]=value;encode(f,90000,None);count+=1
 f=clone(seed);f[0][21]=1;f[0][22]=0;encode(f,90000,None);count+=1
 for i in (0,2):
  for bits in (0x7ff0000000000000,0xfff0000000000000,0x7ff8000000000000,1,0x3ff8000000000000):
   f=clone(seed);f[4][i:i+2]=[1,bits];encode(f,90000,None);count+=1
 rng=random.Random(20261229)
 for _ in range(4000):
  f=clone(seed);g=rng.randrange(5);i=rng.randrange(len(f[g]))
  bound=255 if g in (0,2) or (g==3 and i%3==0) or (g==4 and i%2==0) else (65535 if g in (1,3) else 2**64-1)
  f[g][i]=rng.randrange(bound+1)
  b=old_frame(f);encode(f,len(b),b if valid(b) else None);count+=1
 print('PASS exact typed DPS1 encoding/invalid-capacity/no-partial guards',count)
finally:dll.blood_thread_leave()