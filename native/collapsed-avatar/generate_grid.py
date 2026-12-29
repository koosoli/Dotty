"""Extract axis-aligned original SVG art as semantic 26x26 idle-pose cells.
No screenshots, no new artwork: only the current checked-in avatar source.
Unsupported SVG commands/strokes/opacity are refused rather than approximated.
"""
from pathlib import Path
from lxml import etree
import re, json, string, subprocess
HERE=Path(__file__).parent
ROOT=HERE/'source-assets'
html=(ROOT/'avatar.html').read_text(encoding='utf-8')
css=(ROOT/'avatar.css').read_text(encoding='utf-8')
shadow=re.search(r'<ellipse class="shadow"[^>]*/>',html)
if not shadow:raise ValueError('missing shadow source')
shadow_node=etree.fromstring(shadow.group())
if dict(shadow_node.attrib)!={'class':'shadow','cx':'68','cy':'122','rx':'43','ry':'5.6','fill':'#141024','opacity':'.23'}:raise ValueError('shadow source changed; re-audit raster formula')
avatars=['bunny','blob','robot','cat','ghost','clippy','hal']
themes=['lilac','ocean','mint','rose','amber','slate','ink']
palette=['transparent']
codes=string.digits+string.ascii_uppercase+string.ascii_lowercase+'-+'
def token(value):
    if value not in palette:palette.append(value)
    return codes[palette.index(value)]
def path_polygons(d):
    # Current pixel source consists only of absolute M/H/V/Z shapes. Fail closed if changed.
    parts=re.findall(r'[A-Za-z]|-?\d+(?:\.\d+)?',d)
    if ''.join(parts)!=re.sub(r'[\s,]','',d):raise ValueError(d)
    polygons=[];p=[];i=0
    while i<len(parts):
        op=parts[i];i+=1
        if op=='M':
            if p:raise ValueError('unclosed path')
            point=(float(parts[i]),float(parts[i+1]));i+=2;p=[point]
        elif op=='H':
            point=(float(parts[i]),point[1]);i+=1;p.append(point)
        elif op=='V':
            point=(point[0],float(parts[i]));i+=1;p.append(point)
        elif op=='Z':
            polygons.append(p);p=[]
        else:raise ValueError('unsupported SVG operation '+op)
    if p:raise ValueError('unclosed path')
    return polygons
def inside(polys,x,y,evenodd):
    w=0
    for p in polys:
        for (ax,ay),(bx,by) in zip(p,p[1:]+p[:1]):
            if (ay<=y<by or by<=y<ay) and x<ax+(y-ay)*(bx-ax)/(by-ay):
                w+=1 if by>ay else -1
    return (w%2!=0) if evenodd else w!=0
def group_source(n,prop=False):
    opening=(re.search(r'<g class="laptop-prop"[^>]*>',html).group() if prop else f'<g id="art-pixel-{n}">')
    start=html.index(opening)+len(opening)
    depth=1
    for m in re.finditer(r'<g(?:\s[^>]*|)>|</g>',html[start:]):
        depth+=-1 if m.group()=='</g>' else 1
        if depth==0:return html[start:start+m.start()]
    raise ValueError(n)
def grid_for(n,layer=None):
    tree=etree.fromstring(('<svg xmlns="http://www.w3.org/2000/svg">'+group_source(n,layer is not None)+'</svg>').encode())
    w,h=(71,33) if layer is not None else (26,26)
    grid=['0']*(w*h)
    def draw(node,inherited="#000000"):
        kind=etree.QName(node).localname
        if 'pixel-brain' in node.get('class','').split():return
        if kind in ('svg','g'):
            transform=node.get('transform')
            if transform not in (None,'translate(3 1) scale(5)'):raise ValueError(transform)
            for x in node:draw(x,node.get("fill",inherited))
            return
        if kind not in ('path','rect') or node.get('stroke') or node.get('opacity'):raise ValueError(etree.tostring(node))
        if layer is not None:
            classes=node.get('class','').split()
            which=next((x for x in ('typing-line','typing-cursor','left-paw','right-paw') if x in classes),'base')
            if which!=layer:return
        fill=node.get('fill',inherited)
        if not fill or fill=='none':raise ValueError('bad fill')
        t=token(fill)
        if kind=='rect':
            x,y,rw,rh=[float(node.get(k)) for k in ('x','y','width','height')]
            polys=[[(x,y),(x+rw,y),(x+rw,y+rh),(x,y+rh)]]
        else:polys=path_polygons(node.get('d'))
        for y in range(h):
            for x in range(w):
                if inside(polys,x+.5,y+.5,node.get('fill-rule')=='evenodd'):grid[y*w+x]=t
    draw(tree)
    return ''.join(grid)
grids={n:grid_for(n) for n in avatars}
props=[grid_for('laptop',layer) for layer in ('base','typing-line','typing-cursor','left-paw','right-paw')]
def vars_for(n):
    base=dict(re.findall(r'(--[\w-]+):([^;}]+)',re.search(r':root\{([^}]+)}',css).group(1)))
    if n=='ink': selector='body[data-skin=ink]'
    else:selector='body[data-theme='+n+']'
    m=re.search(re.escape(selector)+r'\{([^}]+)}',css)
    if m:base.update(dict(re.findall(r'(--[\w-]+):([^;}]+)',m.group(1))))
    return base
def rgba(t,theme):
    if t=='transparent':return '00000000'
    if t.startswith('var('):t=vars_for(theme)[t[4:-1]]
    if re.fullmatch(r'#[a-fA-F0-9]{3}',t):t='#'+''.join(c*2 for c in t[1:])
    if not re.fullmatch(r'#[a-fA-F0-9]{6}',t):raise ValueError(t)
    return t[1:]+'ff'
palette_map={t:[rgba(t,theme) for theme in themes] for t in palette}
lines=['namespace dotty','pub fn main() {}','pub fn sprite(avatar: u32) -> str {','    match avatar {']
for i,n in enumerate(avatars):lines.append(f'        {i} => "{grids[n]}"')
lines.extend(['        _ => ""','    }','}','pub fn colour(index: u8, theme: u32) -> u32 {','    match index {'])
for i,t in enumerate(palette):
    vals=palette_map[t]
    if len(set(vals))==1: lines.append(f'        {ord(codes[i])} => 0x{vals[0]}')
    else:
        lines.append(f'        {ord(codes[i])} => match theme {{')
        for n,val in enumerate(vals):lines.append(f'            {n} => 0x{val}')
        lines.extend([f'            _ => 0x{vals[0]}','        }'])
lines.extend(['        _ => 0','    }','}'])
lines.extend(['pub fn laptop_layer(layer: u32) -> str {','    match layer {'])
for idx,grid in enumerate(props):lines.append(f'        {idx} => "{grid}"')
lines.extend(['        _ => ""','    }','}'])
(HERE/'prototype'/'main.blood').write_text('\n'.join(lines)+'\n'+(HERE/'raster-kernel.blood').read_text(encoding='utf-8-sig'),encoding='utf-8')
(HERE/'grid-source.json').write_text(json.dumps({'avatars':grids,'laptop':props,'palette':{codes[i]:{'semantic':t,'rgba':palette_map[t]} for i,t in enumerate(palette)},'themes':themes},indent=2),encoding='utf-8')
print(len(grids),'source grids;',len(palette),'semantic palette entries; each 676 cells')
