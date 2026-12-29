from pathlib import Path
import runpy,subprocess,time,json,math,array,statistics,struct,hashlib
root=Path(__file__).resolve().parent
r=runpy.run_path(str(root/'reference-render.py'));render_ref=r['render'];waveformat=r['waveformat']
fixtures=[dict(f,mode=f['key'][0].upper()) for f in r['fixtures']]
fixtures += [dict(fixtures[0],key='de-var',mode='d',rate=-2,volume=70),dict(fixtures[1],key='en-var',mode='e',rate=2,volume=60)]
exe=root/'dotty-sapi-render.exe'
def render_native(f):
 t=time.perf_counter()
 label=f['name'].encode('utf-16le');locale=('de-DE' if f['key'].startswith('de') else 'en-US').encode('utf-16le');txt=f['text'].encode('utf-16le')
 frame=struct.pack('<4sHHHhHHII',b'DSR1',len(label)//2,len(locale)//2,len(txt)//2,f['rate'],f['volume'],1,2097152,0)+label+locale+txt
 p=subprocess.run([str(exe)],input=frame,capture_output=True,check=True,timeout=12,creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0))
 assert p.stdout!=b'ERR!',f['key']
 return p.stdout,1000*(time.perf_counter()-t)
def pcm(b):
 fmt,chunks,data=waveformat(b)
 assert struct.unpack_from('<I',b,4)[0]==len(b)-8
 assert fmt==(1,1,22050,44100,2,16)
 a=array.array('h');a.frombytes(data)
 return fmt,chunks,a
def stats(a):
 return dict(samples=len(a),peak=max(abs(i) for i in a),rms=math.sqrt(sum(i*i for i in a)/len(a)))
def compare(a,b):
 if len(a)!=len(b):return {'sameLength':False,'samplesA':len(a),'samplesB':len(b)}
 n=len(a)
 sa=sum(a);sb=sum(b);saa=sum(i*i for i in a);sbb=sum(j*j for j in b);sab=sum(i*j for i,j in zip(a,b))
 den=math.sqrt((saa-sa*sa/n)*(sbb-sb*sb/n))
 corr=(sab-sa*sb/n)/den if den else None
 diff=sum((i-j)**2 for i,j in zip(a,b))
 return dict(sameLength=True,equal=a==b,correlation=corr,normalizedRmse=math.sqrt(diff/saa) if saa else None,
             maxDiff=max(abs(i-j) for i,j in zip(a,b)),different=sum(i!=j for i,j in zip(a,b)))
results=[]
for fixture in fixtures:
 refs=[];natives=[];times=[[],[]]
 rounds=3 if fixture['key'] in ('de','en') else 2
 for i in range(rounds):
  for mode in ([0,1] if i%2==0 else [1,0]):
   b,ms=(render_ref if mode==0 else render_native)(fixture);times[mode].append(ms)
   (refs if mode==0 else natives).append(b)
 f0,c0,a0=pcm(refs[0]);f1,c1,b1=pcm(natives[0])
 pairs=[compare(pcm(x)[2],pcm(y)[2]) for x,y in zip(refs,natives)]
 baseline=[compare(a0,pcm(x)[2]) for x in refs[1:]]
 native_repeat=[compare(b1,pcm(x)[2]) for x in natives[1:]]
 result=dict(fixture=fixture['key'],rate=fixture['rate'],volume=fixture['volume'],format=f0,
             chunksRef=c0,chunksNative=c1,reference=stats(a0),native=stats(b1),
             refMedianMs=statistics.median(times[0]),nativeMedianMs=statistics.median(times[1]),
             pairs=pairs,baselineRepeat=baseline,nativeRepeat=native_repeat)
 results.append(result)
 print(json.dumps(result),flush=True)
(root/'render-results.json').write_text(json.dumps(results,indent=2),encoding='utf-8')
