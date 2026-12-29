"""Compare native DLL output against prior synthetic Electron fixtures; no capture."""
import argparse,json
from pathlib import Path
from PIL import Image
HERE=Path(__file__).parent
parser=argparse.ArgumentParser()
parser.add_argument('references',type=Path)
args=parser.parse_args()
meta=json.loads((HERE/'grid-source.json').read_text(encoding='utf-8'))
def prem(p):
 r,g,b,a=p
 return ((b*a+127)//255,(g*a+127)//255,(r*a+127)//255,a)
tot=[0]*8
for name,theme,size,ref in [(n,'lilac',75,'avatar-'+n+'-pixel') for n in meta['avatars']]+[('clippy','lilac',50,'scale-50'),('clippy','lilac',150,'scale-150'),('hal','ink',75,'skin-ink')]:
 w,h=(144*size+50)//100,(193*size+50)//100
 stem=HERE/'build'/f'{name}-{theme}-{size}'
 body=list(Image.frombytes('RGBA',(w,h),Path(str(stem)+'-body.rgba').read_bytes()).getdata())
 shadow=list(Image.frombytes('RGBA',(w,h),Path(str(stem)+'-shadow.rgba').read_bytes()).getdata())
 pic=Image.open(args.references/(ref+'.png')).convert('RGBA')
 assert pic.size==(w,h)
 refpx=list(pic.getdata())
 pre=list(Image.frombytes('RGBA',(w,h),Path(str(stem)+'-shadow.pbgra').read_bytes()).getdata())
 assert pre==list(map(prem,shadow))
 palette={tuple(bytes.fromhex(c['rgba'][meta['themes'].index(theme)])) for c in meta['palette'].values()}
 palette.discard((0,0,0,0))
 mask=[i for i in range(len(body)) if i//w<h-36*size/100 and (body[i][3]>0 or refpx[i] in palette)]
 bodymatch=sum(body[i]==refpx[i] for i in mask)
 shmask=[i for i in range(len(body)) if int(103*size/75)<=i//w<=int(114*size/75) and (0<shadow[i][3]<255 or 0<refpx[i][3]<255)]
 shmatch=sum(shadow[i]==refpx[i] for i in shmask)
 whole=sum(a==b for a,b in zip(shadow,refpx))
 prewhole=sum(a==prem(b) for a,b in zip(pre,refpx))
 mismatch=sum(a!=b for a,b in zip(shadow,refpx))
 print(f'{name:7} {theme:5} {size:3}: body={bodymatch}/{len(mask)} shadow={shmatch}/{len(shmask)} wholeRGBA={whole}/{len(body)} wholePBGRA={prewhole}/{len(body)} mismatches={mismatch}')
 for j,value in enumerate([bodymatch,len(mask),shmatch,len(shmask),whole,len(body),prewhole,mismatch]):tot[j]+=value
print('TOTAL body %d/%d shadow %d/%d wholeRGBA %d/%d wholePBGRA %d mismatches %d'%tuple(tot))
assert tot[0]==tot[1]
assert tot[7]>0,'Approximate shadow/layout now exact? Re-evaluate, but do not automatically enable live route.'
