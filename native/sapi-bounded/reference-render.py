from pathlib import Path
import os,json,subprocess,time,base64,struct
root=Path(__file__).resolve().parent
exe=Path(os.environ['SystemRoot'])/'System32/WindowsPowerShell/v1.0/powershell.exe'
program=r"""
$ErrorActionPreference='Stop'
[Console]::InputEncoding=[Console]::OutputEncoding=[Text.UTF8Encoding]::new($false)
Add-Type -AssemblyName System.Speech
$s=[System.Speech.Synthesis.SpeechSynthesizer]::new()
$stream=[IO.MemoryStream]::new()
try {
 $request=[Console]::In.ReadToEnd()|ConvertFrom-Json
 $s.SetOutputToWaveStream($stream)
 $s.Rate=$request.rate
 $s.Volume=$request.volume
 $s.SelectVoice($request.name)
 $s.Speak($request.text)
 $s.SetOutputToNull()
 [Console]::WriteLine([Convert]::ToBase64String($stream.ToArray()))
} finally {
 $s.Dispose()
 $stream.Dispose()
}
"""
fixtures=[
 dict(key='de',name='Microsoft Hedda Desktop',text='Guten Morgen, dies ist ein kurzer Test.',rate=0,volume=100),
 dict(key='en',name='Microsoft David Desktop',text='Good morning, this is a short test.',rate=0,volume=100),
]
def waveformat(b):
 assert b[:4]==b'RIFF' and b[8:12]==b'WAVE'
 pos=12;fmt=data=None;chunks=[]
 while pos+8<=len(b):
  id,size=struct.unpack_from('<4sI',b,pos);pos+=8;assert pos+size<=len(b)
  chunks.append((id.decode('ascii'),size))
  if id==b'fmt ':fmt=struct.unpack_from('<HHIIHH',b,pos)
  if id==b'data':data=b[pos:pos+size]
  pos+=size+(size&1)
 assert fmt and data is not None
 return fmt,chunks,data
def render(f):
 start=time.perf_counter()
 r=subprocess.run([str(exe),'-NoProfile','-NonInteractive','-Command',program],input=json.dumps(f).encode('utf-8'),capture_output=True,timeout=12,creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0),check=True)
 b=base64.b64decode(r.stdout.strip(),validate=True)
 return b,1000*(time.perf_counter()-start)
if __name__=='__main__':
 for f in fixtures:
  b,ms=render(f);fmt,chunks,data=waveformat(b)
  (root/('reference-'+f['key']+'.wav')).write_bytes(b)
  print(json.dumps(dict(fixture=f['key'],elapsedMs=ms,bytes=len(b),fmt=fmt,chunks=chunks,pcmBytes=len(data))))
