"""Synthetic one-process trusted-native UI service contract.

No actual UI, browser, profile, picker or system permission operation.
Raw OS handles never leave this private fixture. All filesystem roots supplied
by synthetic tests. Existing native C bound-output and Blood settings DLL
are reused unchanged; no duplicate implementation of their native policies.
"""
from pathlib import Path
import ctypes as C
from dataclasses import dataclass
from hashlib import sha256
import time,threading,datetime,secrets,json,base64,subprocess,copy
from contextlib import ExitStack

LIMIT=16*1024*1024
FORMATS=frozenset(('pdf','txt','csv','xlsx','pptx','png','jpg'))
def _wide(s):
    b=s.encode('utf-16le',errors='strict')
    return (C.c_uint16*(len(b)//2)).from_buffer_copy(b)
def _bytes(b):return (C.c_uint8*len(b)).from_buffer_copy(b)

class Settings:
    def __init__(self,dll,source):
        self._native=dll;self._source=Path(source)
        dll.settings_snapshot_valid.argtypes=[C.POINTER(C.c_uint8),C.c_size_t];dll.settings_snapshot_valid.restype=C.c_uint32
        dll.blood_thread_enter.argtypes=[];dll.blood_thread_leave.argtypes=[];dll.blood_last_trap_code.argtypes=[]
        self._current=self.next('initial')
    @property
    def current(self):return copy.deepcopy(self._current) # synthetic observer copy only
    def _install(self,state):self._current=copy.deepcopy(state)
    def next(self,op,**kwargs):
        # Pure fixed local JS policy invocation, no arbitrary code or tool calls.
        req={'op':op,**kwargs}
        if op!='initial':req['current']=self._current
        input=json.dumps(req,ensure_ascii=True,separators=(',',':')).encode()
        if len(input)>600000:raise ValueError('settings request')
        res=subprocess.run(['node',str(Path(__file__).with_name('settings-bridge.cjs')),str(self._source)],
            input=input,capture_output=True,creationflags=subprocess.CREATE_NO_WINDOW,timeout=10)
        if res.returncode:raise ValueError('settings rejected')
        if len(res.stdout)>550000:raise ValueError('settings response')
        obj=json.loads(res.stdout)
        wire=base64.b64decode(obj['frame'],validate=True);raw=base64.b64decode(obj['bytes'],validate=True)
        if not 0<len(raw)<=262144 or not 0<len(wire)<=90000:raise ValueError('settings size')
        b=_bytes(wire)
        self._native.blood_thread_enter()
        try:
            if self._native.settings_snapshot_valid(b,len(b))!=1 or self._native.blood_last_trap_code()!=0:
                raise ValueError('typed settings invalid')
        finally:self._native.blood_thread_leave()
        state=json.loads(raw)
        if len(state)!=51:raise ValueError('schema')
        return state

@dataclass(frozen=True)
class Selection:
    path:str
    identity:bytes
    default:bool
@dataclass(frozen=True)
class Preview:
    nonce:str
    generation:int
    directory:str
    folder:str
    filename:str
    length:int
    digest:str
@dataclass
class _Pending:
    preview:Preview
    selection:Selection
    data:bytes
    expiry:float
    stack:ExitStack
    anchor:int
    workspace:int
    workspace_id:bytes|None
    target:int
    target_id:bytes|None
@dataclass(frozen=True)
class _Picker:
    nonce:str
    generation:int
    owner:int
    thread:int
    purpose:str
    expiry:float

class Fs:
    """One thin private native binding; custom/default paths share protocol."""
    def __init__(self,dll):
        self.dll=dll;P16=C.POINTER(C.c_uint16);P8=C.POINTER(C.c_uint8)
        dll.dotty_os_open_base.argtypes=[P16,C.c_size_t];dll.dotty_os_open_base.restype=C.c_uint64
        dll.dotty_os_close_base.argtypes=[C.c_uint64];dll.dotty_os_close_base.restype=None
        dll.dotty_os_base_identity.argtypes=[C.c_uint64,P8,C.c_size_t];dll.dotty_os_base_identity.restype=C.c_uint32
        args=[C.c_uint64,P16,C.c_size_t,P8,C.c_size_t]
        for kind in ('default','output'):
            extra=[] if kind=='default' else [C.c_uint32]
            for action in ('probe','create'):
                f=getattr(dll,f'dotty_os_{kind}_{action}')
                f.argtypes=args+extra+[C.POINTER(C.c_uint64)]+([C.c_uint32] if action=='create' else [])
                f.restype=C.c_uint32
        dll.dotty_os_publish_bound.argtypes=args+[C.c_uint64,P8,C.c_size_t,C.c_uint32,P16,C.c_size_t,P8,C.c_size_t,C.c_uint32]
        dll.dotty_os_publish_bound.restype=C.c_uint32
    def open(self,path,stack):
        p=_wide(path);h=self.dll.dotty_os_open_base(p,len(p))
        if not h:raise ValueError('canonical root refused')
        stack.callback(self.dll.dotty_os_close_base,h);return h
    def identity(self,h):
        out=(C.c_uint8*24)()
        if self.dll.dotty_os_base_identity(h,out,24):raise ValueError('identity refused')
        return bytes(out)
    def child(self,base,path,identity,kind,stack,create=False):
        # kind=None means fixed default Dotty; otherwise 0 outputs or 1 workflows.
        p=_wide(path);i=_bytes(identity);out=C.c_uint64()
        if kind is None:method='default';args=(base,p,len(p),i,len(i),C.byref(out))
        else:method='output';args=(base,p,len(p),i,len(i),kind,C.byref(out))
        action='create' if create else 'probe'
        f=getattr(self.dll,f'dotty_os_{method}_{action}')
        code=f(*args,1) if create else f(*args)
        if bool(out.value)!=(code==0):raise RuntimeError('invalid native handle status')
        if code==1 and not create:return 0
        if code:raise ValueError(f'fixed child refused ({code})')
        stack.callback(self.dll.dotty_os_close_base,out.value);return out.value
    def bound_publish(self,workspace,path,identity,target,target_id,kind,name,data):
        p=_wide(path);i=_bytes(identity);tid=_bytes(target_id);n=_wide(name);b=_bytes(data)
        code=self.dll.dotty_os_publish_bound(workspace,p,len(p),i,len(i),target,tid,len(tid),kind,n,len(n),b,len(b),1)
        if code==9:raise RuntimeError('committed, destination uncertain; no automatic retry')
        if code:raise OSError(f'bound publication refused ({code})')
        return Path(path)/('workflows' if kind else 'outputs')/name

class LocalService:
    """Fixture methods are trusted local UI lifecycle, not callable IPC."""
    def __init__(self,fs,settings,known_downloads,owner,*,clock=time.monotonic):
        self.fs=fs;self.settings=settings;self.clock=clock
        self._owner=owner;self._thread=threading.get_ident()
        self._generation=1;self._pending=None;self._picker=None;self._closed=False
        self._downloads=str(known_downloads)
        self._selection=self._inspect_selection(self._downloads,True)
    def _thread_ok(self,owner):
        return not self._closed and owner==self._owner and threading.get_ident()==self._thread
    def _require_local(self,owner):
        if not self._thread_ok(owner):raise PermissionError('native UI owner/thread refused')
    def _inspect_selection(self,path,default):
        with ExitStack() as stack:
            h=self.fs.open(path,stack)
            return Selection(path,self.fs.identity(h),default)
    def _cancel_output(self):
        p=self._pending;self._pending=None
        if p:p.stack.close()
    def _expire(self):
        if self._pending and self.clock()>self._pending.expiry:self._cancel_output()
        if self._picker and self.clock()>self._picker.expiry:self._picker=None
    def _invalidate(self):
        # Any trusted settings/session revision revokes pending modal tickets.
        # No stale root/identity, output name, permission or reply context.
        self._cancel_output();self._picker=None;self._generation+=1
    def close(self,owner):
        self._require_local(owner);self._invalidate();self._closed=True
    def begin_picker(self,owner,purpose):
        self._require_local(owner);self._expire()
        if purpose!='workspace' or self._picker:raise PermissionError('picker purpose/modal')
        # Actual picker not loaded or invoked in this proof. Token bound to
        # exact thread/owner/generation and single explicit local action.
        ticket=_Picker(secrets.token_hex(16),self._generation,owner,self._thread,purpose,self.clock()+120)
        self._picker=ticket
        return ticket
    def finish_picker(self,owner,ticket,selected):
        self._require_local(owner);self._expire()
        if self._picker is not ticket or ticket.generation!=self._generation or ticket.thread!=self._thread:return False
        self._picker=None
        if selected is None:return False
        # Native picker result is only metadata; canonical identity selection
        # and validation before updating settings or invalidating previous root.
        selected=str(selected);candidate=self._inspect_selection(selected,False)
        next_state=self.settings.next('root',root=selected)
        self._invalidate();self._selection=candidate;self.settings._install(next_state)
        return True
    def reset_default(self,owner):
        self._require_local(owner)
        candidate=self._inspect_selection(self._downloads,True)
        next_state=self.settings.next('root',root='')
        self._invalidate();self._selection=candidate;self.settings._install(next_state)
    def form(self,owner,values):
        self._require_local(owner)
        next_state=self.settings.next('form',values=values)
        # Existing form policy prevents changing root/URL/brain or granting
        # microphone permission. Invalidate conservatively on any accepted edit.
        self._invalidate();self.settings._install(next_state)
    def session_changed(self,owner,url):
        self._require_local(owner)
        next_state=self.settings.next('session',url=url)
        self._invalidate();self.settings._install(next_state)
    def prepare(self,owner,ext,data,kind=0):
        self._require_local(owner);self._expire()
        if self._pending or self._picker:raise PermissionError('one pending output/modal')
        if kind not in (0,1) or not isinstance(data,(bytes,bytearray,memoryview)) or not 0<memoryview(data).nbytes<=LIMIT or (kind==0 and ext not in FORMATS) or (kind==1 and ext!='json'):
            raise ValueError('output request')
        frozen=bytes(data);selection=self._selection
        with ExitStack() as temporary:
            anchor=self.fs.open(selection.path,temporary)
            if self.fs.identity(anchor)!=selection.identity:raise ValueError('root changed')
            workspace=anchor;wid=selection.identity;path=selection.path
            if selection.default:
                workspace=self.fs.child(anchor,path,wid,None,temporary);path=str(Path(path)/'Dotty')
                wid=self.fs.identity(workspace) if workspace else None
            target=self.fs.child(workspace,path,wid,kind,temporary) if workspace else 0
            tid=self.fs.identity(target) if target else None
            date=datetime.datetime.now(datetime.timezone.utc).date().isoformat()
            name=f'Dotty-{date}-{secrets.token_hex(4)}.{ext}'
            preview=Preview(secrets.token_hex(16),self._generation,path,'workflows' if kind else 'outputs',name,len(frozen),sha256(frozen).hexdigest())
            self._pending=_Pending(preview,selection,frozen,self.clock()+120,temporary.pop_all(),anchor,workspace,wid,target,tid)
            return preview
    def approve(self,owner,preview,accepted):
        self._require_local(owner);self._expire()
        p=self._pending
        if self._picker is not None:return None # modal callbacks cannot overlap
        if p is None or p.preview is not preview:return None
        self._pending=None # consume before any operation; never retry implicitly
        with p.stack:
            if accepted is not True or preview.generation!=self._generation or p.selection!=self._selection:return None
            if len(p.data)!=preview.length or sha256(p.data).hexdigest()!=preview.digest:return None
            if self.fs.identity(p.anchor)!=p.selection.identity:return None
            check=self.fs.open(p.selection.path,p.stack)
            if self.fs.identity(check)!=p.selection.identity:return None
            # Resolve approved default workspace, using same pinned existing
            # child or strict create only if absent during preview.
            workspace=p.workspace;wid=p.workspace_id
            if p.selection.default:
                if workspace:
                    again=self.fs.child(p.anchor,p.selection.path,p.selection.identity,None,p.stack)
                    if not again or self.fs.identity(again)!=wid or self.fs.identity(workspace)!=wid:raise ValueError('default workspace changed')
                else:
                    workspace=self.fs.child(p.anchor,p.selection.path,p.selection.identity,None,p.stack,create=True)
                    wid=self.fs.identity(workspace)
            kind=int(preview.folder=='workflows');target=p.target;tid=p.target_id
            if target:
                again=self.fs.child(workspace,preview.directory,wid,kind,p.stack)
                if not again or self.fs.identity(again)!=tid or self.fs.identity(target)!=tid:raise ValueError('output directory changed')
            else:
                target=self.fs.child(workspace,preview.directory,wid,kind,p.stack,create=True)
                tid=self.fs.identity(target)
            return self.fs.bound_publish(workspace,preview.directory,wid,target,tid,kind,preview.filename,p.data)
