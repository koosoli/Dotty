from pathlib import Path
from PIL import Image
import sys
root=Path(__file__).parent
ref=Path(sys.argv[1])
cases={f'{a}-lilac-75-tools':f'avatar-{a}-pixel' for a in ('bunny','blob','robot','cat','ghost','clippy','hal')}
cases.update({'hal-ink-75-tools':'skin-ink','clippy-lilac-50-tools':'scale-50','clippy-lilac-150-tools':'scale-150'})
total=diff=0
for key,name in cases.items():
 a=Image.open(root/'captures'/f'{key}-full.png').convert('RGBA')
 b=Image.open(ref/f'{name}.png').convert('RGBA')
 assert a.size==b.size
 n=sum(p!=q for p,q in zip(a.getdata(),b.getdata()))
 total+=a.width*a.height;diff+=n
 print(key,'independent prior ref changed pixels:',n)
print('Independent earlier reference total exact',total-diff,'/',total)
assert diff==0
