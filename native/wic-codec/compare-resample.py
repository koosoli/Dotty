from pathlib import Path
import ctypes as C,json,io,time
import numpy as np
from PIL import Image
r=Path(__file__).parent;runtime=C.WinDLL(str(r/'runtime-core.dll'));assert runtime.blood_thread_enter()==0
dll=C.WinDLL(str(r/'wic-codec.dll'));ole=C.WinDLL('ole32');assert ole.CoInitializeEx(None,0) in (0,1)
P=C.POINTER(C.c_uint8);u=C.c_uint32;z=C.c_size_t
convert=dll.dotty_native_image_convert;convert.argtypes=[P,z]+[u]*5+[P,z,C.POINTER(u),C.POINTER(u),C.POINTER(z)];convert.restype=u
records=json.loads((r/'resample-oracle.json').read_text())['records'];outcomes=[]
for rec in records:
 name=rec['name']; data=(r/'resample-fixtures'/name).read_bytes();inp=(C.c_uint8*len(data)).from_buffer_copy(data);out=(C.c_uint8*(16*1024*1024))();w=u();h=u();n=z();t=time.perf_counter();status=convert(inp,len(data),{'full':0,'square':1,'wide':2}[rec['mode']],rec['edge'],0,0,1,out,len(out),C.byref(w),C.byref(h),C.byref(n));ms=(time.perf_counter()-t)*1000
 rec.update(status=status,ms=round(ms,2));
 if status in (1,2):
  a=np.array(Image.open(io.BytesIO(bytes(out[:n.value]))).convert('RGBA'),dtype=np.int32);b=np.array(Image.open(r/'resample-oracle'/f"{name}-{rec['mode']}-{rec['edge']}.png").convert('RGBA'),dtype=np.int32);assert a.shape==b.shape
  for v in (a,b):v[:,:,:3]=(v[:,:,:3]*v[:,:,3,None]+127)//255
  d=np.abs(a-b);rec.update(premulMean=round(float(d.mean()),6),maximum=int(d.max()),alphaMax=int(d[:,:,3].max()),exact=bool(np.all(d==0)),pixelCount=a.shape[0]*a.shape[1]);
 outcomes.append(rec)
(r/'resample-report.json').write_text(json.dumps(outcomes,indent=2));supported=[x for x in outcomes if x['status'] in [1,2]];print('supported',len(supported),'exact',sum(x['exact'] for x in supported),'max',max(x['maximum'] for x in supported),'mean',max(x['premulMean'] for x in supported),'max ms',max(x['ms'] for x in supported));print([x for x in supported if x['maximum']>2]);ole.CoUninitialize()
