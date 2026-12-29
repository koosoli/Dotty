from pathlib import Path
from PIL import Image
import json,hashlib,re
root=Path(__file__).parent
cap=root/'captures-d'
data=root/'second-data'
(data/'layers').mkdir(parents=True,exist_ok=True)
(data/'reference').mkdir(exist_ok=True)
m=json.loads((cap/'matrix.json').read_text(encoding='utf-8'))
assert len(m)==24
avatars=['bunny','blob','robot','cat','ghost','clippy','hal']
themes=['lilac','ocean','mint','rose','amber','slate','ink']
phases=['idle','hover','attention','work','call','hop']
assets={p.relative_to(root/'app').as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in (root/'app').rglob('*') if p.is_file()}
source_digest=hashlib.sha256(json.dumps(assets,sort_keys=True,separators=(',',':')).encode()).hexdigest()
token=int(source_digest[:16],16)
def prem(px):
 r,g,b,a=px
 return ((b*a+127)//255,(g*a+127)//255,(r*a+127)//255,a)
keys={}
lines=[]
blood=['// Generated exact phase-key allowlist for synthetic fixtures only.','@export("dotty_exact_phase_key") pub fn key(fixture:bool,source_token:u64,phase:u32,avatar:u32,theme:u32,size:u32,dpi:u32,flags:u32,elapsed:u64) -> u64 {',f'    if !fixture || source_token != {token}u64 {{ return 0 }}']
# Key requires synthetic fixture config; full manifest digest verified by host prior to any future route.
for idx,f in enumerate(m,1):
 ident=f['id'];w,h=f['physical']['width'],f['physical']['height']
 stored={}
 for kind in ('scene','hud','full'):
  img=Image.open(cap/f'{ident}-{kind}.png').convert('RGBA')
  assert img.size==(w,h)
  raw=bytes(x for px in img.getdata() for x in prem(px))
  dest=data/('reference' if kind=='full' else 'layers')
  (dest/f'{ident}-{kind}.pbgra').write_bytes(raw)
  if kind!='full':stored[kind]=hashlib.sha256(raw).hexdigest()
 flags=int(bool(f.get('tools')))|(2 if f.get('controlFlags',{}).get('showVoice',True)==False else 0)|(4 if f.get('controlFlags',{}).get('showCoding',True)==False else 0)
 ph,a,t=phases.index(f['phase']),avatars.index(f['avatar']),themes.index(f['theme'])
 blood.append(f'    if phase=={ph} && avatar=={a} && theme=={t} && size=={f["size"]} && dpi=={f["dpi"]} && flags=={flags} && elapsed=={f["t"]} {{ return {idx} }}')
 hop=next((x for x in f['timeline'] if x['name']=='WAAPI'),None)
 hy=float(hop['transform'].split(',')[-1].strip().rstrip(')')) if hop else 0
 lines.append(f'{ident} {idx} {token} {ph} {a} {t} {f["size"]} {f["dpi"]} {flags} {f["t"]} {w} {h} {len(f["tiles"])} {hy}')
 for tile in f['tiles']:
  p=tile['physical'];img=Image.open(cap/f'{ident}-tile-{tile["index"]}.png').convert('RGBA')
  assert img.size==(p['width'],p['height'])
  raw=bytes(x for px in img.getdata() for x in prem(px))
  name=f'{ident}-tile-{tile["index"]}.pbgra';(data/'layers'/name).write_bytes(raw)
  tile['sha256']=hashlib.sha256(raw).hexdigest()
  lines.append(f'{name} {p["x"]} {p["y"]} {p["width"]} {p["height"]}')
 f['layer_sha256']=stored; keys[ident]=f
blood+=['    0','}']
(data/'phase-generated.blood').write_text((root/'base.blood').read_text(encoding='utf-8-sig')+'\n'+'\n'.join(blood)+'\n',encoding='utf-8')
(data/'layers/cases.txt').write_text('\n'.join(lines)+'\n',encoding='ascii')
(data/'layers/manifest.json').write_text(json.dumps({'source_sha256':assets,'source_digest':source_digest,'renderer':'electron 45.8.2','fixture_only':True,'dpi_semantics':'Chromium CDP device scale factor and actual physical PNG dimensions verified; not Windows mixed-monitor runtime DPI','tile_policy':'8 DIP native pixel grid selected only from scene partial alpha or HUD alpha with one CSS-pixel safety halo; separately rendered source compositor crop before oracle','keys':keys},indent=2),encoding='utf-8')
print('Prepared',len(m),'source-keyed layer pairs, native exact phase lookup and tiling API; full references separate')
