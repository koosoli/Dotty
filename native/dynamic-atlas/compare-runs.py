from PIL import Image
from pathlib import Path
import json
root=Path(__file__).parent
a=root/'captures';b=root/'captures-refined'
m=json.loads((a/'matrix.json').read_text());n=json.loads((b/'matrix.json').read_text())
assert len(m)==len(n)==20
for x,y in zip(m,n):
 assert x['id']==y['id']
 diff=sum(p!=q for p,q in zip(Image.open(a/(x['id']+'-full.png')).convert('RGBA').getdata(),Image.open(b/(y['id']+'-full.png')).convert('RGBA').getdata()))
 print(x['id'],diff,'changed pixels, timeline identity',x['timeline']==y['timeline'])
