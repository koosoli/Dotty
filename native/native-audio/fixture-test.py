from pathlib import Path
from tempfile import TemporaryDirectory
import hashlib, shutil, subprocess, time, statistics, sys
root=Path(__file__).resolve().parent
host=root/'dotty-native-audio.exe'
worker=root/'dotty-sapi-render.exe'
def invoke(exe,mode):
 start=time.perf_counter()
 p=subprocess.run([str(exe)],input=mode,stdout=subprocess.PIPE,stderr=subprocess.PIPE,
                  creationflags=subprocess.CREATE_NO_WINDOW,timeout=12,check=True)
 assert not p.stderr,(mode,p.stderr)
 return p.stdout,1000*(time.perf_counter()-start)
def run(mode,expected,exe=host):
 result,ms=invoke(exe,mode)
 assert result==expected,(mode,result,expected)
 return ms
for mode in (b'D',b'E'):
 times=[run(mode,b'OK:null-sink') for _ in range(3)]
 print(mode.decode(), '3/3 median ms',round(statistics.median(times),2))
for mode in (b'C',b'T',b'B',b'X'):
 times=[run(mode,b'OK:null-sink') for _ in range(3)]
 print(mode.decode(), '3/3 median ms',round(statistics.median(times),2))
for mode in (b'',b'Z',b'DE'):
 run(mode,b'ERR:selector')
print('invalid selectors 3/3')
with TemporaryDirectory(prefix='synthetic-reject-',dir=root) as temp:
 p=Path(temp);h=p/host.name;w=p/worker.name
 shutil.copyfile(host,h)
 run(b'D',b'ERR:9',h)
 shutil.copyfile(worker,w)
 b=bytearray(w.read_bytes());b[-1]^=1;w.write_bytes(b)
 assert hashlib.sha256(w.read_bytes()).digest()!=hashlib.sha256(worker.read_bytes()).digest()
 run(b'D',b'ERR:9',h)
 print('missing helper and altered helper 2/2 rejected')
print('23 synthetic fixture invocations passed; no physical audio.')
