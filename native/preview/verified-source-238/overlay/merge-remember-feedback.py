import pathlib,subprocess,sys
out,base,ui=map(pathlib.Path,sys.argv[1:])
# Copy exact candidate to separate premerge files; git merge-file uses same
# frozen final237 main ancestor, preserves media/fit/storage current changes.
for name in ('preview-main.cpp','preview-main-revision-fixture.cpp'):
 f=out/name;mine=out/(name+'.pre-feedback');mine.write_bytes(f.read_bytes())
 r=subprocess.run(['git','merge-file','-p','--diff3',str(mine),str(base/'preview-main.cpp'),str(ui/'preview-main.cpp')],capture_output=True)
 f.write_bytes(r.stdout);print(name,r.returncode)
 if r.stderr:print(r.stderr.decode(errors='replace'))