from pathlib import Path
import ctypes as C,json,struct
ROOT=Path(__file__).resolve().parent
dll=C.WinDLL(str(ROOT/'settingsprobe.dll'))
dll.settings_snapshot_valid.argtypes=[C.POINTER(C.c_uint8),C.c_size_t];dll.settings_snapshot_valid.restype=C.c_uint32
def valid(b):
 a=(C.c_uint8*len(b)).from_buffer_copy(b)
 dll.blood_thread_enter()
 try:
  r=dll.settings_snapshot_valid(a,len(a));assert dll.blood_last_trap_code()==0;return r
 finally:dll.blood_thread_leave()
frames=[bytes.fromhex(f) for f in json.loads((ROOT/'fixtures'/'frames.json').read_text(encoding='utf-8'))]
assert all(valid(b)==1 for b in frames)
b=frames[0]
assert all(valid(b[:i])==0 for i in range(len(b)))
assert valid(b+b'x')==0 and valid(b'X'+b[1:])==0
def mutate(i,values):
 x=bytearray(b);x[i:i+len(values)]=values;return bytes(x)
for i in range(4,29):assert valid(mutate(i,b'\2'))==0
assert valid(mutate(25,b'\1'))==0 # micApproved true, remember false
for i in range(29,43,2):assert valid(mutate(i,b'\xff\xff'))==0
for i in range(43,52):assert valid(mutate(i,b'\xff'))==0
for i in range(52,87,5):
 assert valid(mutate(i,b'\2'))==0
 assert valid(mutate(i+1,b'\1'))==0
for i in (87,96):
 assert valid(mutate(i,b'\2'))==0
 assert valid(mutate(i+1,b'\1'))==0
 assert valid(mutate(i,b'\1'+struct.pack('<d',1.25)))==0
 assert valid(mutate(i,b'\1'+struct.pack('<d',float('inf'))))==0
assert valid(mutate(105,b'\xff\xff'))==0
print(f'PASS: {len(frames)} actual native Blood frames and all truncation/type/bounds/mic invariants')
