from pathlib import Path
import ctypes as C,struct,zlib
from PIL import Image
r=Path(__file__).parent;rt=C.WinDLL(str(r/'runtime-core.dll'));assert rt.blood_thread_enter()==0
d=C.WinDLL(str(r/'wic-codec.dll'));ole=C.WinDLL('ole32');assert ole.CoInitializeEx(None,0) in (0,1)
P=C.POINTER(C.c_uint8);u=C.c_uint32;z=C.c_size_t
conv=d.dotty_native_image_convert;conv.argtypes=[P,z]+[u]*5+[P,z,C.POINTER(u),C.POINTER(u),C.POINTER(z)];conv.restype=u
raw=d.dotty_native_image_pixels;raw.argtypes=[P,z,P,z,C.POINTER(u),C.POINTER(u),C.POINTER(z)];raw.restype=u
def chunk(tag,data):
 return struct.pack('>I',len(data))+tag+data+struct.pack('>I',zlib.crc32(tag+data))
base=(r/'resample-fixtures/windows-srgb.png').read_bytes();at=33;n=struct.unpack('>I',base[at:at+4])[0];assert base[at+4:at+8]==b'iCCP';stop=at+12+n;icc=base[at+8:at+8+n];rest=base[stop:]
mut=bytearray(icc);mut[-3]^=1
j=(r/'resample-fixtures/windows-srgb.jpg').read_bytes();idx=j.index(b'ICC_PROFILE\0')-4;length=int.from_bytes(j[idx+2:idx+4],'big');assert j[idx:idx+2]==b'\xff\xe2';jend=idx+2+length;changed=bytearray(j);changed[idx+30]^=1
mutations={'icc-hash-tamper-png':base[:at]+chunk(b'iCCP',bytes(mut))+rest,'icc-crc-tamper-png':base[:stop-1]+bytes([base[stop-1]^1])+rest,'icc-duplicate-png':base[:stop]+base[at:stop]+rest,'icc-conflict-srgb':base[:stop]+chunk(b'sRGB',b'\0')+rest,'icc-conflict-gamma':base[:stop]+chunk(b'gAMA',struct.pack('>I',100000))+rest,'icc-bomb-png':base[:at]+chunk(b'iCCP',b'Standard\0\0'+zlib.compress(b'A'*(1024*1024)))+rest,'icc-bad-late-png':base[:at]+rest[:-12]+base[at:stop]+rest[-12:],'icc-jpeg-tamper':bytes(changed),'icc-jpeg-duplicate':j[:jend]+j[idx:jend]+j[jend:],'icc-jpeg-multipart':j[:idx+16]+b'\x02'+j[idx+17:]}
checks=0
def call(data,expected,permit=1,fn=conv):
 global checks
 inp=(C.c_uint8*len(data)).from_buffer_copy(data);out=(C.c_uint8*16)(*([165]*16));w=u(999);h=u(999);n=z(999)
 got=fn(inp,len(data),0,0,0,0,permit,out,16,C.byref(w),C.byref(h),C.byref(n)) if fn is conv else fn(inp,len(data),out,16,C.byref(w),C.byref(h),C.byref(n))
 assert got==expected and w.value==h.value==999 and n.value==0 and bytes(out)==b'\xa5'*16,(got,expected);checks+=1
for name,data in mutations.items():
 call(data,3);call(data,3,fn=raw)
call(j,4,0)
# An undersized caller output is unchanged on otherwise valid source.
call(base,0)
print('Mutation/no-publication guards:',checks)
ole.CoUninitialize()
