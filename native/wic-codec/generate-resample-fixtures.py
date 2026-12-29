from pathlib import Path
import numpy as np
from PIL import Image
import hashlib,zlib
r=Path(__file__).parent;d=r/'resample-fixtures';d.mkdir(exist_ok=True);rng=np.random.default_rng(20261229)
for i,(w,h) in enumerate([(257,301),(641,379),(1920,1080),(1080,1920),(8192,31),(999,177),(257,257),(640,641)]):
 y,x=np.mgrid[:h,:w];a=np.zeros((h,w,4),np.uint8)
 if i in (0,2,6):a[:,:,:3]=rng.integers(0,256,(h,w,3),dtype=np.uint8);a[:,:,3]=rng.integers(0,256,(h,w),dtype=np.uint8)
 elif i in (1,5):a[:,:,:3]=np.stack([(x*3)%256,(y*5)%256,(x+y)%256],2);a[:,:,3]=((x//7+y//7)%2)*255
 else:a[:,:,:3]=255;a[:,:,3]=np.clip((x-w/4)*30,0,255)
 Image.fromarray(a).save(d/f'alpha{i}.png')
profile=Path(r'C:/Windows/System32/spool/drivers/color/sRGB Color Space Profile.icm').read_bytes()
assert hashlib.sha256(profile).hexdigest()=='2b3aa1645779a9e634744faf9b01e9102b0c9b88fd6deced7934df86b949af7e'
im=Image.open(d/'alpha1.png');im.save(d/'windows-srgb.png',icc_profile=profile);im.convert('RGB').save(d/'windows-srgb.jpg',icc_profile=profile,quality=90)
