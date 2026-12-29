"""Same synthetic native calls, preallocated ctypes buffers."""
import ctypes as C,time,sys,json,base64,statistics
from pathlib import Path
dll=C.CDLL(str(Path(sys.argv[1]).resolve()));cases=json.loads(Path(sys.argv[2]).read_text())['cases'];types={'u8':C.c_uint8,'u16':C.c_uint16,'u32':C.c_uint32,'i32':C.c_int32,'u64':C.c_uint64,'f64':C.c_double};results={}
assert dll.blood_thread_enter()==0
for name in ['dotty_scene_raster','dotty_office_archive','dotty_csv_table','dotty_xlsx_rows','dotty_pptx_slides','dotty_document_text','dotty_patch_preview']:
 c=next(x for x in cases if x['name']==name and int(x['expected'])>0)
 args=[];argtypes=[];keepers=[]
 for a in c['args']:
  t=types[a['type']]
  if not a.get('mode'):args.append(t(a['value']));argtypes.append(t);continue
  length=a['length'];size=C.sizeof(t)*length
  raw=base64.b64decode(a['data']) if a['mode']=='in' else b'\xa5'*size
  keep=(t*max(length,1))();C.memmove(C.addressof(keep),raw,size);keepers.append(keep)
  args.extend([C.cast(keep,C.POINTER(t)),C.c_size_t(length)]);argtypes.extend([C.POINTER(t),C.c_size_t])
 f=getattr(dll,name);f.argtypes=argtypes;f.restype=types[c['ret']]
 for _ in range(10):assert f(*args)==int(c['expected'])
 n=40 if name=='dotty_scene_raster' else 1500;times=[]
 for _ in range(7):
  begin=time.perf_counter_ns()
  for i in range(n):f(*args)
  times.append((time.perf_counter_ns()-begin)/1000/n)
 results[name]={'median_us':statistics.median(times),'iterations':n}
dll.blood_thread_leave()
print(json.dumps(results))
