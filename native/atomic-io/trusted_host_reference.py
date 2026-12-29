"""Synthetic reference for the privileged host lifecycle, not shipping IPC.

The native UI owns this object. No renderer or MCP receives its instance, raw
handle, callback or approval token. Actual app must use equivalent host-only
language/visibility plus its trusted native dialog.
"""
from pathlib import Path
import ctypes as C
from dataclasses import dataclass
from hashlib import sha256
from threading import RLock
import secrets,time,datetime

LIMIT=16*1024*1024
FORMATS=frozenset(('pdf','txt','csv','xlsx','pptx','png','jpg'))
def _utf16(s):
    b=s.encode('utf-16le',errors='strict')
    return (C.c_uint16*(len(b)//2)).from_buffer_copy(b)
@dataclass(frozen=True)
class Preview:
    request:str
    directory:str
    filename:str
    folder:str
    length:int
    digest:str
@dataclass(frozen=True)
class _Ticket:
    preview:Preview
    handle:int
    identity:bytes
    target:int
    target_id:bytes|None
    data:bytes
    expiry:float

class PrivateHost:
    def __init__(self,dll,*,clock=time.monotonic):
        self._native=dll
        self._clock=clock
        self._lock=RLock()
        self._tickets={}
        self._selected=None
        P16=C.POINTER(C.c_uint16);P8=C.POINTER(C.c_uint8)
        dll.dotty_os_open_base.argtypes=[P16,C.c_size_t];dll.dotty_os_open_base.restype=C.c_uint64
        dll.dotty_os_close_base.argtypes=[C.c_uint64];dll.dotty_os_close_base.restype=None
        dll.dotty_os_base_identity.argtypes=[C.c_uint64,P8,C.c_size_t];dll.dotty_os_base_identity.restype=C.c_uint32
        args=[C.c_uint64,P16,C.c_size_t,P8,C.c_size_t,C.c_uint32,C.POINTER(C.c_uint64)]
        dll.dotty_os_output_probe.argtypes=args;dll.dotty_os_output_probe.restype=C.c_uint32
        dll.dotty_os_output_create.argtypes=args+[C.c_uint32];dll.dotty_os_output_create.restype=C.c_uint32
        dll.dotty_os_publish_bound.argtypes=[C.c_uint64,P16,C.c_size_t,P8,C.c_size_t,C.c_uint64,P8,C.c_size_t,C.c_uint32,P16,C.c_size_t,P8,C.c_size_t,C.c_uint32]
        dll.dotty_os_publish_bound.restype=C.c_uint32
    def _output_child(self,base,path,identity,kind,create=False,consent=0):
        p=_utf16(path); i=(C.c_uint8*len(identity)).from_buffer_copy(identity);out=C.c_uint64()
        args=(base,p,len(p),i,len(i),kind,C.byref(out))
        code=self._native.dotty_os_output_create(*args,consent) if create else self._native.dotty_os_output_probe(*args)
        if bool(out.value)!=(code==0):raise RuntimeError('invalid native handle')
        return code,out.value
    def _output_commit(self,base,path,identity,target,target_id,preview,data):
        kind=int(preview.folder=='workflows');created=0
        try:
            if target:
                code,again=self._output_child(base,path,identity,kind)
                if code:raise OSError('output target changed')
                try:
                    if self._identity(again)!=target_id or self._identity(target)!=target_id:raise OSError('output target identity changed')
                finally:self._native.dotty_os_close_base(again)
            else:
                code,created=self._output_child(base,path,identity,kind,create=True,consent=1)
                if code:raise OSError(f'output target creation refused ({code})')
                target=created;target_id=self._identity(created)
            p=_utf16(path);i=(C.c_uint8*24).from_buffer_copy(identity);tid=(C.c_uint8*24).from_buffer_copy(target_id)
            name=_utf16(preview.filename);src=(C.c_uint8*len(data)).from_buffer_copy(data)
            code=self._native.dotty_os_publish_bound(base,p,len(p),i,24,target,tid,24,kind,name,len(name),src,len(src),1)
            if code==9:raise OSError('publication committed, destination uncertain; do not retry')
            if code:raise OSError(f'bound atomic publication failed ({code})')
            return Path(preview.directory)/preview.folder/preview.filename
        finally:
            if created:self._native.dotty_os_close_base(created)
    def _release_ticket(self,t):
        if t.target:self._native.dotty_os_close_base(t.target)
        self._native.dotty_os_close_base(t.handle)
    def _open(self,path):
        a=_utf16(path)
        h=self._native.dotty_os_open_base(a,len(a))
        if not h: raise ValueError('directory refused')
        return h
    def _identity(self,h):
        out=(C.c_uint8*24)()
        if self._native.dotty_os_base_identity(h,out,24):raise ValueError('directory identity refused')
        return bytes(out)
    def cancel(self,request):
        with self._lock:
            t=self._tickets.pop(request,None)
            if t:self._release_ticket(t)
    def close(self):
        with self._lock:
            for request in list(self._tickets):self.cancel(request)
            self._selected=None
    def select(self,path):
        # Called only by trusted OS picker; path must already be canonical.
        with self._lock:
            h=self._open(str(path))
            try: chosen=(str(path),self._identity(h))
            finally:self._native.dotty_os_close_base(h)
            for request in list(self._tickets):self.cancel(request)
            self._selected=chosen
    def prepare(self,ext,source,kind=0):
        # freeze bytes before showing user preview; same format/bytes constraints
        # as store; recipes already validated/canonicalized in trusted host.
        if kind not in (0,1) or not isinstance(source,(bytes,bytearray,memoryview)) or (kind==0 and ext not in FORMATS) or (kind==1 and ext!='json'):
            raise ValueError('export type')
        if not 0<memoryview(source).nbytes<=LIMIT:raise ValueError('size')
        frozen=bytes(source)
        with self._lock:
            if self._selected is None:raise ValueError('workspace')
            path,identity=self._selected
            h=self._open(path);target=0
            try:
                if self._identity(h)!=identity:raise ValueError('workspace changed')
                code,target=self._output_child(h,path,identity,kind)
                if code not in (0,1):raise ValueError('unsafe output directory')
                target_id=self._identity(target) if target else None
                request=secrets.token_hex(16)
                date=datetime.datetime.now(datetime.timezone.utc).date().isoformat()
                name=f'Dotty-{date}-{secrets.token_hex(4)}.{ext}'
                folder='outputs' if kind==0 else 'workflows'
                preview=Preview(request,path,name,folder,len(frozen),sha256(frozen).hexdigest())
                self._tickets[request]=_Ticket(preview,h,identity,target,target_id,frozen,self._clock()+120)
                h=target=0
                return preview
            finally:
                if target:self._native.dotty_os_close_base(target)
                if h:self._native.dotty_os_close_base(h)
    def dialog_result(self,preview,accepted):
        # Native protected dialog callback ONLY; consume atomically *before*
        # publication, so replay/concurrent callbacks never repeat the write.
        # The exact immutable preview object is closure-bound, not received via
        # arbitrary JSON. Native UI Cancel/default button is false.
        with self._lock:
            t=self._tickets.get(preview.request)
            if t is None or t.preview is not preview:return None
            self._tickets.pop(preview.request)
            try:
                if accepted is not True or self._clock()>t.expiry:return None
                if self._selected!=(preview.directory,t.identity) or self._identity(t.handle)!=t.identity:return None
                check=self._open(preview.directory)
                try:
                    if self._identity(check)!=t.identity:return None
                finally:self._native.dotty_os_close_base(check)
                if sha256(t.data).hexdigest()!=preview.digest or len(t.data)!=preview.length:return None
                return self._output_commit(t.handle,preview.directory,t.identity,t.target,t.target_id,preview,t.data)
            finally:self._release_ticket(t)
