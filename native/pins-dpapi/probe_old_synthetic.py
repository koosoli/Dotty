"""Probe only the newly generated synthetic old Electron ciphertext.

No real profiles, Local State files, credentials, or key extraction. The raw
DPAPI probe determines format interop, not decryption of any real account data.
"""
from pathlib import Path
import ctypes
ROOT=Path(__file__).resolve().parent
assert ROOT.name=='agent-pins-dpapi' and ROOT.parent.name=='dist'
cipher=(ROOT/'old-synthetic-graceful.bin').read_bytes()
assert 1<=len(cipher)<=1024
expected=b'{"v":1,"items":["synthetic pin fixture \xc3\xa4 \xf0\x9f\x98\x80"]}'

class DATA_BLOB(ctypes.Structure):
    _fields_=[('cbData',ctypes.c_uint32),('pbData',ctypes.c_void_p)]
crypt=ctypes.WinDLL('crypt32',use_last_error=True)
kernel=ctypes.WinDLL('kernel32',use_last_error=True)
crypt.CryptUnprotectData.argtypes=[ctypes.POINTER(DATA_BLOB),ctypes.c_void_p,ctypes.c_void_p,ctypes.c_void_p,ctypes.c_void_p,ctypes.c_uint32,ctypes.POINTER(DATA_BLOB)]
crypt.CryptUnprotectData.restype=ctypes.c_int
kernel.LocalFree.argtypes=[ctypes.c_void_p];kernel.LocalFree.restype=ctypes.c_void_p
buf=ctypes.create_string_buffer(cipher)
blob=DATA_BLOB(len(cipher),ctypes.addressof(buf));out=DATA_BLOB()
# No entropy, no UI, no machine scope. Only fixed synthetic old ciphertext.
ok=crypt.CryptUnprotectData(ctypes.byref(blob),None,None,None,None,1,ctypes.byref(out))
error=ctypes.get_last_error() if not ok else 0
try:
    matches=bool(ok and out.cbData==len(expected) and ctypes.string_at(out.pbData,out.cbData)==expected)
    print('Synthetic Electron old bytes:',len(cipher),'known tag',cipher[:3]==b'v10','raw DPAPI accepted',bool(ok),'matched synthetic text',matches,'error',error)
finally:
    if out.pbData:
        ctypes.memset(out.pbData,0,out.cbData)
        kernel.LocalFree(out.pbData)
# Native v2 adapter must not attempt to decode v1 as if it were v2.
dll=ctypes.CDLL(str(ROOT/'dottypins.dll'))
dll.blood_thread_enter.restype=ctypes.c_int32;dll.blood_thread_enter()
f=dll.dotty_pins_unprotect
f.argtypes=[ctypes.c_void_p,ctypes.c_size_t,ctypes.c_void_p,ctypes.c_size_t,ctypes.c_void_p,ctypes.c_size_t];f.restype=ctypes.c_uint64
context=ctypes.create_string_buffer(b'fixture-context1')
dest=ctypes.create_string_buffer(1024)
ctypes.memset(dest,255,1024)
try:
    n=f(buf,len(cipher),context,16,dest,1024)
    assert n==0 and dest.raw==bytes(1024)
    print('Native v2 rejects synthetic Electron v1 format and wipes output: PASS')
finally:
    dll.blood_thread_leave()
