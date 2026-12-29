from pathlib import Path
import ctypes as C,time,json,io,statistics
from PIL import Image
import numpy as np
root=Path(__file__).parent
audit=root.parent/'agent-image-audit-20261229'
dll=C.WinDLL(str(root/'wic-codec.dll'))
ole=C.WinDLL('ole32');assert ole.CoInitializeEx(None,0) in (0,1)
P=C.POINTER(C.c_uint8);u=C.c_uint32;z=C.c_size_t
f=dll.dotty_wic_convert;f.argtypes=[P,z]+[u]*11+[P,z];f.restype=C.c_uint64
pix=dll.dotty_wic_pixels;pix.argtypes=[P,z,u,u,u,P,z];pix.restype=C.c_uint64
meta=json.loads((audit/'fixtures.json').read_text())
records=json.loads((audit/'reference-result.json').read_text())['records']
def buffer(data):return (C.c_uint8*len(data)).from_buffer_copy(data)
def geometry(rec):
 m=meta[rec['file']];w,h=m['w'],m['h']
 if rec['mode']=='full':x=y=0;cw,ch=w,h
 else:
  a,b=(1,1) if rec['mode']=='square' else (16,9);unit=min(w//a,h//b);cw,ch=a*unit,b*unit;x,y=(w-cw)//2,(h-ch)//2
 ow,oh=cw,ch
 ref=audit/'outputs'/(rec['file'].replace('.','_')+'-'+rec['name']+'-electron.'+rec['format'])
 if ref.exists():ow,oh=Image.open(ref).size
 return w,h,x,y,cw,ch,ow,oh
def convert(data,g,fmt,premul,interp):
 inp=buffer(data);cap=min(16*1024*1024,g[-2]*g[-1]*5+65536);out=(C.c_uint8*cap)()
 t=time.perf_counter();n=f(inp,len(data),*g,fmt,premul,interp,out,cap);elapsed=(time.perf_counter()-t)*1000
 return (bytes(out[:n]) if n else None),elapsed
def diff(a,b):
 x=np.array(Image.open(io.BytesIO(a)).convert('RGBA'),dtype=np.int16);y=np.array(Image.open(io.BytesIO(b)).convert('RGBA'),dtype=np.int16)
 if x.shape!=y.shape:return {'sizeMismatch':[x.shape,y.shape]}
 d=np.abs(x-y);change=(d.max(2)>0);vis=(x[:,:,3]>0)|(y[:,:,3]>0)
 # Compare premultiplied appearance too, to avoid overclaiming transparent RGB.
 ap=(x[:,:,:3].astype(np.int32)*x[:,:,3,None]+127)//255;bp=(y[:,:,:3].astype(np.int32)*y[:,:,3,None]+127)//255
 return {'pixels':int(change.size),'different':int(change.sum()),'visibleDifferent':int((change&vis).sum()),'max':int(d.max()),'mean':round(float(d.mean()),6),'alphaMax':int(d[:,:,3].max()),'premulMean':round(float(np.abs(ap-bp).mean()),6),'encodedEqual':a==b}
report=[]
for rec in records:
 if rec['file'] not in meta:
  # Source header known from opaque fixture; malformed should reject actual WIC.
  data=(audit/'fixtures'/rec['file']).read_bytes();g=(641,379,0,0,641,379,641,379)
  got,ms=convert(data,g,0,1,4);report.append({'file':rec['file'],'name':rec['name'],'rejected':got is None});continue
 ref=audit/'outputs'/(rec['file'].replace('.','_')+'-'+rec['name']+'-electron.'+rec['format'])
 if not ref.exists():continue
 data=(audit/'fixtures'/rec['file']).read_bytes();g=geometry(rec);fmt=0 if rec['format']=='png' else 1;reference=ref.read_bytes()
 entry={'file':rec['file'],'name':rec['name'],'format':rec['format'],'geometry':g,'variants':[]}
 for mode in [0,1,2]:
  for interp in ([4,3,2,1] if g[-2:]!=g[4:6] else [4]):
   got,ms=convert(data,g,fmt,mode,interp)
   v={'premul':mode,'interp':interp,'ms':round(ms,3),'rejected':got is None}
   if got:v.update(diff(reference,got))
   entry['variants'].append(v)
 report.append(entry)
(root/'wic-parity.json').write_text(json.dumps(report,indent=2))
for r in report:
 if 'variants' not in r:print(r);continue
 best=min(r['variants'],key=lambda x:x.get('mean',1e9))
 print(r['file'],r['name'],'best',best.get('premul'),best.get('interp'),'different',best.get('different'),'mean',best.get('mean'),'max',best.get('max'),'alpha',best.get('alphaMax'),'ms',best.get('ms'))
ole.CoUninitialize()
