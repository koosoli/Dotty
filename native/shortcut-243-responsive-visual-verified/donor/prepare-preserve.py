from pathlib import Path
import hashlib,difflib,sys
source,out=map(Path,sys.argv[1:]);raw=source.read_bytes();assert hashlib.sha256(raw).hexdigest()=='369857fc82a474ccb24af63ecae8d93b257a597863c15f3a732c52650371b356';old=raw.decode('utf-8');newline='\r\n' if '\r\n' in old else '\n';s=old.replace('\r\n','\n');old=s
needle='function showShortcutStatus(){'
assert s.count(needle)==1
helper='''// Preserve the original responsive shortcut hint line box. The legacy
// text is layout-only and aria-hidden; only the actual native hint is visible.
function showNativeShortcutHint(note){
 if(!note)return;
 let reserve=note.querySelector('[data-native-shortcut-reserve]'),visible=note.querySelector('[data-native-shortcut-visible]');
 if(!reserve||!visible){
  reserve=document.createElement('span');reserve.dataset.nativeShortcutReserve='true';reserve.setAttribute('aria-hidden','true');reserve.style.visibility='hidden';
  visible=document.createElement('span');visible.dataset.nativeShortcutVisible='true';visible.style.position='absolute';visible.style.inset='0';visible.style.display='block';
  note.style.position='relative';note.replaceChildren(reserve,visible);
 }
 const previous=t('shortcutNote'),current=t('nativeShortcutNote');
 if(reserve.textContent!==previous)reserve.textContent=previous;
 if(visible.textContent!==current)visible.textContent=current;
}
'''
s=s.replace(needle,helper+needle)
needle="field.placeholder='Control+Alt+Shift';field.dataset.nativeChordHint='true';if(note)note.textContent=t('nativeShortcutNote');";assert s.count(needle)==1;s=s.replace(needle,"field.placeholder='Control+Alt+Shift';field.dataset.nativeChordHint='true';showNativeShortcutHint(note);")
needle="if(field.dataset.nativeChordHint==='true'){delete field.dataset.nativeChordHint;field.placeholder='Control+Alt+Shift+D';if(note)note.textContent=t('shortcutNote');}";assert s.count(needle)==1;s=s.replace(needle,"if(field.dataset.nativeChordHint==='true'){delete field.dataset.nativeChordHint;field.placeholder='Control+Alt+Shift+D';if(note){note.style.removeProperty('position');note.textContent=t('shortcutNote');}}")
out.write_bytes(s.replace('\n',newline).encode('utf-8'));patch=''.join(difflib.unified_diff(old.splitlines(True),s.splitlines(True),'a/ui-assets/avatar.js','b/ui-assets/avatar.js'));(out.parent/'preserve-shortcut-ui.patch').write_text(patch,encoding='utf-8',newline='\n');print('base',hashlib.sha256(raw).hexdigest(),'donor',hashlib.sha256(out.read_bytes()).hexdigest(),'patch',hashlib.sha256((out.parent/'preserve-shortcut-ui.patch').read_bytes()).hexdigest())
