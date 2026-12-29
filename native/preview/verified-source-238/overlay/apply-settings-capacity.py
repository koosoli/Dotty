import pathlib,re,sys
p=pathlib.Path('.')
d=pathlib.Path(sys.argv[1]).read_text(encoding='utf-8-sig')
starts=list(re.finditer(r'^@@ .*? @@.*\n',d,re.M));assert starts
for name in ('preview-main.cpp','preview-main-revision-fixture.cpp'):
 f=p/name;s=f.read_text(encoding='utf-8-sig')
 for i,m in enumerate(starts):
  end=starts[i+1].start() if i+1<len(starts) else len(d)
  ls=d[m.end():end].splitlines(keepends=True)
  assert all(x and x[0] in ' +-' for x in ls)
  old=''.join(x[1:] for x in ls if x[0] in ' -');new=''.join(x[1:] for x in ls if x[0] in ' +')
  assert s.count(old)==1,(name,old[:150],s.count(old))
  s=s.replace(old,new,1)
 f.write_text(s,encoding='utf-8',newline='\n')
print('Exact final237 localized capacity-only refusal rebase')