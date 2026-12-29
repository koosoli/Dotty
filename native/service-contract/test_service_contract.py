from pathlib import Path
import ctypes as C,sys,uuid,threading,concurrent.futures,subprocess
from dataclasses import replace
from service_contract import Fs,Settings,LocalService
ROOT=Path(__file__).resolve().parent
SCRATCH=ROOT/'fixtures';SCRATCH.mkdir(exist_ok=True)
assert SCRATCH.resolve().is_relative_to(ROOT)
def folder():
 p=SCRATCH/uuid.uuid4().hex;p.mkdir();return p
def junction(path,target):
 assert path.parent.resolve().is_relative_to(SCRATCH) and target.resolve().is_relative_to(SCRATCH)
 def q(p):return "'"+str(p).replace("'","''")+"'"
 r=subprocess.run(['powershell','-NoProfile','-NonInteractive','-Command',f"$ErrorActionPreference='Stop'; New-Item -ItemType Junction -Path {q(path)} -Target {q(target)} | Out-Null"],capture_output=True,creationflags=subprocess.CREATE_NO_WINDOW)
 assert not r.returncode,r.stderr
def denied(fn):
 try:fn()
 except (ValueError,OSError,PermissionError):return True
 return False
checks=[]
def verify(label,ok):assert ok,label;checks.append(label)
atomic=Path(sys.argv[1]).resolve();settingslib=Path(sys.argv[2]).resolve();source=Path(sys.argv[3]).resolve()
assert atomic.name=='adapter.dll' and 'dist' in atomic.parts
assert settingslib.name=='settingsprobe.dll' and 'dist' in settingslib.parts
assert (source/'settings-frame.cjs').is_file()
clock=[10.];OWNER=0xf17e
downloads=folder();settings=Settings(C.WinDLL(str(settingslib)),source)
svc=LocalService(Fs(C.WinDLL(str(atomic))),settings,downloads,OWNER,clock=lambda:clock[0])
verify('default typed snapshot 51 fields and outputRoot empty',len(settings.current)==51 and settings.current['outputRoot']=='' and settings.current['language']=='en')
t=svc.prepare(OWNER,'txt',b'denied')
verify('default read-only preview no Dotty before consent',not (downloads/'Dotty').exists())
verify('denial and replay refuse default creation',svc.approve(OWNER,t,False) is None and svc.approve(OWNER,t,True) is None and not (downloads/'Dotty').exists())
# Explicit local picker request; synthetic callback only; no native picker DLL.
verify('wrong owner cannot begin picker',denied(lambda:svc.begin_picker(OWNER+1,'workspace')))
verify('wrong purpose refused',denied(lambda:svc.begin_picker(OWNER,'attachment')))
with concurrent.futures.ThreadPoolExecutor(1) as pool:
 verify('wrong thread cannot begin picker',pool.submit(lambda:denied(lambda:svc.begin_picker(OWNER,'workspace'))).result())
t=svc.prepare(OWNER,'txt',b'old pending')
p=folder();pick=svc.begin_picker(OWNER,'workspace')
verify('forged picker ticket refused',svc.finish_picker(OWNER,replace(pick),p) is False)
with concurrent.futures.ThreadPoolExecutor(1) as pool:
 verify('wrong thread cannot finish picker',pool.submit(lambda:denied(lambda:svc.finish_picker(OWNER,pick,p))).result())
verify('wrong owner cannot finish picker',denied(lambda:svc.finish_picker(OWNER+1,pick,p)))
verify('approval blocked while picker pending',svc.approve(OWNER,t,True) is None and not (downloads/'Dotty').exists())
verify('same thread exact picker root updates typed settings',svc.finish_picker(OWNER,pick,p) and settings.current['outputRoot']==str(p))
verify('one-shot picker replay refused',svc.finish_picker(OWNER,pick,downloads) is False)
verify('root change invalidates pending default output',svc.approve(OWNER,t,True) is None and not (downloads/'Dotty').exists())
# One pending output, protected settings form cannot inject root/URL/grant.
t=svc.prepare(OWNER,'txt',b'old form context')
verify('one pending output limit',denied(lambda:svc.prepare(OWNER,'txt',b'other')))
prior=settings.current.copy()
observer=settings.current;observer['outputRoot']=str(downloads)
verify('observer snapshot cannot mutate protected state',settings.current['outputRoot']==str(p))
svc.form(OWNER,{'outputRoot':str(downloads),'url':'https://chatgpt.com/dots/injected','brainText':'injected','x':99,'panelSizes':{'chat':[500,500]},'rememberMic':True,'micApproved':True,'name':'Synthetic 🐱'})
for k in ('outputRoot','url','brainText','x','panelSizes','micApproved'):verify('protected field '+k,settings.current[k]==prior[k])
verify('ordinary prefs and rememberMic normalized',settings.current['name']=='Synthetic 🐱' and settings.current['rememberMic'] is True)
verify('accepted settings revision cancels pending output',svc.approve(OWNER,t,True) is None and not (p/'outputs').exists())
# Frozen bytes + exact callback.
data=bytearray(b'approved payload')
t=svc.prepare(OWNER,'txt',data);data[:]=b'changed content'
verify('forged output preview denied',svc.approve(OWNER,replace(t),True) is None and not (p/'outputs').exists())
with concurrent.futures.ThreadPoolExecutor(1) as pool:
 verify('wrong-thread output approval refused',pool.submit(lambda:denied(lambda:svc.approve(OWNER,t,True))).result())
verify('wrong-owner output approval refused',denied(lambda:svc.approve(OWNER+1,t,True)))
target=svc.approve(OWNER,t,True)
verify('exact frozen approved content and destination',target.parent==p/'outputs' and target.read_bytes()==b'approved payload')
verify('output replay refused',svc.approve(OWNER,t,True) is None and len(list((p/'outputs').iterdir()))==1)
# Current session/Dot changes revoke pending output and picker.
t=svc.prepare(OWNER,'txt',b'stale session')
pick=svc.begin_picker(OWNER,'workspace')
svc.session_changed(OWNER,'https://chatgpt.com/dots/synthetic?id=sample&remove=1#discard')
verify('session route normalized and grant denied',settings.current['url']=='https://chatgpt.com/dots/synthetic?id=sample' and not settings.current['micApproved'])
verify('session invalidates pending output and picker',svc.approve(OWNER,t,True) is None and svc.finish_picker(OWNER,pick,downloads) is False)
# Invalid picker path preserves current selection/settings, no file reads.
bad=folder();outside=folder();junction(bad/'alias',outside)
pick=svc.begin_picker(OWNER,'workspace')
verify('picker metadata junction rejected, settings unchanged',denied(lambda:svc.finish_picker(OWNER,pick,bad/'alias')) and settings.current['outputRoot']==str(p))
pick=svc.begin_picker(OWNER,'workspace')
verify('cancelled picker preserves selection',svc.finish_picker(OWNER,pick,None) is False and settings.current['outputRoot']==str(p))
# Existing child pinned; absent child inserted between preview and consent refuses.
t=svc.prepare(OWNER,'txt',b'pinned target')
verify('existing output directory pinned against rename',denied(lambda:(p/'outputs').rename(p/'old')))
verify('pinned original approved output',svc.approve(OWNER,t,True).read_bytes()==b'pinned target')
q=folder();pick=svc.begin_picker(OWNER,'workspace');assert svc.finish_picker(OWNER,pick,q)
t=svc.prepare(OWNER,'json',b'{"v":1}',kind=1);(q/'workflows').mkdir()
verify('absent workflow substitution refused',denied(lambda:svc.approve(OWNER,t,True)) and not list((q/'workflows').iterdir()))
t=svc.prepare(OWNER,'json',b'{"v":1}',kind=1)
verify('fresh pinned workflow approval succeeds',svc.approve(OWNER,t,True).read_bytes()==b'{"v":1}')
# Expiry releases handles; root replacement after selection caught by file ID.
t=svc.prepare(OWNER,'txt',b'expired');clock[0]+=121
verify('expired output cannot create',svc.approve(OWNER,t,True) is None and not (q/'outputs').exists())
pick=svc.begin_picker(OWNER,'workspace');clock[0]+=121
verify('expired picker cannot change root',svc.finish_picker(OWNER,pick,p) is False and settings.current['outputRoot']==str(q))
r=folder();pick=svc.begin_picker(OWNER,'workspace');assert svc.finish_picker(OWNER,pick,r)
old=r.with_name(r.name+'-old');r.rename(old);r.mkdir()
verify('same canonical selected root path substituted refuses prep',denied(lambda:svc.prepare(OWNER,'txt',b'no')) and not (r/'outputs').exists() and not (old/'outputs').exists())
svc.reset_default(OWNER)
verify('reset default changes only selected outputRoot',settings.current['outputRoot']=='' and settings.current['url'].endswith('?id=sample'))
t=svc.prepare(OWNER,'txt',b'default exact')
target=svc.approve(OWNER,t,True)
verify('default actual bound publication after explicit approval',target.parent==downloads/'Dotty'/'outputs' and target.read_bytes()==b'default exact')
t=svc.prepare(OWNER,'txt',b'closed')
svc.close(OWNER)
verify('close revokes and release prevents stale write',denied(lambda:svc.approve(OWNER,t,True)) and len(list(target.parent.iterdir()))==1)
print(f'PASS: {len(checks)} synthetic integrated trusted UI service checks; no picker invocation or real profile/settings')
