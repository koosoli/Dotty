from pathlib import Path
from PIL import Image
import json,hashlib
root=Path(__file__).parent
m=json.loads((root/'captures/matrix.json').read_text())
assert len(m)==16
lines=[]
for f in m:
 k=f['id'];w,h=f['physical']['width'],f['physical']['height']
 raw=(root/'captures'/f'{k}.dom-mask').read_bytes()
 img=Image.open(root/'captures'/f'{k}.png').convert('RGBA')
 assert img.size==(w,h) and len(raw)==w*h
 rgba=img.tobytes()
 gate=bytes(raw[j] if rgba[j*4+3] else 0 for j in range(len(raw)))
 assert gate.count(1)>0
 if f['mode']=='hidden':assert not any(v>1 for v in gate)
 if f['mode']=='limited':assert not any(v in (3,4,6) for v in gate)
 if f['mode']=='unread':assert 11 in gate
 if f['mode'] in ('tools','hover'):assert set(range(1,8)).issubset(gate) and 9 in gate and 10 in gate
 assert 8 not in gate # Quit lives in settings, not collapsed source.
 for suffix,data in [('dom',raw),('rgba',rgba),('mask',gate)]:
  (root/'maps'/f'{k}.{suffix}').write_bytes(data)
 lines.append(f'{k} {f["size"]} {f["dpi"]} {w} {h}')
 print(k,'hit',sum(v!=0 for v in gate),'transparent',sum(rgba[j*4+3]==0 for j in range(len(raw))),'decorative',sum(rgba[j*4+3]!=0 and gate[j]==0 for j in range(len(raw))))
(root/'maps/cases.txt').write_text('\n'.join(lines)+'\n',encoding='ascii')
(root/'maps/manifest.json').write_text(json.dumps({'fixtures':m,'policy':'DOM source painted art and actual control IDs, alpha-nonzero gate; shadow/empty transparent noninteractive; no live route','source_sha256':{p.relative_to(root/'app').as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in (root/'app').rglob('*') if p.is_file()}},indent=2),encoding='utf-8')
