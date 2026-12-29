"""Differential on actual earlier LocalService reference with pure fake Fs.
No genuine picker, OS handles, settings, file writes or account access."""
from pathlib import Path
import sys,struct,hashlib,copy,json
from native_state import State,native,ZERO_ID
reference=Path(sys.argv[1]).resolve()
assert (reference/'service_contract.py').is_file()
sys.path.insert(0,str(reference))
from service_contract import LocalService

def idbytes(n):return struct.pack('<QQQ',1,n,n+100)
def idtuple(b):return struct.unpack('<QQQ',b) if b else ZERO_ID
def nonce(token):return struct.unpack('<QQ',bytes.fromhex(token))
def digest(b):return struct.unpack('<QQQQ',b)
class FakeFs:
    """Pure directory identity map and fake receipts; never filesystem access."""
    def __init__(self):
        self.directories={};self.handles={};self.outputs={};self.seq=0;self.next_handle=1
    def add(self,path):
        self.seq+=1;self.directories[str(path)]=idbytes(self.seq);return self.directories[str(path)]
    def open(self,path,stack):
        if path not in self.directories:raise ValueError('missing fake root')
        h=self.next_handle;self.next_handle+=1
        self.handles[h]=(path,self.directories[path])
        stack.callback(self.handles.pop,h);return h
    def identity(self,h):return self.handles[h][1]
    def child(self,base,path,identity,kind,stack,create=False):
        if self.handles[base]!=(path,identity) or self.directories.get(path)!=identity:raise ValueError('fake root changed')
        child=str(Path(path)/('Dotty' if kind is None else 'workflows' if kind else 'outputs'))
        if child in self.directories:
            if create:raise ValueError('fake collision')
        elif create:self.add(child)
        else:return 0
        return self.open(child,stack)
    def bound_publish(self,workspace,path,identity,target,target_id,kind,name,data):
        folder=str(Path(path)/('workflows' if kind else 'outputs'))
        if self.handles[workspace]!=(path,identity) or self.handles[target]!=(folder,target_id):raise ValueError('fake identity')
        dest=Path(folder)/name
        if str(dest) in self.outputs:raise OSError('fake collision')
        self.outputs[str(dest)]=data;return dest
class FakeSettings:
    def __init__(self):self.current={'outputRoot':'','url':'https://chatgpt.com/dots','micApproved':False}
    def next(self,op,**args):
        d=copy.deepcopy(self.current)
        if op=='root':d['outputRoot']=args['root']
        elif op=='session':d['url']=args['url'];d['micApproved']=False
        elif op=='form':pass # settings normalization independently tested
        else:raise AssertionError(op)
        return d
    def _install(self,state):self.current=copy.deepcopy(state)
fs=FakeFs();downloads=r'C:\synthetic-downloads';custom=r'C:\synthetic-custom';fs.add(downloads);fs.add(custom)
clock=[10.]
owner=7;ref=LocalService(fs,FakeSettings(),downloads,owner,clock=lambda:clock[0])
s=State();thread=ref._thread
count=0
def call(op,*args):
    global count
    result=native(s,op,owner,thread,int(clock[0]*1000),*args);count+=1;return result
def compare():
    assert s.generation==ref._generation
    assert bool(s.closed)==ref._closed
    assert bool(s.output.serial)==bool(ref._pending)
    assert bool(s.picker.serial)==bool(ref._picker)
    assert s.root.tuple()==idtuple(ref._selection.identity)
    assert s.mode==ref._selection.default
def prep(ext,data,kind=0):
    p=ref.prepare(owner,ext,data,kind);pending=ref._pending
    manifest=json.dumps([p.directory,p.folder,p.filename,p.generation],separators=(',',':')).encode()
    b=(idtuple(pending.selection.identity),int(bool(pending.workspace)),idtuple(pending.workspace_id),
       int(bool(pending.target)),idtuple(pending.target_id),kind,len(pending.data),
       digest(hashlib.sha256(pending.data).digest()),digest(hashlib.sha256(manifest).digest()))
    assert call('prepare',*nonce(p.nonce),b)==1
    token=s.output.tuple();compare();return p,token,b
def pick():
    p=ref.begin_picker(owner,'workspace');assert call('begin_picker',0,*nonce(p.nonce))==1
    token=s.picker.tuple();compare();return p,token
def finish(p,token,path):
    accepted=ref.finish_picker(owner,p,path)
    status=call('finish_picker',token,int(path is not None),idtuple(fs.directories.get(path)))
    assert accepted==(status==1);compare()
def approve(p,token,b,accepted):
    result=ref.approve(owner,p,accepted)
    status=call('approve',token,int(accepted),b)
    assert (result is not None)==(status==1);compare()
    return result,status
assert call('init',1,idtuple(fs.directories[downloads]))==1;compare()
# Missing default workspace, frozen bytes, modal block, root revision/replay.
p,t,b=prep('txt',b'denied');assert approve(p,t,b,False)[1]==3
p,t,b=prep('txt',b'old');k,kt=pick()
assert approve(p,t,b,True)[1]==2
finish(k,kt,custom)
assert approve(p,t,b,True)[1]==2
p,t,b=prep('txt',bytearray(b'approved'))
target,status=approve(p,t,b,True);assert status==1 and fs.outputs[str(target)]==b'approved'
assert approve(p,t,b,True)[1]==2
# Existing workspace/output pin, settings/session revisions, expire boundary.
p,t,b=prep('txt',b'form stale')
ref.form(owner,{'name':'synthetic'});assert call('revise')==1;compare()
assert approve(p,t,b,True)[1]==2
p,t,b=prep('txt',b'session stale')
k,kt=pick()
ref.session_changed(owner,'https://chatgpt.com/dots/synthetic');assert call('revise')==1;compare()
assert approve(p,t,b,True)[1]==2
assert not ref.finish_picker(owner,k,downloads)
assert call('finish_picker',kt,1,idtuple(fs.directories[downloads]))==2;compare()
p,t,b=prep('txt',b'expired');clock[0]+=121;ref._expire();assert call('tick')==1;compare()
assert approve(p,t,b,True)[1]==2
# Default reset and real logical approval, no actual filesystem.
ref.reset_default(owner);assert call('reset_root',1,idtuple(fs.directories[downloads]))==1;compare()
p,t,b=prep('json',b'{"v":1}',1);target,status=approve(p,t,b,True);assert status==1 and fs.outputs[str(target)]==b'{"v":1}'
k,kt=pick();finish(k,kt,None)
p,t,b=prep('txt',b'closing')
ref.close(owner);assert call('close')==1;compare()
assert not fs.handles
print(f'PASS: {count} direct Blood transitions against actual prior LocalService pure fake-Fs reference; no file/OS picker calls')
