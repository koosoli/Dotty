from pathlib import Path
import ctypes as C,json,io
import numpy as np
from PIL import Image
root=Path(__file__).parent
dll=C.WinDLL(str(root/'wic-codec.dll'));ole=C.WinDLL('ole32');assert ole.CoInitializeEx(None,0) in (0,1)
P=C.POINTER(C.c_uint8);u=C.c_uint32;z=C.c_size_t
pix=dll.dotty_wic_pixels;pix.argtypes=[P,z,u,u,u,P,z];pix.restype=C.c_uint64
conv=dll.dotty_wic_convert;conv.argtypes=[P,z]+[u]*11+[P,z];conv.restype=C.c_uint64
def delta(a,b):
 d=np.abs(np.array(a,dtype=np.int16)-np.array(b,dtype=np.int16))
 return {'different':int(np.count_nonzero(d.max(-1))),'max':int(d.max()),'mean':round(float(d.mean()),6),'alphaMax':int(d[:,:,-1].max())}
report=[]
for rec in json.loads((root/'raw-oracle.json').read_text())['records']:
 name=rec['name'];data=(root/'fixtures'/name).read_bytes();inp=(C.c_uint8*len(data)).from_buffer_copy(data)
 if 'error'in rec:report.append(rec);continue
 w,h=rec['w'],rec['h'];size=w*h*4;raw=(root/'raw-oracle'/f'{name}.bgra').read_bytes();out=(C.c_uint8*size)()
 n=pix(inp,len(data),w,h,1,out,size)
 item={'name':name,'w':w,'h':h}
 if n:item['rawPremul']=delta(np.frombuffer(raw,np.uint8).reshape(h,w,4),np.frombuffer(bytes(out),np.uint8).reshape(h,w,4))
 else:item['rawRejected']=True
 for fmt,ext in [(0,'png'),(1,'jpg')]:
  cap=min(16*1024*1024,w*h*5+65536);out=(C.c_uint8*cap)();n=conv(inp,len(data),w,h,0,0,w,h,w,h,fmt,2,4,out,cap)
  if n:
   a=Image.open(root/'raw-oracle'/f'{name}.{ext}').convert('RGBA');b=Image.open(io.BytesIO(bytes(out[:n]))).convert('RGBA')
   item[ext]=delta(a,b)
  else:item[ext]={'rejected':True}
 report.append(item);print(name,item)
(root/'raw-wic-parity.json').write_text(json.dumps(report,indent=2))
ole.CoUninitialize()
