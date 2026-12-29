"""Generate only synthetic WIC comparison fixtures from earlier synthetic corpus."""
from pathlib import Path
import shutil,struct,zlib
from PIL import Image,ImageCms
import sys
root=Path(__file__).parent
src=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else root.parent/'agent-image-audit-20261229'/'fixtures'
dest=root/'fixtures';dest.mkdir(exist_ok=True)
for name in ['alpha.png','baseline.jpg','gray16.png','icc.png','large.png','opaque.png','orientation.jpg','palette.png','progressive.jpg','truncated.png']:
 shutil.copy2(src/name,dest/name)
def chunk(tag,b):
 body=tag+b;return struct.pack('>I',len(b))+body+struct.pack('>I',zlib.crc32(body))
opaque=(src/'opaque.png').read_bytes()
for name,gamma in [('linear-gamma.png',100000),('srgb-gamma.png',45455)]:
 (dest/name).write_bytes(opaque[:33]+chunk(b'gAMA',struct.pack('>I',gamma))+opaque[33:])
im=Image.open(src/'opaque.png').convert('RGB');im.convert('CMYK').save(dest/'cmyk.jpg','JPEG',quality=90);im.convert('L').save(dest/'gray.jpg','JPEG',quality=90)
lab=ImageCms.ImageCmsProfile(ImageCms.createProfile('LAB')).tobytes();im.save(dest/'lab-profile.png','PNG',icc_profile=lab)
