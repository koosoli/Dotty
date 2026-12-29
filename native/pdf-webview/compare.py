from pathlib import Path
import fitz,sys
r=Path(sys.argv[1]);pages=0
for n in range(3):
 a=fitz.open(r/f'native-{n}.pdf');b=fitz.open(r/f'oracle-{n}.pdf');assert len(a)==len(b)
 for x,y in zip(a,b):
  i=x.get_pixmap();j=y.get_pixmap();assert (i.width,i.height)==(j.width,j.height) and i.samples==j.samples and x.get_text('words')==y.get_text('words');pages+=1
print('PASS reusable native PDF adapter exact pages',pages)
