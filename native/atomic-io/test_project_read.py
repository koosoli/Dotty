from pathlib import Path
import ctypes as C, uuid, subprocess, os
from project_read_reference import ProjectRead,CAP
ROOT=Path(__file__).resolve().parent
SCRATCH=ROOT/'fixtures'
SCRATCH.mkdir(exist_ok=True)
assert SCRATCH.resolve().is_relative_to(ROOT)
def folder():
    p=SCRATCH/uuid.uuid4().hex;p.mkdir();return p
def junction(path,target):
    assert path.parent.resolve().is_relative_to(SCRATCH) and target.resolve().is_relative_to(SCRATCH)
    def q(p):return "'"+str(p).replace("'","''")+"'"
    res=subprocess.run(['powershell','-NoProfile','-NonInteractive','-Command',f"$ErrorActionPreference='Stop'; New-Item -ItemType Junction -Path {q(path)} -Target {q(target)} | Out-Null"],capture_output=True,creationflags=subprocess.CREATE_NO_WINDOW)
    assert res.returncode==0,res.stderr
checks=[]
def verify(label,ok):
    assert ok,label
    checks.append(label)
def denied(fn):
    try:fn()
    except (ValueError,UnicodeError,OSError):return True
    return False
dll=C.WinDLL(str(ROOT/'adapter.dll'))
p=folder();outside=folder()
(p/'src').mkdir();(p/'src'/'deep').mkdir()
raw=b'\xef\xbb\xbfconst msg = "\xf0\x9f\x90\xb1";\r\nthrow Error("never execute")\r\n'
f=p/'src'/'deep'/'Code.JS';f.write_bytes(raw)
with ProjectRead(dll,p) as reader:
    snap=reader.read('src/deep/Code.JS')
    verify('nested exact canonical read, BOM unicode and CRLF preserved',snap.raw==raw and snap.text.startswith('\ufeff') and len(snap.file_id)==24)
    verify('unchanged full file identity and digest',reader.verify_unchanged(snap))
    f.write_bytes(raw.replace(b'const',b'let  '))
    verify('same-size changed bytes detected',not reader.verify_unchanged(snap))
    f.write_bytes(raw)
    replacement=f.with_suffix('.tmp');replacement.write_bytes(raw);replacement.replace(f)
    verify('same bytes replacement file identity detected',not reader.verify_unchanged(snap))
    name='\u00e9-\U0001f431.json';(p/'src'/name).write_text('{"a":1}',encoding='utf-8')
    verify('unicode component accepted',reader.read('src/'+name).raw==b'{"a":1}')
    (p/'empty.ts').write_bytes(b'')
    verify('empty source accepted',reader.read('empty.ts').raw==b'')
    (p/'limit.mjs').write_bytes(b'a'*CAP)
    verify('exact max source accepted',len(reader.read('limit.mjs').raw)==CAP)
    (p/'oversize.js').write_bytes(b'a'*(CAP+1))
    verify('oversize refused',denied(lambda:reader.read('oversize.js')))
    for i,b in enumerate([b'\x00',b'\xc0\x80',b'\xed\xa0\x80',b'\xf4\x90\x80\x80',b'\xf0\x9f',b'\x80',b'\xe0\x80\x80']):
        name=f'bad{i}.js';(p/name).write_bytes(b)
        verify('fatal UTF8/NUL #'+str(i),denied(lambda:reader.read(name)))
    for name in ['../bad.js','src/../Code.JS','src//Code.JS','src/deep/Code.JS:ads','/Code.JS','src\\deep\\Code.JS','src/deep/code.js','SRC/deep/Code.JS','x.exe','src/.git/a.js','NODE_MODULES/hi.js','a\u202eb.js','src/deep/Code.JS/','C:/x.js']:
        verify('unsafe lexical or canonical path '+repr(name),denied(lambda:reader.read(name)))
    (p/'node_modules').mkdir();(p/'node_modules'/'hi.js').write_bytes(b'x')
    verify('actual node_modules refused',denied(lambda:reader.read('node_modules/hi.js')))
    (p/'.hidden').mkdir();(p/'.hidden'/'hi.js').write_bytes(b'x')
    verify('hidden component refused',denied(lambda:reader.read('.hidden/hi.js')))
    target=outside/'sentinel.js';target.write_bytes(b'untouched')
    os.link(target,p/'hard.js')
    verify('hardlinked file refused and outside unchanged',denied(lambda:reader.read('hard.js')) and target.read_bytes()==b'untouched')
    junction(p/'link',outside)
    verify('junction ancestor refused',denied(lambda:reader.read('link/sentinel.js')))
    (p/'dir.js').mkdir()
    verify('directory disguised as source refused',denied(lambda:reader.read('dir.js')))
    verify('pinned root cannot move while reader open',denied(lambda:p.rename(p.with_name(p.name+'-old'))))
    oldroot=bytes(reader._id);reader._id[0]^=1
    verify('wrong parent full identity refused',denied(lambda:reader.read('src/deep/Code.JS')))
    reader._id[:]=oldroot
verify('closed handle refuses read',denied(lambda:reader.read('src/deep/Code.JS')))
link=folder();junction(link/'root',p)
verify('junction root refused',denied(lambda:ProjectRead(dll,link/'root')))
print(f'PASS: {len(checks)} synthetic Windows project read checks; no project writes by adapter')
