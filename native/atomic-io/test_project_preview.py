from pathlib import Path
import ctypes as C, uuid, subprocess, json, os
from hashlib import sha256
from project_read_reference import ProjectRead
ROOT=Path(__file__).resolve().parent
SCRATCH=ROOT/'fixtures'
assert SCRATCH.resolve().is_relative_to(ROOT)
p=SCRATCH/uuid.uuid4().hex;p.mkdir()
f=p/'selected.js'
old=b'\xef\xbb\xbfconst x = 1;\r\nthrow Error("do not execute")\r\n'
f.write_bytes(old)
dll=C.WinDLL(str(ROOT/'adapter.dll'))
with ProjectRead(dll,p) as reader:
    snap=reader.read('selected.js')
    fixture={'text':snap.text,'relative':'selected.js','spec':{'before':'const x = 1;','after':'const x = 2;'},
      'expectedDiff':'selected.js @ 1\n- const x = 1;\n+ const x = 2;',
      'expectedNext':snap.text.replace('const x = 1;','const x = 2;')}
    res=subprocess.run(['node',str(ROOT/'test_project_preview.cjs')],input=json.dumps(fixture).encode('utf-8'),capture_output=True,creationflags=subprocess.CREATE_NO_WINDOW)
    assert res.returncode==0,res.stderr
    reference=json.loads(res.stdout)
    assert reference['next'].encode('utf-8')==old.replace(b'x = 1',b'x = 2')
    assert reader.verify_unchanged(snap)
    # Same-byte substitution still invalidates approval; identity is authoritative.
    f.write_bytes(old.replace(b'x = 1',b'x = 3'))
    assert not reader.verify_unchanged(snap)
    f.write_bytes(old)
    other=p/'copy.tmp';other.write_bytes(old);other.replace(f)
    assert not reader.verify_unchanged(snap)
# Test the OS tradeoff without implementing any write in the adapter:
# holding the target without DELETE sharing blocks rename/replace; releasing it
# admits substitution before replacement. Only synthetic identical fixture.
k=C.WinDLL('kernel32',use_last_error=True)
k.CreateFileW.argtypes=[C.c_wchar_p,C.c_uint32,C.c_uint32,C.c_void_p,C.c_uint32,C.c_uint32,C.c_void_p]
k.CreateFileW.restype=C.c_void_p
k.CloseHandle.argtypes=[C.c_void_p];k.CloseHandle.restype=C.c_int
h=k.CreateFileW(str(f),0x80000000,1,None,3,0x00200000,None)
assert h not in (0,None,C.c_void_p(-1).value)
staging=p/'stage.tmp';staging.write_bytes(b'new')
try:
    try:os.replace(staging,f)
    except OSError:pass
    else:raise AssertionError('replacement of no-delete-share target unexpectedly permitted')
    assert f.read_bytes()==old and staging.read_bytes()==b'new'
finally:k.CloseHandle(h)
substitute=p/'external.tmp';substitute.write_bytes(b'external')
os.replace(substitute,f)
assert f.read_bytes()==b'external'
# Do NOT replace substituted target in this proof. Demonstrates the check/use
# gap without performing the unsafe write. Native write remains unavailable.
print('PASS: authoritative frozen reference preview and stale-file rejection; exclusive target lock blocks replacement, releasing permits substitution')
