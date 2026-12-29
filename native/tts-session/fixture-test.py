from pathlib import Path
import subprocess,time,statistics
p=Path(__file__).resolve().parent/'fixture.exe';timings=[]
for i in range(3):
    start=time.perf_counter();r=subprocess.run([str(p)],capture_output=True,creationflags=subprocess.CREATE_NO_WINDOW,timeout=30);timings.append(time.perf_counter()-start)
    print(r.returncode,r.stdout.decode(errors='replace'),r.stderr.decode(errors='replace'));assert r.returncode==0 and b'OK:tts-host' in r.stdout
print('3/3 synthetic end-to-end passes; median seconds',round(statistics.median(timings),3))
