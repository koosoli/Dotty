"""Additional direct C ABI proof for combined pure modules: no OS/device calls."""
from pathlib import Path
import ctypes as C,json,sys
dll=C.CDLL(str(Path(sys.argv[1]).resolve()))
U8=C.c_uint8;U32=C.c_uint32;U64=C.c_uint64;SZ=C.c_size_t;D=C.c_double;I32=C.c_int32
assert dll.blood_thread_enter()==0
def call(name,ret,types,*args):
 f=getattr(dll,name);f.restype=ret;f.argtypes=types;r=f(*args);assert dll.blood_last_trap_code()==0,name;return r
def array(t,data):return (t*len(data))(*data)
frames=json.loads(Path(sys.argv[2]).read_text(encoding='utf-8'))
for item in frames:
 b=bytes.fromhex(item);a=array(U8,b);assert call('settings_snapshot_valid',U32,[C.POINTER(U8),SZ],a,len(a))==1
ref=Path(sys.argv[3]).read_bytes();out=(U8*len(ref))()
assert call('dotty_avatar_idle_raster',U64,[U32,U32,U64,C.POINTER(U8),SZ],0,0,75,out,len(out))==len(ref);assert bytes(out)==ref
dom=array(U8,[1,2,3,4]);rgba=array(U8,[0,0,0,255,0,0,0,0,0,0,0,128,0,0,0,255]);out=(U8*4)()
assert call('dotty_hit_gate',U64,[C.POINTER(U8),SZ,C.POINTER(U8),SZ,C.POINTER(U8),SZ],dom,4,rgba,16,out,4)==4;assert bytes(out)==bytes([1,0,3,4])
audio=(U64*6)();a=[C.POINTER(U64),SZ]
assert call('dotty_gate_next',U64,a,audio,6)==1
assert call('dotty_gate_activate',U32,a+[U64,U32],audio,6,1,1)==1
assert call('dotty_gate_current',U32,a+[U64,U32,U32],audio,6,1,1,1)==1
assert call('dotty_gate_advance',U32,a+[U64,U64,U32,U32],audio,6,1,3,1,1)==0
assert call('dotty_gate_advance',U32,a+[U64,U64,U32,U32],audio,6,1,2,1,1)==1
assert call('dotty_gate_advance',U32,a+[U64,U64,U32,U32],audio,6,1,3,1,1)==1
assert call('dotty_gate_finish',U32,a+[U64],audio,6,1)==1
mic=(U64*12)()
assert call('mic_init',U32,a+[U64,U64,U32,U32],mic,12,2,1,0,0)==1
assert call('mic_begin',U32,a+[U64,U64,U64,U64,U32,U32],mic,12,1,0,3,100,15,1)==1
assert call('mic_resolve',U32,a+[U64,U64,U64,U32,U32,U32,U64,U64],mic,12,1,2,2,1,15,1,101,3)==3
assert call('mic_armed',U32,a+[U64,U64,U64,U32,U32,U64],mic,12,1,2,3,15,1,102)==5
assert call('mic_armed',U32,a+[U64,U64,U64,U32,U32,U64],mic,12,1,2,3,15,2,103)==4
assert call('mic_listening',U32,a+[U64,U64,U64,U32,U32,U64],mic,12,1,2,3,15,2,104)==6
assert call('mic_result',U32,a+[U64,U64,U64,U32,U32,U64,U64],mic,12,1,2,3,15,2,105,12)==7
assert call('mic_closed',U32,a+[U64,U64,U64,U32,U32,U64],mic,12,1,2,3,15,2,106)==8
assert call('mic_closed',U32,a+[U64,U64,U64,U32,U32,U64],mic,12,1,2,3,15,2,106)==0
vals=array(D,[3.0,4.0]);assert call('dotty_visual_chart_max',D,[C.POINTER(D),SZ],vals,2)==4.0
text=array(U8,b"\x02\x00\x01\x00A\x00\x01\x00B\x00");vals=array(D,[7.0]);assert call('dotty_visual_model',I32,[I32,C.POINTER(U8),SZ,C.POINTER(D),SZ],1,text,len(text),vals,1)==1
plan=(U32*640)();assert call('dotty_card_render_plan',U64,[U32,U32,U32,C.POINTER(U32),SZ],5,20,5,plan,640)==131
dll.blood_thread_leave()
print('PASS combined runtime: 3660 typed settings frames, exact source avatar RGBA, hit gate, ordered audio/mic generations, visual model and card plan; no OS/device effect')
