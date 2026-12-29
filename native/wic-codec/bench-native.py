from pathlib import Path
import ctypes as C,time,statistics,json
root=Path(__file__).parent
runtime=C.WinDLL(str(root/'runtime-core.dll'));assert runtime.blood_thread_enter()==0
dll=C.WinDLL(str(root/'wic-codec.dll'));ole=C.WinDLL('ole32');assert ole.CoInitializeEx(None,0) in (0,1)
P=C.POINTER(C.c_uint8);u=C.c_uint32;z=C.c_size_t
f=dll.dotty_native_image_convert;f.argtypes=[P,z]+[u]*5+[P,z,C.POINTER(u),C.POINTER(u),C.POINTER(z)];f.restype=u
pix=dll.dotty_native_image_pixels;pix.argtypes=[P,z,P,z,C.POINTER(u),C.POINTER(u),C.POINTER(z)];pix.restype=u
report=[]
for name,mode,edge,fmt,preview,w,h in [('opaque.png',0,0,0,0,641,379),('large.png',2,256,0,0,1600,901),('baseline.jpg',0,0,1,0,641,379),('large.png',0,0,0,1,1600,901)]:
 data=(root/'fixtures'/name).read_bytes();inp=(C.c_uint8*len(data)).from_buffer_copy(data);out=(C.c_uint8*(16*1024*1024))();width=u();height=u();length=z()
 raw=(C.c_uint8*(w*h*4))();times=[];pix_times=[]
 for _ in range(7):
  t=time.perf_counter();status=f(inp,len(data),mode,edge,fmt,preview,1,out,len(out),C.byref(width),C.byref(height),C.byref(length));times.append((time.perf_counter()-t)*1000);assert status in (1,2)
  t=time.perf_counter();assert pix(inp,len(data),raw,len(raw),C.byref(width),C.byref(height),C.byref(length))==1;pix_times.append((time.perf_counter()-t)*1000)
 report.append({'name':name,'mode':mode,'edge':edge,'format':fmt,'preview':preview,'nativeConvertMs':statistics.median(times),'nativeRawPixelsMs':statistics.median(pix_times)})
(root/'native-bench.json').write_text(json.dumps(report,indent=2));print(json.dumps(report,indent=2))
ole.CoUninitialize()
