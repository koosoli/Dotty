"""Build only source-generated shadow/UI base layers; never from full reference captures."""
import json,hashlib,sys
from pathlib import Path
from PIL import Image
root=Path(__file__).parent
out=root/'atlas';out.mkdir(exist_ok=True)
refout=root/'reference';refout.mkdir(exist_ok=True)
matrix=json.loads((root/'captures/matrix.json').read_text(encoding='utf-8'))
unique={}
lines=[]
for f in matrix:
    w,h=(144*f['size']+50)//100,(193*f['size']+50)//100
    key=f['id']
    base=Image.open(root/'captures'/f'{key}-base.png').convert('RGBA')
    assert base.size==(w,h)
    raw=base.tobytes()
    # Capture base only: derived from original local UI with entire body SVG group hidden.
    layer=hashlib.sha256(raw).hexdigest()
    if layer not in unique:
        (out/f'{layer}.rgba').write_bytes(raw)
        unique[layer]={'w':w,'h':h,'bytes':len(raw)}
    assert unique[layer]['w']==w and unique[layer]['h']==h
    # Full fixture is test oracle only, never packed into layer assets.
    full=Image.open(root/'captures'/f'{key}-full.png').convert('RGBA')
    assert full.size==(w,h)
    (refout/f'{key}.rgba').write_bytes(full.tobytes())
    lines.append(f'{key} {f["avatar"]} {f["theme"]} {f["size"]} {int(f["hide"])} {layer}')
(out/'cases.txt').write_text('\n'.join(lines)+'\n',encoding='ascii')
assets={}
for p in sorted((root/'app').rglob('*')):
    if p.is_file():assets[p.relative_to(root/'app').as_posix()]=hashlib.sha256(p.read_bytes()).hexdigest()
(out/'manifest.json').write_text(json.dumps({'renderer':'electron 45.8.2','dpi':96,'source_sha256':assets,'defaults':{'name':'Dotty','language':'en','systemDark':False,'animations':False,'greeting':False,'connected':False,'busy':False,'panel':'none','preferences':'fixture/preload.cjs'},'layers':unique,'cases':matrix},indent=2),encoding='utf-8')
print(len(matrix),'cases,',len(unique),'unique source-generated layers,',sum(x['bytes'] for x in unique.values()),'raw bytes; full references separate')
