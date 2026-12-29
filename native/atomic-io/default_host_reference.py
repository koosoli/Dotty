"""Synthetic extension of atomic host proof for fixed default workspace.
Host-only methods; never bind to renderer, model or MCP commands.
"""
from pathlib import Path
import ctypes as C
from dataclasses import dataclass
from hashlib import sha256
import secrets,datetime
from trusted_host_reference import PrivateHost, Preview, LIMIT, FORMATS, _utf16

@dataclass(frozen=True)
class _DefaultTicket:
    preview:Preview
    parent:int
    parent_id:bytes
    parent_path:str
    child:int
    child_id:bytes|None
    target:int
    target_id:bytes|None
    data:bytes
    expiry:float

class DefaultHost(PrivateHost):
    def __init__(self,dll,**kwargs):
        super().__init__(dll,**kwargs)
        self._default_selected=None
        self._default_tickets={}
        P16=C.POINTER(C.c_uint16);P8=C.POINTER(C.c_uint8)
        args=[C.c_uint64,P16,C.c_size_t,P8,C.c_size_t,C.POINTER(C.c_uint64)]
        dll.dotty_os_default_probe.argtypes=args;dll.dotty_os_default_probe.restype=C.c_uint32
        dll.dotty_os_default_create.argtypes=args+[C.c_uint32];dll.dotty_os_default_create.restype=C.c_uint32
    def _child(self,parent,path,identity,create=False,consent=0):
        p=_utf16(path); i=(C.c_uint8*len(identity)).from_buffer_copy(identity); out=C.c_uint64()
        args=(parent,p,len(p),i,len(i),C.byref(out))
        code=self._native.dotty_os_default_create(*args,consent) if create else self._native.dotty_os_default_probe(*args)
        if code==0 and not out.value:raise RuntimeError('invalid native handle')
        if code!=0 and out.value:raise RuntimeError('unexpected native handle')
        return code,out.value
    def _release(self,t):
        if t.target:self._native.dotty_os_close_base(t.target)
        if t.child:self._native.dotty_os_close_base(t.child)
        self._native.dotty_os_close_base(t.parent)
    def cancel(self,request):
        with self._lock:
            t=self._default_tickets.pop(request,None)
            if t:self._release(t)
            super().cancel(request)
    def close(self):
        with self._lock:
            for request in list(self._default_tickets):self.cancel(request)
            self._default_selected=None
            super().close()
    def select(self,path):
        with self._lock:
            super().select(path)
            for request in list(self._default_tickets):self.cancel(request)
            self._default_selected=None
    def select_default(self,downloads):
        # Trusted host gets this path from OS known-folder API, not user content.
        with self._lock:
            path=str(downloads);h=self._open(path)
            try: chosen=(path,self._identity(h))
            finally:self._native.dotty_os_close_base(h)
            self.close()
            self._default_selected=chosen
    def prepare_default(self,ext,source,kind=0):
        if kind not in (0,1) or not isinstance(source,(bytes,bytearray,memoryview)) or (kind==0 and ext not in FORMATS) or (kind==1 and ext!='json'):
            raise ValueError('export type')
        if not 0<memoryview(source).nbytes<=LIMIT:raise ValueError('size')
        frozen=bytes(source)
        with self._lock:
            if self._default_selected is None:raise ValueError('workspace')
            path,parent_id=self._default_selected
            parent=self._open(path);child=target=0
            try:
                if self._identity(parent)!=parent_id:raise ValueError('workspace changed')
                code,child=self._child(parent,path,parent_id)
                if code not in (0,1):raise ValueError('unsafe default directory')
                child_id=self._identity(child) if child else None
                if child:
                    code,target=self._output_child(child,str(Path(path)/'Dotty'),child_id,kind)
                    if code not in (0,1):raise ValueError('unsafe output directory')
                target_id=self._identity(target) if target else None
                request=secrets.token_hex(16)
                date=datetime.datetime.now(datetime.timezone.utc).date().isoformat()
                name=f'Dotty-{date}-{secrets.token_hex(4)}.{ext}'
                folder='outputs' if kind==0 else 'workflows'
                preview=Preview(request,str(Path(path)/'Dotty'),name,folder,len(frozen),sha256(frozen).hexdigest())
                self._default_tickets[request]=_DefaultTicket(preview,parent,parent_id,path,child,child_id,target,target_id,frozen,self._clock()+120)
                parent=child=target=0
                return preview
            finally:
                if target:self._native.dotty_os_close_base(target)
                if child:self._native.dotty_os_close_base(child)
                if parent:self._native.dotty_os_close_base(parent)
    def dialog_result_default(self,preview,accepted):
        with self._lock:
            t=self._default_tickets.get(preview.request)
            if t is None or t.preview is not preview:return None
            self._default_tickets.pop(preview.request)
            created=0
            try:
                if accepted is not True or self._clock()>t.expiry:return None
                if self._default_selected!=(t.parent_path,t.parent_id) or self._identity(t.parent)!=t.parent_id:return None
                check=self._open(t.parent_path)
                try:
                    if self._identity(check)!=t.parent_id:return None
                finally:self._native.dotty_os_close_base(check)
                if sha256(t.data).hexdigest()!=preview.digest or len(t.data)!=preview.length:return None
                if t.child:
                    # Re-probe the child path and verify it resolves to the same
                    # pinned exact directory identity; never replace the handle.
                    code,again=self._child(t.parent,t.parent_path,t.parent_id)
                    if code:raise OSError('default workspace changed')
                    try:
                        if self._identity(again)!=t.child_id or self._identity(t.child)!=t.child_id:raise OSError('default workspace identity changed')
                    finally:self._native.dotty_os_close_base(again)
                    child=t.child
                else:
                    # Missing at preview, so exclusively create now. If another
                    # actor creates any Dotty entry meanwhile, refuse and require
                    # fresh preview/approval. No OPEN_IF fallback.
                    code,created=self._child(t.parent,t.parent_path,t.parent_id,create=True,consent=1)
                    if code:raise OSError(f'default workspace creation refused ({code})')
                    child=created
                    self._identity(child)
                return self._output_commit(child,preview.directory,self._identity(child),t.target,t.target_id,preview,t.data)
            finally:
                if created:self._native.dotty_os_close_base(created)
                self._release(t)
