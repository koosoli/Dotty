from pathlib import Path
import subprocess,time,statistics
p=Path(__file__).resolve().parent;timings=[]
for i in range(3):
    start=time.perf_counter();r=subprocess.run([str(p/'fixture.exe'),str(p/'settings.bin')],capture_output=True,creationflags=subprocess.CREATE_NO_WINDOW,timeout=10);timings.append(time.perf_counter()-start)
    print(r.returncode,r.stdout.decode(errors='replace'),r.stderr.decode(errors='replace'));assert r.returncode==0 and b'OK:mic-coordinator' in r.stdout
print('3/3 synthetic host passes',round(statistics.median(timings)*1000,2),'ms')
