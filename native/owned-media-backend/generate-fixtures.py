import pathlib,struct,zlib,sys
from PIL import Image
p=pathlib.Path(sys.argv[1]);assert p.name.startswith('fixture-') and p.is_dir()
def chunk(t,b):return struct.pack('>I',len(b))+t+b+struct.pack('>I',zlib.crc32(t+b)&0xffffffff)
raw=b''.join(b'\0'+bytes([x*40,y*40,80])*1 for y in range(4) for x in []) # unused
raw=b''.join(b'\0'+b''.join(bytes([x*40,y*40,80]) for x in range(4)) for y in range(4))
(p/'input.png').write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',4,4,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(raw))+chunk(b'IEND',b''))
im=Image.new('RGB',(4,4),(40,120,180));im.save(p/'input.jpg',quality=90)
raw=b''.join(b'\0'+bytes([40,80,y%256])*4 for y in range(1600))
(p/'portrait.png').write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',4,1600,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(raw))+chunk(b'IEND',b''))
