from pathlib import Path
from PIL import Image
import json
root=Path(__file__).parent
a=root/'captures-c';b=root/'captures-d'
m=json.loads((a/'matrix.json').read_text());n=json.loads((b/'matrix.json').read_text())
assert len(m)==len(n)==24
def prem(px):
 r,g,b,a=px
 return ((b*a+127)//255,(g*a+127)//255,(r*a+127)//255,a)
def image(p):return list(map(prem,Image.open(p).convert('RGBA').getdata()))
different=0;exact=0;total=0
for x,y in zip(m,n):
 assert x['id']==y['id']
 k=x['id']; timeline=x['timeline']==y['timeline'];td=x['tiles']==y['tiles']
 af,bf=image(a/f'{k}-full.png'), image(b/f'{k}-full.png')
 diff=sum(p!=q for p,q in zip(af,bf));total+=len(af);different+=diff
 layerdiff=sum(sum(p!=q for p,q in zip(image(a/f'{k}-{layer}.png'),image(b/f'{k}-{layer}.png'))) for layer in ('scene','hud'))
 tile_diff=sum(sum(p!=q for p,q in zip(image(a/f'{k}-tile-{tile["index"]}.png'),image(b/f'{k}-tile-{tile["index"]}.png'))) for tile in x['tiles']) if td else -1
 print(k,'full',diff,'layers',layerdiff,'tiles',tile_diff,'timeline',timeline,'layout',td)
 exact+=diff==0 and layerdiff==0 and tile_diff==0 and timeline and td
print('Cross-run exact all assets/timeline',exact,'/',len(m),'full PBGRA',total-different,'/',total)
