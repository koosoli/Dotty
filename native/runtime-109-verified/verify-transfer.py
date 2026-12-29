"""Pure differential 101 transfer ABI test, no graphics or user profile."""
import ctypes as C,sys,random
from pathlib import Path
U=C.c_uint64;B=C.c_bool;I=C.c_int32;D=C.c_uint32;M=(1<<64)-1;token=17249245195359535899
lib=C.CDLL(str(Path(sys.argv[1]).resolve()));fn=lib.dotty_connected_idle_transfer;fn.argtypes=[U,U,D,U,U,I,U,U,U,B,B,B,B,B,B];fn.restype=U
assert lib.blood_thread_enter()==0
def y(e):return [0,-1,-2,-1][(e%2800000)//700000]
def ref(t,o,d,e,l,dy,s,r,p,*facts):
 if t!=token or not o or d not in (96,144) or not all(facts) or e>9007199254740991 or l>20000 or M in (s,r,p) or r<s or p<r or r-s>8000 or p-r>20000 or dy!=y(e):return 0
 lo=e+l+(p-r);hi=e+l+(p-s)+1
 if e//700000!=lo//700000 or lo//700000!=hi//700000:return 0
 return (((lo+(hi-lo)//2)%2800000+1)<<32)|(hi-lo)
count=0
try:
 rng=random.Random(234)
 for i in range(50000):
  e=rng.choice([rng.randrange(0,100000000),rng.randrange(0,9007199254740992),rng.randrange(0,10000)*700000+rng.randrange(-25000,25001)])
  if e<0:e=0
  s=rng.choice([rng.randrange(0,1000000000),M-50000]);r=s+rng.randrange(0,10000);p=r+rng.randrange(0,25000);l=rng.randrange(0,25000);dy=y(e)
  facts=[True]*6
  if i%7==0:facts[rng.randrange(6)]=False
  args=(token if i%19 else 1,42 if i%23 else 0,96 if i%2 else 144,e,l,dy if i%13 else 99,s,r,p,*facts)
  assert fn(*args)==ref(*args),args;count+=1
 for e in [0,1,699999,700000,1399999,1400000,2099999,2100000,2799999,2800000,9007199254740991,9007199254740992,M]:
  for lag in [0,1,20000,20001,M]:
   for sent,received,pres in [(0,0,0),(1,0,0),(0,8000,28000),(0,8001,28000),(0,8000,28001),(M-1,M-1,M-1),(M,M,M)]:
    args=(token,1,96,e,lag,y(e),sent,received,pres,*([True]*6));assert fn(*args)==ref(*args),args;count+=1
 # Every false owner/source fact, unsupported DPI, invalid source token,
 # reversed callback and presentation times, exact lag/RTT boundary.
 for dpi in [0,72,96,120,144,192,0xffffffff]:
  for dt in [0,1,7999,8000,8001]:
   for gap in [0,1,19999,20000,20001]:
    for flag in [-1,0,1,2,3,4,5]:
     facts=[True]*6
     if flag>=0:facts[flag]=False
     args=(token,42,dpi,100000,1000,0,1000,1000+dt,1000+dt+gap,*facts)
     assert fn(*args)==ref(*args),args;count+=1
 assert lib.blood_last_trap_code()==0
 print('PASS connected idle transfer actual Blood ABI/reference',count,'cases; exact interval boundary, overflow, source facts, zero traps, no UI')
finally:lib.blood_thread_leave()