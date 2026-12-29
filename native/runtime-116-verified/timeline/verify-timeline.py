import ctypes as C,hashlib,json,pathlib,struct,sys,time,statistics
dll,oracle,source=map(pathlib.Path,sys.argv[1:]);data=json.loads(oracle.read_text(encoding='utf-8'));assert data['sourceSha256']==hashlib.sha256(source.read_bytes()).hexdigest()
e=C.CDLL(str(dll.resolve()));e.blood_thread_enter.restype=C.c_int32;e.blood_thread_leave.restype=None;e.blood_last_trap_code.restype=C.c_int32;assert e.blood_thread_enter()==0
D=C.c_double;U=C.c_uint32;SZ=C.c_size_t;e.dotty_film_timeline_step.argtypes=[C.POINTER(D),SZ,U,D,D,D,U];e.dotty_film_timeline_step.restype=U
num=lambda x:struct.unpack('<d',bytes.fromhex(x))[0]
def frame(values):return (D*4).from_buffer_copy(bytes.fromhex(''.join(values)))
checks=0
try:
 for i,c in enumerate(data['cases']):
  s=frame(c['before']);got=e.dotty_film_timeline_step(s,4,c['event'],num(c['duration']),num(c['now']),num(c['slider']),c['visible'])
  assert got==c['flags'] and bytes(s).hex()==''.join(c['state']) and e.blood_last_trap_code()==0,(i,c,got,bytes(s).hex());checks+=1
 # Invalid inputs leave original bytes untouched.
 for values,n,event,duration,now,slider,vis in [
  ([0,0,-1,0],3,0,4,0,0,1),([0,0,-1,0],4,5,4,0,0,1),([0,0,-1,0],4,0,float('nan'),0,0,1),([0,0,-1,0],4,0,4,0,0,2),([5,0,-1,0],4,1,4,0,0,1),([0,0,-1,2],4,1,4,0,0,1),([0,0,-1,0],4,1,4,float('inf'),0,1),([0,0,-1,0],4,3,4,0,float('nan'),1),([0,0,-1,0],4,3,4,0,5,1),([0,0,-1,0],4,2,4,0,0,1)]:
  s=(D*4)(*values);before=bytes(s);assert e.dotty_film_timeline_step(s,n,event,duration,now,slider,vis)==0 and bytes(s)==before and e.blood_last_trap_code()==0
 print(f'PASS {checks} exact original JS film clock events, 10 no-partial-write guards; direct ABI only, no UI')
finally:e.blood_thread_leave()
