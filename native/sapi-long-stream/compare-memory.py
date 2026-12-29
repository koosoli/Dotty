import subprocess,struct,hashlib,time,pathlib,sys
old,new=map(pathlib.Path,sys.argv[1:3])
def req(label,locale,text,version,owner):
 parts=[x.encode('utf-16le') for x in (label,locale,text)];base=version+struct.pack('<HHHhHHII',*(len(x)//2 for x in parts),0,100,1,2097152,0)
 return base+(struct.pack('<Q',owner) if version==b'DSR2' else b'')+b''.join(parts)
def get(exe,data):
 start=time.perf_counter();p=subprocess.run([str(exe.resolve())],input=data,capture_output=True,creationflags=subprocess.CREATE_NO_WINDOW,timeout=10);assert p.returncode==0 and not p.stderr;return p.stdout,(time.perf_counter()-start)*1000
def decode(b,owner):
 assert b[:4]==b'DSW2';z,o,n,rate,ch,bits,res=struct.unpack_from('<IQIIHHI',b,4);assert (z,o,rate,ch,bits,res)==(0,owner,22050,1,16,0)
 at=32;data=bytearray()
 while at<len(b) and b[at:at+4]==b'PCM2':
  off,count,o=struct.unpack_from('<IIQ',b,at+4);assert off==len(data) and o==owner and 2<=count<=65536 and count%2==0;at+=20;assert at+count<=len(b);data+=b[at:at+count];at+=count
 assert b[at:at+4]==b'END2' and struct.unpack_from('<IIQ',b,at+4)==(n,0,owner) and at+20==len(b) and len(data)==n;return bytes(data)
for i,(label,locale,text) in enumerate([('Microsoft Hedda Desktop','de-DE','Guten Morgen, dies ist ein kurzer Test.'),('Microsoft David Desktop','en-US','Good morning, this is a short test.')],1):
 a,ms1=get(old,req(label,locale,text,b'DSR1',i));b,ms2=get(new,req(label,locale,text,b'DSR2',i));pcm=decode(b,i);assert a[:4]==b'RIFF' and a[46:]==pcm;print(locale,len(pcm)//2,'samples exact PCM SHA',hashlib.sha256(pcm).hexdigest(),'DSR1/DSR2 ms',round(ms1,2),round(ms2,2))
