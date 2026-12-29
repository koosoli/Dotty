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
        dll.dotty_os_publish.argtypes=[C.c_uint64,C.c_uint32,P16,C.c_size_t,P8,C.c_size_t,C.c_uint32];dll.dotty_os_publish.restype=C.c_uint32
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
            if t:self._native.dotty_os_close_base(t.handle)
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
            h=self._open(path)
            try:
                if self._identity(h)!=identity:raise ValueError('workspace changed')
                request=secrets.token_hex(16)
                date=datetime.datetime.now(datetime.timezone.utc).date().isoformat()
                name=f'Dotty-{date}-{secrets.token_hex(4)}.{ext}'
                folder='outputs' if kind==0 else 'workflows'
                preview=Preview(request,path,name,folder,len(frozen),sha256(frozen).hexdigest())
                self._tickets[request]=_Ticket(preview,h,identity,frozen,self._clock()+120)
                h=0
                return preview
            finally:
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
                name=_utf16(preview.filename)
                src=(C.c_uint8*len(t.data)).from_buffer_copy(t.data)
                code=self._native.dotty_os_publish(t.handle,int(preview.folder=='workflows'),name,len(name),src,len(src),1)
                if code:raise OSError(f'atomic publication failed ({code})')
                return Path(preview.directory)/preview.folder/preview.filename
            finally:self._native.dotty_os_close_base(t.handle)
