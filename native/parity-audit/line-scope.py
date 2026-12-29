"""Conservative original line coverage from reference AST/range audit.
Never claim lines outside known exact range reviewed automatically; old source
identity only means retained, not actual host behavior. Non-JS declaration hints
lack end positions and thus require module-level manual review.
"""
from pathlib import Path
import csv,json,collections
root=Path(__file__).resolve().parent
files=list(csv.DictReader((root/'legacy-file-inventory.csv').open(encoding='utf-8-sig',newline='')))
rows=list(csv.DictReader((root/'merged-function-audit.csv').open(encoding='utf-8-sig',newline='')))
by=collections.defaultdict(list)
for r in rows:by[r['legacy_file']].append(r)
rank={'unreviewed':0,'exact':1,'partial':2,'missing':3,'regressed':4,'unsafe':5}
manual=collections.defaultdict(list)
for path in sorted(root.glob('*-line-reviewed.csv')):
    for r in csv.DictReader(path.open(encoding='utf-8-sig',newline='')):manual[r['file']].append(r)
result=[]
for f in files:
    n=f['legacy_lines'];units=by[f['legacy_file']]
    if n=='binary':result.append(dict(file=f['legacy_file'],lines='binary',mapped_function_ranges=0,unmapped_lines='binary asset/manual source identity',function_entries=len(units),note='Retained file identity only; not behaviour proof'));continue
    n=int(n);status=['outside-reviewed-function']*n
    for u in units:
        if u['parity_status']=='unreviewed' or not u['end_line'].isdigit():continue
        a=max(1,int(u['start_line']));b=min(n,int(u['end_line']));
        for i in range(a-1,b):
            prev=status[i];s=u['parity_status']
            if prev=='outside-reviewed-function' or rank[s]>rank[prev]:status[i]=s
    for u in manual.get(f['legacy_file'],[]):
        if u.get('source_sha256')!=f['sha256']:raise ValueError('legacy line reference digest mismatch '+f['legacy_file'])
        if not str(u['start_line']).isdigit() or not str(u['end_line']).isdigit():continue
        a=int(u['start_line']);b=int(u['end_line']);s=u['parity_status'].lower()
        if not 1<=a<=b<=n or s not in rank:raise ValueError('invalid manual line range '+f['legacy_file'])
        for i in range(a-1,b):
            prev=status[i]
            if prev=='outside-reviewed-function' or rank[s]>rank[prev]:status[i]=s
    counts=collections.Counter(status);mapped=n-counts['outside-reviewed-function']
    result.append(dict(file=f['legacy_file'],lines=n,mapped_function_ranges=mapped,unmapped_lines=counts['outside-reviewed-function'],function_entries=len(units),note='Review module-level top-level declarations/CSS/markup/non-JS ranges separately; this is scope, not feature completion.'))
fields=list(result[0]);
with (root/'line-scope.csv').open('w',encoding='utf-8',newline='') as f:w=csv.DictWriter(f,fieldnames=fields,lineterminator='\n');w.writeheader();w.writerows(result)
text=[r for r in result if isinstance(r['lines'],int)]
summary={'tracked_files':len(result),'text_lines':sum(r['lines'] for r in text),'within_reviewed_function_or_explicit_line_ranges':sum(r['mapped_function_ranges'] for r in text),'outside_reviewed_function_or_explicit_line_ranges':sum(r['unmapped_lines'] for r in text),'note':'Outside function ranges include source-identical assets/docs, global initializers, CSS/HTML, non-JS declaration hints and lines manually covered in audit Markdown. This does not substitute for module-level line review.'}
(root/'line-scope.json').write_text(json.dumps(summary,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps(summary))
