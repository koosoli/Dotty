import pathlib,subprocess,sys
out,base,diag,ui=map(pathlib.Path,sys.argv[1:])
for name in ('preview-main.cpp','preview-main-revision-fixture.cpp'):
 p=subprocess.run(['git','merge-file','-p','--diff3',str(diag/name),str(base/'preview-main.cpp'),str(ui/'preview-main.cpp')],capture_output=True)
 (out/name).write_bytes(p.stdout)
 print(name,p.returncode)
 if p.stderr:print(p.stderr.decode(errors='replace'))