from pathlib import Path
import sys,json,hashlib,math
from PIL import Image,ImageChops
rp,bp=map(Path,sys.argv[1:]);runs=json.loads(rp.read_text(encoding='utf-8-sig'));binding=json.loads(bp.read_text());assert len(runs)==22 and not binding['route_enabled'];H=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
R={(x['role'],x['mode'],x['language']):x for x in runs};assert len(R)==22
for x in runs:
 assert x['exit']==0 and Path(x['stdout']).read_text().strip().endswith('PASS synthetic hidden local shortcut source only; no focus/visible/account/hook') and not Path(x['stderr']).read_bytes()
 assert Path(x['capture']).parent.name==binding['roles'][x['role']]['directory']
cap=lambda role,mode,lang:Path(R[role,mode,lang]['capture'])
def rec(role,mode,lang,n):return json.loads((cap(role,mode,lang)/(n+'.json')).read_text(encoding='utf-8'))
def im(role,mode,lang,n):return Image.open(cap(role,mode,lang)/(n+'.png')).convert('RGBA')
def diff(a,b,region=None):
 assert a.size==b.size;w,h=a.size;aa=a.tobytes();bb=b.tobytes();inside=outside=0
 for i in range(w*h):
  if aa[4*i:4*i+4]==bb[4*i:4*i+4]:continue
  x=i%w;y=i//w
  if region and region[0]<=x<region[2] and region[1]<=y<region[3]:inside+=1
  else:outside+=1
 return inside,outside
out={'schema':'dotty-243-shortcut-paired-visual-proof-v1','route_enabled':False,'binding_sha256':H(bp),'runs':len(runs),'exact_other_frames':[],'native_settings':[],'errors':[]}
for mode in ('none','chat','reply','peek','history','brain','coding'):
 a,b=im('old',mode,'de','frame'),im('new',mode,'de','frame');n=diff(a,b)[1];same_meta=rec('old',mode,'de','frame')==rec('new',mode,'de','frame');out['exact_other_frames'].append({'mode':mode,'different_pixels':n,'geometry_equal':same_meta})
 if n or not same_meta:out['errors'].append(mode+' different source frame/geometry')
for lang in ('de','en'):
 for stage in ('top','bottom'):
  a,b=im('old','legacy',lang,stage),im('new','legacy',lang,stage);n=diff(a,b)[1];legacy_old=rec('old','legacy',lang,stage);legacy_new=rec('new','legacy',lang,stage);assert legacy_new['shortcut'].pop('reserveHidden') is False and legacy_new['shortcut'].pop('hintFits') is True;same=legacy_old==legacy_new;out['exact_other_frames'].append({'mode':'legacy-'+lang+'-'+stage,'different_pixels':n,'geometry_equal':same});
  if n or not same:out['errors'].append('legacy '+lang+' '+stage+' differs')
  ar,br=rec('old','settings',lang,stage),rec('new','settings',lang,stage);asr,bsr=ar['shortcut'],br['shortcut'];a,b=im('old','settings',lang,stage),im('new','settings',lang,stage)
  sections=[asr['section'],bsr['section']];region=(math.floor(min(x[0] for x in sections))-2, math.floor(min(x[1] for x in sections))-2,math.ceil(max(x[0]+x[2] for x in sections))+2,math.ceil(max(x[1]+x[3] for x in sections))+2)
  inside,outside=diff(a,b,region);outer=all(ar[k]==br[k] for k in ('viewport','dpr','panel','body','mascot','mascotWrap','legend','feedback'));
  # Document-coordinate rows: only shortcutChat capability and section note/status should change.
  ra={x['name']:x for x in ar['rows']};rb={x['name']:x for x in br['rows']};assert set(ra)==set(rb);drift=[]
  for name in sorted(ra):
   if name=='shortcutChat':continue
   aa,bb=ra[name],rb[name];norm=lambda row,scroll:{**row,'rect':[row['rect'][0],row['rect'][1]+scroll,*row['rect'][2:]],'label':[row['label'][0],row['label'][1]+scroll,*row['label'][2:]]}
   if norm(aa,ar['scroll'][0])!=norm(bb,br['scroll'][0]):drift.append(name)
  short_ok=asr['disabled'] is True and asr['placeholder']=='Control+Alt+Shift+D' and bsr['disabled'] is False and bsr['placeholder']=='Control+Alt+Shift' and bsr['value']=='Control+Alt+Shift' and bsr['title']==bsr['noteText'] and bsr['reserveHidden'] is True and bsr['hintFits'] is True and ('Loslassen' if lang=='de' else 'on release') in bsr['noteText'] and bsr['statusText']==('Gespeichertes Chat-Kürzel aktiv.' if lang=='de' else 'Saved chat shortcut active.')
  out['native_settings'].append({'language':lang,'stage':stage,'inside_shortcut_pixels':inside,'outside_shortcut_pixels':outside,'outer_geometry_equal':outer,'outside_row_document_drift':drift,'scroll_old':ar['scroll'],'scroll_new':br['scroll'],'shortcut_old':asr,'shortcut_new':bsr,'actual_status_correct':short_ok})
  if not short_ok:out['errors'].append('actual shortcut status/placeholder '+lang+' '+stage)
  if not outer or drift or outside:out['errors'].append('outside shortcut visual/geometry drift '+lang+' '+stage)
 # Actual same-panel state updates must not overwrite deliberately cleared synthetic unsaved field.
 for stage,label in [('conflict','Chat-Kürzel nicht verfügbar.' if lang=='de' else 'Chat shortcut unavailable.'),('disabled','Chat-Kürzel deaktiviert.' if lang=='de' else 'Chat shortcut disabled.'),('unknown','Chat-Kürzel noch nicht bestätigt.' if lang=='de' else 'Chat shortcut registration not confirmed.'),('blank','Chat-Kürzel deaktiviert.' if lang=='de' else 'Chat shortcut disabled.')]:
  row=rec('new','settings',lang,stage)['shortcut'];
  if row['value']!='' or row['statusText']!=label:out['errors'].append('same-panel non-destructive status '+lang+' '+stage)
for x in runs:
 root=Path(x['capture']);x['capture_sha256']={f.name:H(f) for f in root.iterdir() if f.is_file()};x['stdout_sha256']=H(Path(x['stdout']));x['stderr_sha256']=H(Path(x['stderr']));
out['run_provenance']=runs;receipt=rp.with_name(rp.stem+'-comparison.json');receipt.write_text(json.dumps(out,indent=2,ensure_ascii=False)+'\n',encoding='utf-8');print('receipt',receipt,H(receipt),'errors',out['errors']);assert not out['errors'],'Pair visual/source differences: preserve current route disabled; inspect precise receipt'
print('PASS exact 243 paired settings/native status + legacy and all seven non-settings source frames, no outside shortcut variation')
