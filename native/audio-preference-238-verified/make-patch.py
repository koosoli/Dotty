import difflib,hashlib,pathlib,sys
base=pathlib.Path(sys.argv[1]);out=pathlib.Path(__file__).resolve().parent
names=['preview-main.cpp','preview-main-revision-fixture.cpp','hidden-audio-fixture.inc','preview-audio-fixture.cpp']
items=[];parts=[]
for n in names:
 a=(base/n).read_bytes();b=(out/n).read_bytes();items.append(f'{hashlib.sha256(a).hexdigest()}  base/{n}\n{hashlib.sha256(b).hexdigest()}  candidate/{n}\n');parts.extend(difflib.unified_diff(a.decode('utf-8-sig').splitlines(keepends=True),b.decode('utf-8-sig').splitlines(keepends=True),fromfile='a/'+n,tofile='b/'+n))
(out/'BASE-CANDIDATE.sha256').write_text(''.join(items),encoding='ascii');(out/'preview238-audio-preferences.patch').write_text(''.join(parts),encoding='utf-8');print('exact candidate diff',len(parts),'lines')
