from pathlib import Path
import subprocess,struct,statistics,time
p=Path(__file__).parent
r=subprocess.run(['node',str(p/'reference.cjs'),str(p/'expected.pcm'),str(p/'normalization.bin')],creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,timeout=10);assert r.returncode==0,r.stderr
ms=[]
for i in range(3):
 start=time.perf_counter();r=subprocess.run([str(p/'fixture.exe'),str(p/'actual.pcm'),str(p/'normalization.bin')],creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True,timeout=10);ms.append((time.perf_counter()-start)*1000);print(r.stdout,r.stderr);assert r.returncode==0 and b'OK:reply-audio' in r.stdout
 a=(p/'actual.pcm').read_bytes();b=(p/'expected.pcm').read_bytes();assert len(a)==len(b) and len(a)%2==0
 x=struct.unpack('<'+'h'*(len(a)//2),a);y=struct.unpack('<'+'h'*(len(b)//2),b);err=[abs(c-d) for c,d in zip(x,y)];assert max(err)<=1,(max(err),sum(err));print('PCM samples',len(x),'max error',max(err),'differing',sum(e>0 for e in err))
print('3/3 hidden fake lifecycle tests; median',statistics.median(ms),'ms')
