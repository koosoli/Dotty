"""Synthetic-only ABI persistence test. Never read or decrypt real Dotty profiles."""
from pathlib import Path
import ctypes, json, sys

ROOT=Path(__file__).resolve().parent
assert ROOT.name=='agent-pins-dpapi' and ROOT.parent.name=='dist'
SYNTHETIC=json.dumps({"v":1,"items":["synthetic pin fixture ä 😀"]},ensure_ascii=False,separators=(',',':')).encode('utf-8')
CTX=b'fixture-context1'
WRONG=b'fixture-context2'
FILE=ROOT/'native-synthetic.bin'
dll=ctypes.CDLL(str(ROOT/'dottypins.dll'))
dll.blood_thread_enter.argtypes=[]
dll.blood_thread_enter.restype=ctypes.c_int32
dll.blood_thread_leave.argtypes=[]
dll.blood_thread_leave.restype=None
dll.blood_last_trap_code.argtypes=[]
dll.blood_last_trap_code.restype=ctypes.c_int32
for name in ['dotty_pins_protect','dotty_pins_unprotect']:
 fn=getattr(dll,name)
 fn.argtypes=[ctypes.c_void_p,ctypes.c_size_t,ctypes.c_void_p,ctypes.c_size_t,ctypes.c_void_p,ctypes.c_size_t]
 fn.restype=ctypes.c_uint64

def invoke(name,data,context=CTX,cap=1048576):
 # All inputs are fixed synthetic bytes or outputs derived from those only.
 buf=ctypes.create_string_buffer(data,max(1,len(data)))
 ctx=ctypes.create_string_buffer(context,max(1,len(context)))
 output=ctypes.create_string_buffer(cap)
 ctypes.memset(output,255,cap)
 n=getattr(dll,name)(buf,len(data),ctx,len(context),output,cap)
 assert dll.blood_last_trap_code()==0,'unexpected ABI trap'
 assert n<=cap
 # Failure never leaves previous plaintext accessible in caller output.
 if n==0: assert output.raw==bytes(cap)
 result=bytes(output.raw[:n])
 ctypes.memset(output,0,cap)
 ctypes.memset(buf,0,len(buf))
 return result

mode=sys.argv[1] if len(sys.argv)>1 else 'write'
assert mode in ('write','reopen')
dll.blood_thread_enter()
try:
 if mode=='write':
  assert not FILE.exists()
  a=invoke('dotty_pins_protect',SYNTHETIC)
  b=invoke('dotty_pins_protect',SYNTHETIC)
  assert len(a)>8 and a.startswith(b'DTPIN2\r\n') and a!=b
  assert SYNTHETIC not in a
  assert invoke('dotty_pins_unprotect',a)==SYNTHETIC
  assert not invoke('dotty_pins_unprotect',a,WRONG)
  assert not invoke('dotty_pins_unprotect',a[:-1])
  corrupt=bytearray(a);corrupt[-1]^=1
  assert not invoke('dotty_pins_unprotect',bytes(corrupt))
  assert not invoke('dotty_pins_unprotect',b'BADMAGIC'+a[8:])
  assert not invoke('dotty_pins_unprotect',a,cap=2)
  assert not invoke('dotty_pins_protect',SYNTHETIC,cap=16)
  assert not invoke('dotty_pins_protect',SYNTHETIC,b'invalid')
  assert not invoke('dotty_pins_protect',b'')
  # Large synthetic JSON including whitespace and Unicode; no account or user data.
  large=json.dumps({"v":1,"items":[str(i)+'😀ä'*3999 for i in range(12)]},ensure_ascii=False,separators=(',',':')).encode('utf-8')
  encrypted=invoke('dotty_pins_protect',large)
  assert encrypted and len(encrypted)<=1048576
  assert invoke('dotty_pins_unprotect',encrypted)==large
  FILE.write_bytes(a)
  print('Native ABI: synthetic roundtrip, random ciphertext, wrong context, malformed envelope, truncation, tampering, small capacity, wiped failures and large fixture PASS; ciphertext bytes',len(a),len(encrypted))
 else:
  assert FILE.is_file()
  ciphertext=FILE.read_bytes()
  assert invoke('dotty_pins_unprotect',ciphertext)==SYNTHETIC
  assert not invoke('dotty_pins_unprotect',ciphertext,WRONG)
  print('Native ABI reopened synthetic ciphertext in a separate process: PASS')
finally:
 dll.blood_thread_leave()
