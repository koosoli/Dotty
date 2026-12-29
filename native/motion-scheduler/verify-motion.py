from pathlib import Path
import ctypes as C,json,math,random,argparse
argsParser=argparse.ArgumentParser(description="Verify exact source motion timing and conservative route gates against unified runtime")
argsParser.add_argument("runtime",type=Path)
argsParser.add_argument("--oracle",type=Path,default=Path(__file__).with_name("timing-oracle.json"))
args=argsParser.parse_args()
o=json.loads(args.oracle.read_text(encoding="utf-8-sig"))
assert o["schema"]=="dotty-motion-source-oracle-v1" and len(o["samples"])==296
D=C.CDLL(str(args.runtime.resolve()));U=C.c_uint64;I=C.c_uint32;B=C.c_bool
D.dotty_motion_value.argtypes=[I,U];D.dotty_motion_value.restype=C.c_double
D.dotty_motion_epoch_start.argtypes=[U,U,U,U];D.dotty_motion_epoch_start.restype=U
D.dotty_motion_elapsed.argtypes=[U,U];D.dotty_motion_elapsed.restype=U
D.dotty_motion_route.argtypes=[U,B,B,B,I];D.dotty_motion_route.restype=I
D.dotty_motion_sample_key.argtypes=[B,U,B,B,I,I,U];D.dotty_motion_sample_key.restype=I
token=17249245195359535899;bad=2**64-1;calls=0;worst={};mismatch=[]
def expect(track,t,v,tol=2e-6,source=''):
 global calls
 actual=D.dotty_motion_value(track,t);calls+=1
 d=abs(actual-v);worst[track]=max(worst.get(track,0),d)
 if d>tol:mismatch.append((source,track,t,actual,v,d,tol))
def matrix(a):
 s=a['transform']
 if s=='none':return [1,0,0,1,0,0]
 assert s.startswith('matrix('),s
 return [float(v) for v in s[7:-1].split(',')]
assert D.blood_thread_enter()==0
try:
 # Independent source-only observations, parameterized compact oracle.
 for sample in o["samples"]:
  expect(sample["track"],sample["t"],sample["value"],sample["tolerance"],sample["source"])
 oracle_calls=calls
 # Independent pure numerical oracle for boundary arithmetic/continuity.
 # This verifies source math between browser samples, not undiscovered
 # compositor rounding or independently started CSS tracks in a live window.
 def cubic(t,a,b):return 3*(1-t)**2*t*a+3*(1-t)*t*t*b+t**3
 def bezier(p,x1,y1,x2,y2):
  if p<=0:return 0
  if p>=1:return 1
  t=p
  for i in range(24):
   f=cubic(t,x1,x2)-p
   der=3*(1-t)**2*x1+6*(1-t)*t*(x2-x1)+3*t*t*(1-x2)
   if abs(f)<1e-13:break
   t=min(1,max(0,t-f/max(der,1e-12)))
  return cubic(t,y1,y2)
 ease=lambda p:bezier(p,.25,.1,.25,1)
 io=lambda p:bezier(p,.42,0,.58,1)
 step=lambda t,d,n:(t*n//d)/n
 alt=lambda t,d:d-t%d if (t//d)%2 else t%d
 def ref(k,t):
  if k==0:
   if t>=220:return 0
   p=t/220;keys=[(0,0),(.22,-9),(.55,-22),(.85,-5),(1,0)]
   for (a,x),(b,y) in zip(keys,keys[1:]):
    if a<=p<=b:return x+(y-x)*(p-a)/(b-a)
  if k in (1,2):return -3+3*step(alt(t+(250 if k==2 else 0),500),500,2)
  if k==3:return .3+.7*step(t%1400,1400,4)
  if k==4:return float(t%800<400)
  if k==5:
   t%=1800;return .4+.6*step(t,900,2) if t<900 else 1-.6*step(t-900,900,2)
  if k in (6,7):
   z=t%3200;v=io(z/960) if z<960 else 1 if z<2240 else 1-io((z-2240)/960);return v if k==6 else -v
  if k==8:
   z=t%3200;return 1 if z<1920 or z>=2240 else 1-.9*io((z-1920)/128) if z<2048 else .1+.9*io((z-2048)/192)
  if k==9:return -25*io(alt(t,550)/550)
  if k==10:
   z=t%2800;return -2*step(z,1400,2) if z<1400 else -2+2*step(z-1400,1400,2)
  if k==11:return ease(min(1,t/200))
  if k==12:return 4*(1-ease(min(1,t/200)))
  if k==13:return -2*ease(min(1,t/150))
  raise ValueError(k)
 for track in range(14):
  for t in range(0,6401,5):expect(track,t,ref(track,t),tol=1e-8,source='math')
 # Exhaustive route: no active phase can select native; no untrusted clock,
 # unknown token, stale epoch or proof flag can promote a sampled frame.
 route_calls=0
 for mask in range(65536):
  for profile,settled,clear in [(True,True,True),(False,True,True),(True,False,True),(True,True,False)]:
   assert D.dotty_motion_route(token,profile,settled,clear,mask)==(1 if mask==0 and profile and settled and clear else 2);route_calls+=1
 assert D.dotty_motion_route(0,True,True,True,0)==2
 sample_cases={(3,110):1,(3,740):2,(4,110):3,(4,900):4,(2,110):5,(2,470):6,(5,0):7,(5,48):8,(5,121):9,(5,187):10}
 sample_calls=0
 for dpi in [96,120,144,192]:
  for phase in range(7):
   for t in range(1001):
    for fixture in [False,True]:
     expected=sample_cases.get((phase,t),0) if fixture and dpi in [96,144] else 0
     if expected and dpi==144:expected+=10
     assert D.dotty_motion_sample_key(fixture,token,True,True,dpi,phase,t)==expected;sample_calls+=1
 for flag in [(False,True),(True,False),(False,False)]:assert D.dotty_motion_sample_key(True,token,*flag,96,5,121)==0
 rng=random.Random(135);epoch_calls=0
 for i in range(10000):
  pe=rng.randrange(1,10000);ne=max(0,pe+rng.randrange(-3,4));start=rng.randrange(1,10000000);now=max(0,start+rng.randrange(-1000,10000))
  e=bad if ne==0 or ne<pe or now<start else start if ne==pe else now
  assert D.dotty_motion_epoch_start(pe,ne,start,now)==e;assert D.dotty_motion_elapsed(start,now)==(bad if now<start else now-start);epoch_calls+=2
 assert D.dotty_motion_epoch_start(10,11,0,bad)==bad
 assert D.dotty_motion_elapsed(bad,0)==bad
 print('BROWSER ORACLE',oracle_calls,'source timing comparisons; MATH',calls-oracle_calls,'independent continuous/step math comparisons; route',route_calls,'sample',sample_calls,'epoch',epoch_calls)
 print('worst',json.dumps(worst,sort_keys=True));print('mismatches',len(mismatch))
 if mismatch:
  for item in mismatch[:20]:print(item)
  raise SystemExit(1)
 assert D.blood_last_trap_code()==0
 print('PASS source timing mathematics + conservative live owner route (not raster interpolation)')
finally:D.blood_thread_leave()
