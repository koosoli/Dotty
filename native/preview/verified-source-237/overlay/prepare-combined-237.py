import pathlib,sys
p=pathlib.Path('.')
a=pathlib.Path(sys.argv[1])
s=(a/'prepare-owner-seam.py').read_text(encoding='utf-8')
# PanelState already contains the exact tested capability projection and
# optional audio methods from the identical 235 base. Only patch main seam.
s=s[:s.index("f=p/'local-panel.cpp'")]+s[s.index('methods='):]
for old,new,count in [
 ('uint64_t next_status_=0,controller_id_=0;','uint64_t next_status_=0,controller_id_=0,official_create_epoch_=0;',2),
 ('auto oldImage=panel_->current_image();auto outcome=','auto oldImage=panel_->current_image();auto oldRevision=panel_->reply_revision();auto outcome=',2),
 ('closing_=true;cancel_approval();','closing_=true;heartbeat_.close();heartbeat_active_=false;cancel_approval();',2),
 ('setup_selection_.clear();if(startup_resume_.active())','auth_return_.clear();if(official_create_epoch_!=UINT64_MAX)++official_create_epoch_;setup_selection_.clear();if(startup_resume_.active())',2),
]:
 assert s.count(old)==count,(old,s.count(old))
 s=s.replace(old,new)
exec(compile(s,'prepare-owner-seam-237','exec'),{'__name__':'__main__'})
f=p/'preview-main-revision-fixture.cpp'; s=f.read_text(encoding='utf-8')
anchor='#ifdef DOTTY_PREVIEW_HOST_FIXTURE\n int hiddenPanelFixture'
assert s.count(anchor)==1
s=s.replace(anchor,(p/'hidden-audio-fixture.inc').read_text(encoding='utf-8')+'\n'+anchor,1)
f.write_text(s,encoding='utf-8',newline='\n')
for name in ('preview-state.json','preview-state-generic.json'):
 f=p/name;s=f.read_text(encoding='utf-8');assert s.count('0.14.0-preview.2.3.6')==1
 f.write_text(s.replace('0.14.0-preview.2.3.6','0.14.0-preview.2.3.7'),encoding='utf-8',newline='\n')
print('237 source-only exact auth/visible startup + proven capability donor + optional fake audio seam')