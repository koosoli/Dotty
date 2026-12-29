"""Prepare trusted synthetic frame data. No production/source screenshot references in runtime files."""
from pathlib import Path
from PIL import Image
import json,sys,hashlib,shutil
root=Path(__file__).parent
repo=Path(sys.argv[1])
static=repo/'dist/agent-native-atlas'
dynamic=repo/'dist/agent-native-dynamic-exact'
hit=repo/'dist/agent-native-hit'
metadata=json.loads((dynamic/'layers/manifest.json').read_text())
digest=metadata['source_digest'];token=int(digest[:16],16)
avatars=['bunny','blob','robot','cat','ghost','clippy','hal']
themes=['lilac','ocean','mint','rose','amber','slate','ink']
phases=['idle','hover','attention','work','call','hop']
cases=[];lines=[]
def pbgra(raw):
 return bytes(i for j in range(0,len(raw),4) for i in ((raw[j+2]*raw[j+3]+127)//255,(raw[j+1]*raw[j+3]+127)//255,(raw[j]*raw[j+3]+127)//255,raw[j+3]))
def image(p):return Image.open(p).convert('RGBA')
def common(id,raw,dom,w,h):
 assert len(raw)==w*h*4 and len(dom)==w*h
 gate=bytes(dom[i] if raw[i*4+3] else 0 for i in range(len(dom)))
 assert gate.count(1)>0
 (root/'frames'/f'{id}.dom').write_bytes(dom)
 # Only semantic mask and source alpha used in native hit gate. Do not retain source body RGB as a runtime asset.
 alpha=bytes(v for i in range(0,len(raw),4) for v in (0,0,0,raw[i+3]))
 (root/'frames'/f'{id}.alpha').write_bytes(alpha)
 (root/'reference'/f'{id}.expected-mask').write_bytes(gate)
 (root/'reference'/f'{id}.expected-pbgra').write_bytes(pbgra(raw))
 return hashlib.sha256(raw[3::4]).hexdigest()
staticlines={}
for ln in (static/'atlas/cases.txt').read_text().splitlines():
 i,a,t,s,hide,layer=ln.split();staticlines[i]=(int(a),int(t),int(s),int(hide),layer)
for ident,hitid in [('bunny-lilac-75-hidden','bunny-75-96-hidden'),('bunny-lilac-75-tools','bunny-75-96-tools'),('hal-lilac-75-hidden','hal-75-96-hidden'),('clippy-lilac-50-tools','clippy-50-96-tools'),('clippy-lilac-150-tools','clippy-150-96-tools')]:
 a,t,s,hide,layer=staticlines[ident];ref=image(static/'captures'/f'{ident}-full.png');hitimg=image(hit/'captures'/f'{hitid}.png')
 assert ref.size==hitimg.size and ref.tobytes()==hitimg.tobytes()
 w,h=ref.size;raw=ref.tobytes();dom=(hit/'captures'/f'{hitid}.dom-mask').read_bytes()
 alpha=common(ident,raw,dom,w,h)
 shutil.copyfile(static/'atlas'/f'{layer}.rgba',root/'frames'/f'{ident}.base')
 f={'id':ident,'kind':'static','avatar':a,'theme':t,'size':s,'dpi':96,'phase':0,'flags':int(not hide),'elapsed':0,'w':w,'h':h,'alpha_sha256':alpha,'tiles':[]}
 cases.append(f)
dynamicids=['work-robot-740-96-75-lilac','call-clippy-900-144-75-lilac','hop-clippy-121-96-75-lilac','idle-hal-0-144-75-lilac']
captured={f['id']:f for f in json.loads((root/'captures/matrix.json').read_text())}
for ident in dynamicids:
 f=metadata['keys'][ident];ref=image(dynamic/'captures-c'/f'{ident}-full.png')
 if ident=='idle-hal-0-144-75-lilac':
  hitimg=image(hit/'captures/hal-75-144-hidden.png');dom=(hit/'captures/hal-75-144-hidden.dom-mask').read_bytes()
 else:
  hitimg=image(root/'captures'/f'{ident}-full.png');dom=(root/'captures'/f'{ident}.dom-mask').read_bytes()
  assert captured[ident]['timeline']==f['timeline']
 assert ref.size==hitimg.size and ref.tobytes()==hitimg.tobytes(),ident
 raw=ref.tobytes();w,h=ref.size;alpha=common(ident,raw,dom,w,h)
 for suffix in ('scene','hud'):
  memcpy=dynamic/'layers'/f'{ident}-{suffix}.pbgra';shutil.copyfile(memcpy,root/'frames'/f'{ident}.{suffix}.pbgra')
 tiles=[]
 for t in f['tiles']:
  p=t['physical'];name=f'{ident}-tile-{t["index"]}.pbgra';shutil.copyfile(dynamic/'layers'/name,root/'frames'/name);tiles.append([name,p['x'],p['y'],p['width'],p['height']])
 cases.append({'id':ident,'kind':'dynamic','avatar':avatars.index(f['avatar']),'theme':themes.index(f['theme']),'size':f['size'],'dpi':f['dpi'],'phase':phases.index(f['phase']),'flags':0,'elapsed':f['t'],'w':w,'h':h,'tiles':tiles,'alpha_sha256':alpha})
for f in cases:
 lines.append(' '.join(str(f[k]) for k in ('id','kind','avatar','theme','size','dpi','phase','flags','elapsed','w','h'))+' '+str(token)+' '+str(len(f['tiles'])))
 for tile in f['tiles']:lines.append(' '.join(map(str,tile)))
(root/'frames/cases.txt').write_text('\n'.join(lines)+'\n',encoding='ascii')
manifest={'source_digest':digest,'source_sha256':metadata['source_sha256'],'cases':cases,'frame_sha256':{p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in (root/'frames').iterdir() if p.is_file()}}
(root/'frames/manifest.json').write_text(json.dumps(manifest,indent=2),encoding='utf-8')
print(len(cases),'exact source-matched frame + pose-specific hit keys; full references separate')
