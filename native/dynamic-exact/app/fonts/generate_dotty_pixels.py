"""Generate the original Dotty Pixels outline font (hand-authored pixel grid)."""
from pathlib import Path
import unicodedata
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen

# Original 5x7 forms; 0=empty, 1=filled, slash separates rows.
raw = """
A 01110/10001/10001/11111/10001/10001/10001
B 11110/10001/10001/11110/10001/10001/11110
C 01111/10000/10000/10000/10000/10000/01111
D 11110/10001/10001/10001/10001/10001/11110
E 11111/10000/10000/11110/10000/10000/11111
F 11111/10000/10000/11110/10000/10000/10000
G 01111/10000/10000/10111/10001/10001/01111
H 10001/10001/10001/11111/10001/10001/10001
I 111/010/010/010/010/010/111
J 00111/00010/00010/00010/10010/10010/01100
K 10001/10010/10100/11000/10100/10010/10001
L 10000/10000/10000/10000/10000/10000/11111
M 10001/11011/10101/10101/10001/10001/10001
N 10001/11001/10101/10011/10001/10001/10001
O 01110/10001/10001/10001/10001/10001/01110
P 11110/10001/10001/11110/10000/10000/10000
Q 01110/10001/10001/10001/10101/10010/01101
R 11110/10001/10001/11110/10100/10010/10001
S 01111/10000/10000/01110/00001/00001/11110
T 11111/00100/00100/00100/00100/00100/00100
U 10001/10001/10001/10001/10001/10001/01110
V 10001/10001/10001/10001/10001/01010/00100
W 10001/10001/10001/10101/10101/11011/10001
X 10001/10001/01010/00100/01010/10001/10001
Y 10001/10001/01010/00100/00100/00100/00100
Z 11111/00001/00010/00100/01000/10000/11111
a 00000/00000/01110/00001/01111/10001/01111
b 10000/10000/10110/11001/10001/10001/11110
c 00000/00000/01111/10000/10000/10000/01111
d 00001/00001/01101/10011/10001/10001/01111
e 00000/00000/01110/10001/11111/10000/01111
f 0011/0100/1110/0100/0100/0100/0100
g 00000/00000/01111/10001/10001/01111/00001/10001/01110
h 10000/10000/10110/11001/10001/10001/10001
i 010/000/110/010/010/010/111
j 001/000/001/001/001/001/001/101/010
k 10000/10000/10010/10100/11000/10100/10010
l 110/010/010/010/010/010/111
m 00000/00000/11010/10101/10101/10001/10001
n 00000/00000/10110/11001/10001/10001/10001
o 00000/00000/01110/10001/10001/10001/01110
p 00000/00000/11110/10001/10001/11110/10000/10000/10000
q 00000/00000/01111/10001/10001/01111/00001/00001/00001
r 00000/00000/10110/11001/10000/10000/10000
s 00000/00000/01111/10000/01110/00001/11110
t 0100/0100/1110/0100/0100/0101/0010
u 00000/00000/10001/10001/10001/10011/01101
v 00000/00000/10001/10001/10001/01010/00100
w 00000/00000/10001/10001/10101/10101/01010
x 00000/00000/10001/01010/00100/01010/10001
y 00000/00000/10001/10001/10001/01111/00001/10001/01110
z 00000/00000/11111/00010/00100/01000/11111
0 01110/10001/10011/10101/11001/10001/01110
1 010/110/010/010/010/010/111
2 01110/10001/00001/00110/01000/10000/11111
3 11110/00001/00001/01110/00001/00001/11110
4 00010/00110/01010/10010/11111/00010/00010
5 11111/10000/10000/11110/00001/00001/11110
6 01110/10000/10000/11110/10001/10001/01110
7 11111/00001/00010/00100/01000/01000/01000
8 01110/10001/10001/01110/10001/10001/01110
9 01110/10001/10001/01111/00001/00001/01110
! 1/1/1/1/1/0/1
? 01110/10001/00001/00010/00100/00000/00100
. 0/0/0/0/0/0/1
, 00/00/00/00/00/01/01/10
: 0/0/1/0/0/1/0
; 00/00/01/00/00/01/01/10
- 000/000/000/111/000/000/000
_ 00000/00000/00000/00000/00000/00000/11111
+ 00000/00100/00100/11111/00100/00100/00000
= 00000/00000/11111/00000/11111/00000/00000
/ 00001/00001/00010/00100/01000/10000/10000
( 001/010/100/100/100/010/001
) 100/010/001/001/001/010/100
[ 111/100/100/100/100/100/111
] 111/001/001/001/001/001/111
{ 0011/0100/0100/1000/0100/0100/0011
} 1100/0010/0010/0001/0010/0010/1100
< 0001/0010/0100/1000/0100/0010/0001
> 1000/0100/0010/0001/0010/0100/1000
@ 01110/10001/10111/10101/10111/10000/01111
# 01010/11111/01010/01010/11111/01010/00000
$ 00100/01111/10100/01110/00101/11110/00100
% 11001/11010/00100/00100/01000/10011/10011
& 01100/10010/10100/01000/10101/10010/01101
* 00000/10101/01110/11111/01110/10101/00000
| 1/1/1/1/1/1/1
~ 00000/00000/01001/10110/00000/00000/00000
^ 00100/01010/10001/00000/00000/00000/00000
' 1/1/1/0/0/0/0
" 101/101/101/000/000/000/000
` 10/01/00/00/00/00/00
\\ 10000/10000/01000/00100/00010/00001/00001
ß 01110/10001/10010/10100/10010/10001/10110
€ 00111/01000/11110/01000/11110/01000/00111
£ 00110/01000/01000/11110/01000/01000/11111
° 010/101/010/000/000/000/000
… 00000/00000/00000/00000/00000/00000/10101
× 00000/10001/01010/00100/01010/10001/00000
· 0/0/0/1/0/0/0
↗ 00111/00011/00101/01000/10000/00000/00000
← 00100/01000/11111/01000/00100/00000/00000
→ 00100/00010/11111/00010/00100/00000/00000
"""
patterns={ord(c):v.split('/') for c,v in (line.split() for line in raw.strip().splitlines())}
patterns[32]=['000']*7
patterns[160]=patterns[32]
for c,source in {'–':'-','—':'-','−':'-','’':"'",'‘':"'",'“':'"','”':'"','„':'"','«':'<','»':'>','•':'·','✓':'v'}.items():patterns[ord(c)]=patterns[ord(source)]
# Original diacritics on top of existing letters; support Western European accents.
marks={'\u0308':['01010','00000'],'\u0301':['00010','00100'],'\u0300':['01000','00100'],'\u0302':['00100','01010'],'\u0303':['01001','10110'],'\u030a':['00100','01010']}
for cp in range(0xc0,0x180):
    parts=unicodedata.normalize('NFD',chr(cp))
    if len(parts)!=2 or ord(parts[0]) not in patterns or parts[1] not in marks:continue
    base=patterns[ord(parts[0])]
    # Keep accent above cap height; lowercase has vacant top rows.
    w=max(len(base[0]),5)
    def center(row):return row.center(w,'0')
    base=[center(r) for r in base]
    mark=[center(r) for r in marks[parts[1]]]
    patterns[cp]=mark+base
# FontBuilder uses a 1000 unit em; each pixel is an exact 100-unit square.
fb=FontBuilder(1000,isTTF=True)
names={cp:('space' if cp==32 else 'uni%04X'%cp) for cp in patterns}
fb.setupGlyphOrder(['.notdef']+list(names.values()))
fb.setupCharacterMap(names)
glyphs={};metrics={}
for cp,rows in [(-1,['11111','10001','10101','10101','10101','10001','11111'])]+list(patterns.items()):
    name='.notdef' if cp==-1 else names[cp]
    pen=TTGlyphPen(None)
    extra=2 if cp>=0 and len(rows)>7 and unicodedata.normalize('NFD',chr(cp))!=chr(cp) else 0
    # Merge neighbouring pixel squares by cancelling shared edges. A single
    # exterior boundary prevents subpixel anti-alias seams between adjoining pixels.
    edges=set()
    for iy,row in enumerate(rows):
        for ix,pixel in enumerate(row):
            if pixel=='1':
                x=ix;y=6-iy+extra
                corners=[(x,y),(x,y+1),(x+1,y+1),(x+1,y)]
                for u,v in zip(corners,corners[1:]+corners[:1]):
                    if (v,u) in edges:edges.remove((v,u))
                    else:edges.add((u,v))
    dirs=[(1,0),(0,1),(-1,0),(0,-1)]
    def direction(u,v):return dirs.index((v[0]-u[0],v[1]-u[1]))
    def pt(v):return (50+100*v[0],100*v[1])
    while edges:
        u,v=min(edges);start=u;edges.remove((u,v))
        pen.moveTo(pt(u));pen.lineTo(pt(v))
        while v!=start:
            candidates=[e for e in edges if e[0]==v]
            if not candidates:raise ValueError((cp,u,v))
            prev=direction(u,v)
            e=min(candidates,key=lambda e:[3,0,1,2].index((direction(*e)-prev)%4))
            edges.remove(e);u,v=e;pen.lineTo(pt(v))
        pen.closePath()
    glyphs[name]=pen.glyph();metrics[name]=(100*(max(map(len,rows))+1),50 if any('1' in r for r in rows) else 0)
fb.setupGlyf(glyphs);fb.setupHorizontalMetrics(metrics)
fb.setupHorizontalHeader(ascent=900,descent=-200)
fb.setupNameTable({'familyName':'Dotty Pixels','styleName':'Regular','uniqueFontIdentifier':'DottyPixels-1.0','fullName':'Dotty Pixels Regular','psName':'DottyPixels-Regular','version':'Version 1.0','copyright':'Original font drawn for Dotty; no third-party font material.','licenseDescription':'CC0 1.0 Universal','licenseInfoURL':'https://creativecommons.org/publicdomain/zero/1.0/'})
fb.setupOS2(sTypoAscender=900,sTypoDescender=-200,usWinAscent=900,usWinDescent=200)
fb.setupPost();fb.setupMaxp()
fb.save(str(Path(__file__).with_name('DottyPixels.ttf')))
