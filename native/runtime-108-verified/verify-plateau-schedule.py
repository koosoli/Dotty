"""Pure ABI/reference check: no graphics, screen, profile or local UI."""
import ctypes as C, hashlib, json, sys, time
from pathlib import Path
from PIL import Image
U=C.c_uint64;P=C.POINTER(C.c_uint8)
A=lambda b:(C.c_uint8*len(b)).from_buffer_copy(b)
def png(p):
 dst=bytearray()
 for r,g,b,a in Image.open(p).convert("RGBA").getdata():dst.extend(((b*a+127)//255,(g*a+127)//255,(r*a+127)//255,a))
 return bytes(dst)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def reference(t):
 r=t%2800;key=0 if r<700 else 700 if r<1400 else 1400 if r<2100 else 700
 return key,700-r%700
def main():
 runtime,source=map(Path,sys.argv[1:]);m=json.loads((source/"connected-idle-assets/manifest.json").read_text())
 assert len(m["cases"])==6 and len(m["files"])==24
 d=C.CDLL(str(runtime.resolve()));d.dotty_motion_value.argtypes=[C.c_uint32,U];d.dotty_motion_value.restype=C.c_double
 d.dotty_dynamic_compose.argtypes=[P,U,P,U,P,U];d.dotty_dynamic_compose.restype=U
 d.dotty_hit_gate.argtypes=[P,U,P,U,P,U];d.dotty_hit_gate.restype=U
 has_schedule=hasattr(d,"dotty_connected_idle_schedule")
 if has_schedule:
  d.dotty_connected_idle_schedule.argtypes=[U,C.c_uint32,U,C.c_bool,C.c_bool,C.c_bool];d.dotty_connected_idle_schedule.restype=U
 assert d.blood_thread_enter()==0
 start=time.perf_counter();count=0;pixels=0
 try:
  for t in range(0,28000):
   key,nextms=reference(t);assert d.dotty_motion_value(10,t)=={0:0,700:-1,1400:-2}[key]
   assert 1<=nextms<=700 and reference(t+nextms)[0]!=key
   if has_schedule:
    for dpi in [96,144]:assert d.dotty_connected_idle_schedule(17249245195359535899,dpi,t,True,True,True)==((key+1)<<32)|nextms
   count+=1
  for t in [2**64-2,2**63,10**18,2800000000000]:
   key,nextms=reference(t);assert d.dotty_motion_value(10,t)=={0:0,700:-1,1400:-2}[key];count+=1
  if has_schedule:
   for args in [(1,96,0,True,True,True),(17249245195359535899,120,0,True,True,True),(17249245195359535899,96,2**64-1,True,True,True),(17249245195359535899,96,0,False,True,True),(17249245195359535899,96,0,True,False,True),(17249245195359535899,96,0,True,True,False)]:
    assert d.dotty_connected_idle_schedule(*args)==0
  assets=source/"connected-idle-assets" 
  for name,h in m["files"].items():assert sha(assets/name)==h
  for c in m["cases"]:
   name=c["id"];n=c["w"]*c["h"]*4
   scene=(assets/(name+".scene.pbgra")).read_bytes();hud=(assets/(name+".hud.pbgra")).read_bytes()
   alpha=(assets/(name+".alpha")).read_bytes();dom=(assets/(name+".dom")).read_bytes()
   out=(C.c_uint8*n)();mask=(C.c_uint8*(n//4))()
   assert len(scene)==len(hud)==len(alpha)==n and len(dom)==n//4
   assert d.dotty_dynamic_compose(A(scene),n,A(hud),n,out,n)==n
   result=bytes(out)
   assert result[3::4]==alpha[3::4]
   assert d.dotty_hit_gate(A(dom),len(dom),A(alpha),n,mask,len(mask))==len(mask)
   assert bytes(mask)==bytes(k if a and 1<=k<=11 else 0 for k,a in zip(dom,alpha[3::4]))
   oracle=name.replace("connected-idle-bunny","idle-bunny")
   for run in ["plateaus-a","plateaus-b"]:
    assert result==png(source/run/(oracle+"-full.png"))
    pixels+=n//4
  assert d.blood_last_trap_code()==0
 finally:d.blood_thread_leave()
 result_note=("New dedicated schedule ABI also compared for both DPI and rejection cases." if has_schedule else "New dedicated schedule export not yet compiled.")
 print(f"PASS {count} existing 97-export Blood track10 comparisons to canonical key/next reference; {pixels} exact composed PBGRA pixels vs both independent original source runs, source hit masks exact. {time.perf_counter()-start:.3f}s. {result_note}")
if __name__=="__main__":main()