import ctypes as C, json, os, pathlib, sys, subprocess, time
root=pathlib.Path(__file__).resolve().parent
app=pathlib.Path(sys.argv[1]).resolve(); d=C.CDLL(str(pathlib.Path(sys.argv[2]).resolve()))
assert d.blood_thread_enter()==0
def f(name,args):
    p=getattr(d,name); p.argtypes=args;p.restype=C.c_uint32;return p
arr=C.POINTER(C.c_uint16); n=C.c_size_t; u=C.c_uint32
select=f('voice_select',[arr,n]); eligible=f('voice_nano_eligible',[u,u,arr,n]); plan=f('voice_local_plan',[u,u,u]); provider=f('voice_segment_provider',[u,u,u,u,u])
def buf(x):return (C.c_uint16*len(x))(*x)
data=json.loads(subprocess.check_output(['node',str(root/'policy-fixtures.cjs'),str(app)],creationflags=subprocess.CREATE_NO_WINDOW))
t0=time.perf_counter()
for row in data['select']:
    x=row['frame'];got=select(buf(x),len(x)); assert got==row['expected'],(x,got,row['expected'])
for x,ref in data['elig']:
    got=eligible(0,1,buf(x),len(x));assert got==ref,(x,got,ref)
for e,l,t,nano,want_win,ref_plan,ref_provider in data['provider']:
    assert plan(e,l,t)==ref_plan,(e,l,t,plan(e,l,t),ref_plan)
    assert provider(e,l,t,nano,want_win)==ref_provider,(e,l,t,nano,want_win,provider(e,l,t,nano,want_win),ref_provider)
# malformed tail must not bypass validation even when explicit matches
bad=[[0x5356,1,1,0,1,0,2,100], [0x5356,1,1,0,1,0,0,999], [0x5356,1,1,0,129], [0x5356,1,2,0,0], [0x5356,9,1,0,0], [0x5356,1,1,161,0], [0x5356,1,1,0,1,2049], []]
for x in bad:assert select(buf(x),len(x))==0
assert plan(4,1,0)==0 and provider(0,1,0,2,1)==0 and eligible(3,1,buf([65]),1)==0
print(f"PASS selection={len(data['select'])} eligibility={len(data['elig'])} provider={len(data['provider'])} invalid={len(bad)+3} elapsed={time.perf_counter()-t0:.2f}s")

assert d.blood_last_trap_code()==0
d.blood_thread_leave()
