from pathlib import Path
from PIL import Image
import json,hashlib
root=Path(__file__).parent
m=json.loads((root/'captures/matrix.json').read_text(encoding='utf-8'))
assert len(m)==20
def prem(px):
 r,g,b,a=px
 return ((b*a+127)//255,(g*a+127)//255,(r*a+127)//255,a)
keys={}
lines=[]
for f in m:
 ident=f['id']
 stored={}
 for kind in ('scene','hud','full'):
  img=Image.open(root/'captures'/f'{ident}-{kind}.png').convert('RGBA')
  assert img.size==(f['physical']['width'],f['physical']['height'])
  raw=bytes(x for px in img.getdata() for x in prem(px))
  dest=root/('reference' if kind=='full' else 'layers')
  p=dest/f'{ident}-{kind}.pbgra'
  p.write_bytes(raw)
  if kind!='full':stored[kind]=hashlib.sha256(raw).hexdigest()
 f['layer_sha256']=stored
 keys[ident]=f
 lines.append(f'{ident} {f["physical"]["width"]} {f["physical"]["height"]}')
(root/'layers/cases.txt').write_text('\n'.join(lines)+'\n',encoding='ascii')
assets={p.relative_to(root/'app').as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in (root/'app').rglob('*') if p.is_file()}
(root/'layers/manifest.json').write_text(json.dumps({'source_sha256':assets,'renderer':'electron 45.8.2','dpi_semantics':'Chromium CDP device scale factor verified innerWidth/Height/devicePixelRatio and actual physical PNG dimensions; not Windows monitor runtime DPI','fixture_only':True,'keys':keys},indent=2),encoding='utf-8')
print('Prepared',len(m),'source-only layer pairs; full references separate')
