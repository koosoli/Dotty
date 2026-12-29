import pathlib,re,sys,hashlib
p=pathlib.Path('.')
base,fit,media,docs,feedback=map(pathlib.Path,sys.argv[1:])
def sha(f): return hashlib.sha256(f.read_bytes()).hexdigest()
def patch(file,path):
 s=file.read_text(encoding='utf-8-sig');d=path.read_text(encoding='utf-8-sig')
 starts=list(re.finditer(r'^@@ .*? @@.*\n',d,re.M));assert starts
 for i,m in enumerate(starts):
  end=starts[i+1].start() if i+1<len(starts) else len(d)
  ls=d[m.end():end].splitlines(keepends=True)
  assert all(x and x[0] in ' +-' for x in ls)
  old=''.join(x[1:] for x in ls if x[0] in ' -');new=''.join(x[1:] for x in ls if x[0] in ' +')
  assert s.count(old)==1,(str(file),old[:150],s.count(old))
  s=s.replace(old,new,1)
 file.write_text(s,encoding='utf-8',newline='\n')
# Frozen media source donor pins exact 237 raw files and output source,
# not arbitrary current app. Only scene rendering/PNG/source parser route.
for line in (media/'BASE-PINS.txt').read_text(encoding='utf-8').splitlines():
 expected,name=line.split(None,1);assert sha(base/name)==expected,(name,sha(base/name),expected)
for name in ('preview-main.cpp','preview-main-revision-fixture.cpp'):patch(p/name,media/'preview-main.cpp.patch')
for name in ('local-preview-port.hpp','local-preview-port-fixture.hpp'):patch(p/name,media/'local-preview-port.hpp.patch')
# Exact proven static storage sources; new persistent UI feedback remains
# independent (no account/session claim; never adds new hidden authorization).
for name in ('settings-lifecycle.hpp','preview-settings-service.hpp','preview-settings-store.hpp'):patch(p/name,docs/(name+'.patch'))
patch(p/'preview-settings-binding.hpp',feedback/'preview-settings-binding.hpp.patch')
for n in ('preview-state.json','preview-state-generic.json'):
 f=p/n;s=f.read_text(encoding='utf-8');assert s.count('0.14.0-preview.2.3.7')==1;f.write_text(s.replace('0.14.0-preview.2.3.7','0.14.0-preview.2.3.8'),encoding='utf-8',newline='\n')
print('Exact 237 + 113 Blood fit overlay and narrow scene/PNG/card read + proven storage source candidate, no backend factory activation')