"""Synthetic wire and guard ABI tests; load ONLY picker-disabled.dll."""
from pathlib import Path
import ctypes, struct, random

ROOT=Path(__file__).resolve().parent
assert ROOT.name=='agent-picker-native' and ROOT.parent.name=='dist'
dll=ctypes.CDLL(str(ROOT/'picker-disabled.dll'))   # enabled DLL NEVER loaded
dll.blood_thread_enter.argtypes=[];dll.blood_thread_enter.restype=ctypes.c_int32
dll.blood_thread_leave.argtypes=[];dll.blood_thread_leave.restype=None
dll.blood_last_trap_code.argtypes=[];dll.blood_last_trap_code.restype=ctypes.c_int32
validate=dll.dotty_picker_wire_valid
validate.argtypes=[ctypes.c_uint32,ctypes.c_void_p,ctypes.c_size_t];validate.restype=ctypes.c_uint32
pick=dll.dotty_picker_open
pick.argtypes=[ctypes.c_uint64,ctypes.c_uint32,ctypes.c_uint32,ctypes.c_uint32,ctypes.c_void_p,ctypes.c_size_t,ctypes.c_void_p,ctypes.c_size_t]
pick.restype=ctypes.c_uint64

def wire(paths,folder=False):
    data=bytearray(b'DPK1'+struct.pack('<HH',len(paths),0))
    for value in paths:
        raw=value.encode('utf-16-le',errors='surrogatepass')
        data+=struct.pack('<BBH',3 if folder else 1,0,len(raw)//2)+raw
    return bytes(data)
def valid(purpose,data):
    if not data:
        data=b''
    buf=ctypes.create_string_buffer(data,max(1,len(data)))
    ret=validate(purpose,buf,len(data))
    assert dll.blood_last_trap_code()==0
    assert bytes(buf.raw[:len(data)])==data
    return bool(ret)

def guard(owner,activated,purpose,language,default,cap=128):
    raw=default.encode('utf-16-le',errors='surrogatepass')
    inp=ctypes.create_string_buffer(raw,max(2,len(raw)))
    out=ctypes.create_string_buffer(cap)
    ctypes.memset(out,255,cap)
    ret=pick(owner,activated,purpose,language,inp,len(raw)//2,out,cap)
    assert dll.blood_last_trap_code()==0
    assert ret%2**32==0 and out.raw==bytes(cap)
    return ret//2**32

rng=random.Random(0x5D71)
checks=0
dll.blood_thread_enter()
try:
    modes=[(0,1,True),(1,1,False),(2,20,False),(3,1,True),(4,1,False),(5,1,False),(6,1,False),(7,4,False)]
    # Selected paths retained as exact Unicode/UTF16, not normalized or granted.
    samples=[r'C:\synthetic\file.js',r'D:\synthetic\ä😀.png',r'\\server\share\x.json',
             r'\\?\C:\synthetic\file.txt',r'C:\synthetic\file:stream',
             'C:\\synthetic\\unpaired\ud800',r'E:\synthetic\combining é']
    for purpose,max_count,folder in modes:
        for i in range(120):
            n=rng.randrange(1,max_count+1)
            paths=[rng.choice(samples)+str(i)+str(j) for j in range(n)]
            data=wire(paths,folder)
            assert valid(purpose,data);checks+=1
            assert not valid(purpose,data[:-1]);checks+=1
            assert not valid(purpose,data+b'\0');checks+=1
            corrupt=bytearray(data);corrupt[7]=1
            assert not valid(purpose,bytes(corrupt));checks+=1
            assert not valid(purpose,wire(paths,not folder));checks+=1
        assert not valid(purpose,wire([],folder))
        assert not valid(purpose,wire(['X']*(max_count+1),folder))
        assert not valid(purpose,wire(['A\0B'],folder))
    max_path='C:\\'+'x'*32764
    maximum=wire([max_path]*20)
    assert len(maximum)==1310768 and valid(2,maximum)
    assert not valid(2,maximum+b'\0')
    assert not valid(8,wire(['X']))
    # Guard tests use fake owner value. Disabled build must never inspect or
    # activate that handle, call COM or show a dialog.
    assert guard(0,0,1,0,'')==3
    assert guard(1,0,1,0,'')==3
    assert guard(0,1,1,0,'')==3
    for purpose,_,_ in modes:
        assert guard(1,1,purpose,0,'C:\\synthetic\\default')==6
        assert guard(1,1,purpose,1,'')==6
    for default in ['',r'\\server\share',r'\\?\C:\synthetic',r'C:\x:stream','C:relative','relative','C:\\x\0','C:\\x\u202e','C:\\x\n']:
        if default: assert guard(1,1,1,0,default)==0
    assert guard(1,1,99,0,'')==0
    assert guard(1,1,1,2,'')==0
    print('Disabled ABI:',checks,'deterministic valid/malformed wire cases plus maximum 1,310,768-byte wire and all activation/default guards PASS. UI-enabled DLL never loaded.')
finally:
    dll.blood_thread_leave()
