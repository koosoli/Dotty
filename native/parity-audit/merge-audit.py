"""Merge independent review overlays without treating reviewed as working.
Rows retain the exact reference inventory's file/line/kind/name key. Shared
callbacks may share a key: apply mixed evidence conservatively; never silently
mark unreviewed as exact. No application code is executed.
"""
from pathlib import Path
import csv,json,collections
root=Path(__file__).resolve().parent
base=list(csv.DictReader((root/'legacy-function-inventory.csv').open(encoding='utf-8-sig',newline='')))
key_fields=('legacy_file','start_line','end_line','kind','name_or_context')
def key(r):return tuple(r.get(f,'') for f in key_fields)
rank={'unreviewed':0,'exact':1,'partial':2,'missing':3,'regressed':4,'unsafe':5}
bykey=collections.defaultdict(list); byrow=collections.defaultdict(list)
paths=sorted(root.glob('*-reviewed.csv'))
for p in paths:
    for r in csv.DictReader(p.open(encoding='utf-8-sig',newline='')):
        s=r['parity_status'].lower().strip()
        if s not in rank or s=='unreviewed': raise ValueError(f'unknown review status: {p.name} {s}')
        r['parity_status']=s;r['review_source']=p.name
        if r.get('inventory_row_number'):
            i=int(r['inventory_row_number'])-2
            if not (0<=i<len(base)) or key(r)!=key(base[i]):raise ValueError(f'inventory row mismatch {p.name} {i+2}')
            byrow[i].append(r)
        else:bykey[key(r)].append(r)
known={key(r) for r in base}
unknown=set(bykey)-known
if unknown:raise ValueError(f'Unknown exact inventory keys: {len(unknown)}')
out=[]
for i,r in enumerate(base):
    all_reviews=bykey.get(key(r),[])+byrow.get(i,[])
    merged=dict(r)
    if all_reviews:
        merged['parity_status']=max((a['parity_status'] for a in all_reviews),key=rank.__getitem__)
        for f in ('native_implementation','evidence'):
            merged[f]=' | '.join(dict.fromkeys(f"{a['review_source']}: {a[f]}" for a in all_reviews if a.get(f)))
    merged['review_sources']='; '.join(dict.fromkeys(a['review_source'] for a in all_reviews));out.append(merged)
with (root/'merged-function-audit.csv').open('w',encoding='utf-8',newline='') as f:
    w=csv.DictWriter(f,fieldnames=[*base[0],'review_sources'],lineterminator='\n');w.writeheader();w.writerows(out)
counts=collections.Counter(r['parity_status'] for r in out)
summary={'total_inventory_rows':len(out),'reviewed_rows':len(out)-counts['unreviewed'],'status_counts':dict(counts),'review_files':[p.name for p in paths],'note':'Reviewed is not functional parity. Shared overlap conservatively takes strictest status; exact pure/source is not live app acceptance.'}
(root/'audit-progress.json').write_text(json.dumps(summary,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps(summary))
