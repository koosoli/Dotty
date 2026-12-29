"""Derive new component layers from two independent hidden current-source runs.
Never reads old raster, fixture profile or desktop. Output candidate stays disabled.
Requires exact source/build/version and full compositing/hit equality; no corrections.
"""
from pathlib import Path
import argparse,ctypes as C,hashlib,json,re
from PIL import Image
ap=argparse.ArgumentParser();ap.add_argument('candidate',type=Path);ap.add_argument('a',type=Path);ap.add_argument('b',type=Path);ap.add_argument('runtime',type=Path);ap.add_argument('binding',type=Path);ap.add_argument('out',type=Path);ap.add_argument('--approved-source-generation',action='store_true');args=ap.parse_args()
H=lambda f:hashlib.sha256(f.read_bytes()).hexdigest()
assert args.approved_source_generation,'Parent-authorized independent proof required'
root=args.candidate.resolve();a,b=(x.resolve() for x in (args.a,args.b));out=args.out.resolve();assert a.parent==b.parent==root and a!=b and a.name.startswith('idle-capture-synthetic-idle-') and b.name.startswith('idle-capture-synthetic-idle-') and not out.exists() and out.parent==root
source=json.loads(args.binding.read_text());assert source['route_enabled'] is False
actual={f.relative_to(root/'preview-ui-assets').as_posix():H(f) for f in (root/'preview-ui-assets').rglob('*') if f.is_file()};runtime_sha=source.get('runtime_dll_sha256',source.get('runtime100_dll_sha256'));assert actual==source['exact_source'] and H(root/'local-ui-script.h')==source['bootstrap_sha256'] and H(args.runtime)==runtime_sha
if 'settings_capability_sha256' in source:assert H(root/'settings-panel-capabilities.hpp')==source['settings_capability_sha256']
if 'local_source_sha256' in source:
 provenance=json.loads((root/'fixture-source-provenance.json').read_text());assert provenance['base_local_source']==source['local_source_sha256'];assert all(H(root/k)==v for k,v in provenance['files'].items())
# Test fixture binary and two successful bounded hidden logs, not browser profiles.
fixture=root/'fixture-hidden-idle.exe';assert fixture.is_file();binary=H(fixture)
for run in (a,b):
 marker=run.name.removeprefix('idle-capture-');lines=(root/(marker+'.stdout.log')).read_text().strip().splitlines();assert lines and lines[-1].startswith('PASS actual hidden native current source 32 independent source scene/HUD and full local renderer frames and semantic masks;');assert all(re.fullmatch(r'INIT stage=(?:environment|profile options|composition controller|composition target|local mapping|permission isolation|local bootstrap|local navigation|ready) elapsed_ms=\d+',v) for v in lines[:-1])
 assert (root/(marker+'.stderr.log')).read_text().strip()==''
versions=[(x/'webview-version.txt').read_text() for x in (a,b)];assert versions[0]==versions[1] and re.fullmatch(r'\d+(?:\.\d+){3}',versions[0]);version=versions[0]
rows=[(dpi,t,tone,f'idle-bunny-{t}-{dpi}-135-lilac-{tone}') for dpi in (96,144) for t in (0,350,700,1050,1400,1750,2100,2450) for tone in ('light','dark')];expected={'webview-version.txt'}|{name+s for _,_,_,name in rows for s in ('-scene.png','-hud.png','-full.png','.dom-mask')}
for run in (a,b):assert {f.name for f in run.iterdir() if f.is_file()}==expected and all(f.is_file() and not f.is_symlink() for f in run.iterdir())
def frame(path):
 im=Image.open(path).convert('RGBA');out=bytearray()
 for r,g,b,a in im.getdata():out.extend(((b*a+127)//255,(g*a+127)//255,(r*a+127)//255,a))
 return im.size,bytes(out)
P=C.POINTER(C.c_uint8);U=C.c_uint64;A=lambda b:(C.c_uint8*len(b)).from_buffer_copy(b)
d=C.CDLL(str(args.runtime.resolve()));d.dotty_dynamic_compose.argtypes=[P,U,P,U,P,U];d.dotty_dynamic_compose.restype=U;d.dotty_hit_gate.argtypes=[P,U,P,U,P,U];d.dotty_hit_gate.restype=U;assert d.blood_thread_enter()==0
can={};proof=[];count=0
try:
 for dpi,t,tone,name in rows:
  read=lambda run:tuple(frame(run/(name+s)) for s in ('-scene.png','-hud.png','-full.png'))+((run/(name+'.dom-mask')).read_bytes(),)
  x,y=read(a),read(b);assert x==y,'Independent current-source frame differs '+name
  (size,scene),(wh,hud),(wf,full),dom=x;w,h=size;n=w*h*4;assert size==wh==wf==((194,261)if dpi==96 else(291,392)) and len(scene)==len(hud)==len(full)==n and len(dom)==n//4
  assert any(full[3::4]) and any(v==0 for v in full[3::4]) and set(dom)=={0,1}
  # Connected idle has no actual HUD. If not exact, keep current DComp;
  # never patch source layers using full oracle pixels.
  assert not any(hud),'Nonempty HUD needs separate exact composition proof'
  outbuf=(C.c_uint8*n)();mask=(C.c_uint8*(n//4))()
  assert d.dotty_dynamic_compose(A(scene),n,A(hud),n,outbuf,n)==n and bytes(outbuf)==full,'Full oracle mismatch '+name
  alpha=bytes(v if i%4==3 else 0 for i,v in enumerate(bytes(outbuf)))
  assert d.dotty_hit_gate(A(dom),len(dom),A(alpha),n,mask,len(mask))==len(mask) and bytes(mask)==bytes(k if q else 0 for k,q in zip(dom,alpha[3::4]))
  key=(0,700,1400,700)[t//700];v=(size,scene,hud,alpha,dom);k=(dpi,key)
  if k in can:assert can[k]==v,'source plateau/dark alias mismatch '+name
  else:can[k]=v
  count+=w*h;proof.append({'id':name,'full_sha256':hashlib.sha256(full).hexdigest(),'dom_sha256':hashlib.sha256(dom).hexdigest()})
 assert d.blood_last_trap_code()==0
finally:d.blood_thread_leave()
assert len(can)==6
identity={'schema':'dotty-current-webview-connected-idle-v1','source_sha256':actual,'bootstrap_sha256':source['bootstrap_sha256'],'runtime_sha256':runtime_sha,'runtime_export_count':source.get('runtime_export_count',100),'fixture_sha256':binary,'webview_version':version,'proof':proof,'independent_runs':2,'full_frame_count':64,'pixels_compared_per_run':count,'timing_token':source['source_token'],'route_enabled':False}
# New visual identity, never assign old source token; scheduler's original
# source_token remains timing ABI version and is independently pinned.
digest=hashlib.sha256(json.dumps(identity,sort_keys=True,separators=(',',':')).encode()).hexdigest();identity['visual_digest']=digest;identity['visual_token']=int(digest[:16],16);assert identity['visual_token']!=source['source_token']
out.mkdir();assets=out/'connected-idle-assets';assets.mkdir();files={};cases=[]
for (dpi,key),(size,scene,hud,alpha,dom) in sorted(can.items()):
 id=f'connected-idle-bunny-{key}-{dpi}-135-lilac-webview';w,h=size
 for ext,data in [('scene.pbgra',scene),('hud.pbgra',hud),('alpha',alpha),('dom',dom)]:
  f=assets/(id+'.'+ext);f.write_bytes(data);files[f.name]=H(f)
 cases.append({'id':id,'kind':'source-connected-idle-webview','avatar':0,'theme':0,'size':135,'dpi':dpi,'phase':6,'flags':0,'elapsed':key,'w':w,'h':h,'tiles':[],'visual_token':identity['visual_token'],'sampleOnly':True})
manifest={'schema':'dotty-current-webview-connected-idle-atlas-v1','provenance':identity,'cases':cases,'files':files};(assets/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n');print('PASS independent current-source compositor exact;',len(cases),'new visual keys, route disabled; no old alias')
