import base64,ctypes as C,hashlib,json,pathlib,struct,sys,time,statistics
if len(sys.argv)!=4:raise SystemExit('verify-film.py DLL oracle original-film.js')
dll,oracle,source=map(pathlib.Path,sys.argv[1:]);data=json.loads(oracle.read_text(encoding='utf-8'));assert data['sourceSha256']==hashlib.sha256(source.read_bytes()).hexdigest()
e=C.CDLL(str(dll.resolve()));e.blood_thread_enter.restype=C.c_int32;e.blood_thread_leave.restype=None;e.blood_last_trap_code.restype=C.c_int32;assert e.blood_thread_enter()==0
u8=C.c_uint8;f64=C.c_double;u32=C.c_uint32;size=C.c_size_t;e.dotty_film_model.argtypes=[C.POINTER(u8),size,C.POINTER(f64),size];e.dotty_film_model.restype=u32;e.dotty_film_sample.argtypes=[C.POINTER(u8),size,C.POINTER(f64),size,f64,C.POINTER(f64),size];e.dotty_film_sample.restype=u32
checks=samples=malformed=0;fixtures=[];sentinel=bytes.fromhex('112233445566f87f')
def untouched(out,n):return bytes(out)==sentinel*n
try:
 for i,case in enumerate(data['cases']):
  raw=base64.b64decode(case['text'],validate=True);ns=bytes.fromhex(case['nums']);assert len(ns)%8==0;text=(u8*len(raw)).from_buffer_copy(raw);n=len(ns)//8;nums=(f64*n).from_buffer_copy(ns);count=case['expected'];got=e.dotty_film_model(text,len(raw),nums,n);assert got==count and e.blood_last_trap_code()==0,(i,'model',got,count);checks+=1
  if count==0:
   out=(f64*8).from_buffer_copy(sentinel*8);assert e.dotty_film_sample(text,len(raw),nums,n,0.5,out,8)==0 and untouched(out,8);malformed+=1;continue
  length=count*2;out=(f64*length).from_buffer_copy(sentinel*length);assert e.dotty_film_sample(text,len(raw),nums,n,0.5,out,length-1)==0 and untouched(out,length);malformed+=1
  for sample in case['samples']:
   t=struct.unpack('<d',bytes.fromhex(sample['t']))[0];got=e.dotty_film_sample(text,len(raw),nums,n,t,out,length);actual=bytes(out).hex();assert got==count and actual==sample['output'] and e.blood_last_trap_code()==0,(i,samples,t,got,count,actual,sample['output']);samples+=1
  if len(fixtures)<100:fixtures.append((text,len(raw),nums,n,0.37,out,length))
 # Native ABI size guards, no partial write on a malformed frame length.
 text,l,nums,n,t,out,k=fixtures[0];assert e.dotty_film_model(text,l-1,nums,n)==0;assert e.dotty_film_model(text,l,nums,n-1)==0
 timings=[]
 for iteration in range(5):
  start=time.perf_counter_ns()
  for _ in range(20):
   for args in fixtures:assert e.dotty_film_sample(*args)>0
  timings.append((time.perf_counter_ns()-start)/(20*len(fixtures)))
 print(f'PASS {checks} exact JS semantic cases, {samples} exact IEEE754 sample frames, {malformed} no-partial-write guards; Python+native call median {statistics.median(timings):.1f} ns/frame [{min(timings):.1f},{max(timings):.1f}] (not kernel-only/app speed)')
finally:e.blood_thread_leave()
