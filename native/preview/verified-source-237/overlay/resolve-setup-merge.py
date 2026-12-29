import pathlib,re
p=pathlib.Path('.')
# UI donor contains exactly three ACP bytes in an otherwise UTF8 existing German label. Restore exact verified UTF8 source text.
for n in ('preview-main.cpp','preview-main-revision-fixture.cpp'):
 f=p/n;b=f.read_bytes();old=b'Dein ausgew\xe4hlter pers\xf6nlicher Dot wird automatisch gepr\xfcft';assert b.count(old)==1;f.write_bytes(b.replace(old,old.decode('cp1252').encode('utf-8'),1))
f=p/'preview-main-revision-fixture.cpp';s=f.read_text(encoding='utf-8-sig')
pattern=r'^<<<<<<< .*?\n(.*?)^\|\|\|\|\|\|\| .*?\n(.*?)^=======\n(.*?)^>>>>>>> .*?\n'
parts=list(re.finditer(pattern,s,re.M|re.S));assert len(parts)==2
a=parts[0];left=a.group(1);assert 'fixture_reply_source_' in left
merged=left.replace('bool hidden_fixture_=false;','bool hidden_fixture_=false;unsigned setup_fixture_dpi_=0;bool setup_fixture_google_=false;',1)
s=s[:a.start()]+merged+s[a.end():]
b=list(re.finditer(pattern,s,re.M|re.S));assert len(b)==1;part=b[0];right=part.group(3);assert 'hiddenSetupChromeFixture' in right and 'bool runReceive' in part.group(1)
right=right.replace(' int hiddenPanelFixture(HINSTANCE i,std::filesystem::path profile){',' int hiddenPanelFixture(HINSTANCE i,std::filesystem::path profile,bool runReceive){')
s=s[:part.start()]+right+s[part.end():]
assert '<<<<<<' not in s and '>>>>>>' not in s
f.write_text(s,encoding='utf-8',newline='\n')
def once(s,old,new):
 assert s.count(old)==1,(old[:90],s.count(old));return s.replace(old,new,1)
for name in ('preview-main.cpp','preview-main-revision-fixture.cpp'):
 f=p/name;s=f.read_text(encoding='utf-8-sig')
 s=once(s,'Add a password in your normal ChatGPT browser: Settings > Security > Add password.','If offered, add a password to your existing account in your usual browser: Settings > Security and login > Password > Add.')
 s=once(s,'Passwort im normalen ChatGPT-Browser hinzuf\\u00fcgen: Einstellungen > Sicherheit.','Falls angeboten: Im normalen ChatGPT-Browser unter Sicherheit und Anmeldung > Passwort > Hinzuf\\u00fcgen ein Passwort f\\u00fcr dasselbe Konto einrichten.')
 s=once(s,'int save=SaveDC(dc);if(official_visible_&&setup_plan_.body.valid())ExcludeClipRect(dc,body.left,body.top,body.right,body.bottom);','int save=SaveDC(dc);if(!save){EndPaint(window_,&ps);return true;}if(official_visible_&&setup_plan_.body.valid()&&ExcludeClipRect(dc,body.left,body.top,body.right,body.bottom)==ERROR){RestoreDC(dc,save);EndPaint(window_,&ps);return true;}')
 s=once(s,'if(controller_&&q.body.valid()){RECT b=q.body.rect();controller_->put_Bounds(b);}','if(controller_){if(!q.body.valid()||(official_visible_&&GetClientRect(window_,&r)&&!IsWindowVisible(window_)&&!hidden_test_mode()))controller_->put_IsVisible(FALSE);else{RECT b=q.body.rect();if(FAILED(controller_->put_Bounds(b)))controller_->put_IsVisible(FALSE);else if(official_visible_)controller_->put_IsVisible(TRUE);}}')
 f.write_text(s,encoding='utf-8',newline='\n')
print('Resolved only actual hidden fixture declarations/method; source visual eligibility wording and GDI clip fail closed')