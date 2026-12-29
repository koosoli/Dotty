from pathlib import Path
import ctypes as C,json,io
import numpy as np
from PIL import Image
root=Path(__file__).parent
runtime=C.WinDLL(str(root/'runtime-core.dll'));assert runtime.blood_thread_enter()==0
dll=C.WinDLL(str(root/'wic-codec.dll'));ole=C.WinDLL('ole32');assert ole.CoInitializeEx(None,0) in (0,1)
P=C.POINTER(C.c_uint8);u=C.c_uint32;z=C.c_size_t
policy=runtime.dotty_wic_source_policy;policy.argtypes=[P,z];policy.restype=u
pixels=dll.dotty_native_image_pixels;pixels.argtypes=[P,z,P,z,C.POINTER(u),C.POINTER(u),C.POINTER(z)];pixels.restype=u
convert=dll.dotty_native_image_convert;convert.argtypes=[P,z]+[u]*5+[P,z,C.POINTER(u),C.POINTER(u),C.POINTER(z)];convert.restype=u
records=json.loads((root/'raw-oracle.json').read_text())['records']
raw_exact=0;unsupported=0;outcomes=[]
for rec in records:
 name=rec['name'];data=(root/'fixtures'/name).read_bytes();inp=(C.c_uint8*len(data)).from_buffer_copy(data)
 p=policy(inp,len(data));item={'name':name,'policy':int(p)}
 size=rec.get('w',1)*rec.get('h',1)*4;out=(C.c_uint8*size)();C.memset(out,0xa5,size);w=u(999);h=u(999);length=z(999)
 got=pixels(inp,len(data),out,size,C.byref(w),C.byref(h),C.byref(length))
 if not p:
  assert got==3 and length.value==0 and w.value==h.value==999 and all(x==0xa5 for x in out);unsupported+=1
 else:
  assert got==1 and (w.value,h.value)==(rec['w'],rec['h'])
  assert bytes(out)==(root/'raw-oracle'/f'{name}.bgra').read_bytes(),name;raw_exact+=1
 item['rawStatus']=int(got);outcomes.append(item)
print('Strict policy:',outcomes)
# Existing original opaque and alpha crop/resize fixtures with gated variant.
audit=root.parent/'agent-image-audit-20261229';records=json.loads((audit/'reference-result.json').read_text())['records']
comparisons=[];reject=0;opaque_resampled=0;exact_family=0
for rec in records:
 ref=audit/'outputs'/(rec['file'].replace('.','_')+'-'+rec['name']+'-electron.'+rec['format'])
 if not ref.exists():continue
 data=(audit/'fixtures'/rec['file']).read_bytes();inp=(C.c_uint8*len(data)).from_buffer_copy(data)
 mode={'full':0,'square':1,'wide':2}[rec['mode']];edge=rec.get('maxEdge') or 0;fmt=0 if rec['format']=='png' else 1;preview=int(rec['name']=='pngCopy')
 cap=16*1024*1024;out=(C.c_uint8*cap)();w=u(999);h=u(999);length=z(999)
 status=convert(inp,len(data),mode,edge,fmt,preview,1,out,cap,C.byref(w),C.byref(h),C.byref(length))
 result={'name':rec['file'],'operation':rec['name'],'status':int(status)}
 if status in (1,2):
  ref_image=Image.open(ref).convert('RGBA');actual=Image.open(io.BytesIO(bytes(out[:length.value]))).convert('RGBA')
  assert actual.size==ref_image.size==(w.value,h.value)
  a=np.array(actual,dtype=np.int32);b=np.array(ref_image,dtype=np.int32)
  diff=np.abs(a-b);ap=(a[:,:,:3]*a[:,:,3,None]+127)//255;bp=(b[:,:,:3]*b[:,:,3,None]+127)//255
  result.update(mean=round(float(diff.mean()),6),maximum=int(diff.max()),different=int(np.count_nonzero(diff.max(2))),premulExact=bool(np.array_equal(ap,bp) and np.array_equal(a[:,:,3],b[:,:,3])))
  if status==1:
   assert result['premulExact'],result;exact_family+=1
  else:
   opaque_resampled+=1
   w2=u(999);h2=u(999);l2=z(999);out2=(C.c_uint8*8)(*([0xA5]*8))
   denied=convert(inp,len(data),mode,edge,fmt,preview,0,out2,8,C.byref(w2),C.byref(h2),C.byref(l2))
   assert denied==4 and not l2.value and w2.value==h2.value==999 and bytes(out2)==b'\xa5'*8
 else:
  assert status in (3,4) and not length.value and w.value==h.value==999
  reject+=1
 comparisons.append(result)
report={'rawExact':raw_exact,'unsupported':unsupported,'sourcePolicies':outcomes,'exactFamilyEncodes':exact_family,'explicitOpaqueResamples':opaque_resampled,'conservativeRejectedEncodes':reject,'comparisons':comparisons}
(root/'guarded-wic-parity.json').write_text(json.dumps(report,indent=2));print(json.dumps({k:v for k,v in report.items() if k not in ('comparisons','sourcePolicies')},indent=2))
ole.CoUninitialize()
