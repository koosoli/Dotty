from pathlib import Path
from PIL import Image
import json
root=Path(__file__).parent
matrix=json.loads((root/'captures-refined/matrix.json').read_text(encoding='utf-8'))
def prem(px):
 r,g,b,a=px
 return ((b*a+127)//255,(g*a+127)//255,(r*a+127)//255,a)
def over(bot,top,mode):
 a=top[3];inv=255-a
 if mode==0:return tuple(top[i]+(bot[i]*inv+127)//255 for i in range(4))
 if mode==1:return tuple(top[i]+(bot[i]*(256-a)>>8) for i in range(4))
 if mode==2:return tuple(top[i]+(bot[i]*(256-a)+128>>8) for i in range(4))
 if mode==3:return tuple(top[i]+(bot[i]*inv)//255 for i in range(4))
tot=[0]*4
for f in matrix:
 p=[]
 for kind in ('scene','hud','full'):
  img=Image.open(root/'captures-refined'/f'{f["id"]}-{kind}.png').convert('RGBA')
  assert img.size==(f['physical']['width'],f['physical']['height'])
  p.append([prem(px) for px in img.getdata()])
 scene,hud,full=p
 overlaps=sum(bool(a[3] and b[3]) for a,b in zip(scene,hud))
 diff=[sum(over(a,b,m)!=c for a,b,c in zip(scene,hud,full)) for m in range(4)]
 print(f['id'],len(full),'overlap',overlaps,'changed',diff,'max errors',max(max(abs(x-y) for x,y in zip(over(a,b,0),c)) for a,b,c in zip(scene,hud,full)))
 tot=[a+b for a,b in zip(tot,diff)]
print('Total mismatches',tot)
