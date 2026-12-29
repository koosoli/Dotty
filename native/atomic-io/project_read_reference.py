"""Read-only file capability. Trusted host selects one root and one canonical
relative source; never expose opaque handles or raw reader to renderer/MCP."""
from pathlib import Path
import ctypes as C
from dataclasses import dataclass
from hashlib import sha256
from trusted_host_reference import _utf16

CAP=262144
@dataclass(frozen=True)
class Snapshot:
    relative:str
    file_id:bytes
    raw:bytes
    digest:str
    @property
    def text(self):
        return self.raw.decode('utf-8',errors='strict') # preserves BOM

class ProjectRead:
    def __init__(self,dll,root):
        self._native=dll
        P16=C.POINTER(C.c_uint16);P8=C.POINTER(C.c_uint8)
        dll.dotty_os_project_open.argtypes=[P16,C.c_size_t];dll.dotty_os_project_open.restype=C.c_uint64
        dll.dotty_os_close_base.argtypes=[C.c_uint64];dll.dotty_os_close_base.restype=None
        dll.dotty_os_base_identity.argtypes=[C.c_uint64,P8,C.c_size_t];dll.dotty_os_base_identity.restype=C.c_uint32
        dll.dotty_os_project_read.argtypes=[C.c_uint64,P16,C.c_size_t,P8,C.c_size_t,P16,C.c_size_t,P8,C.c_size_t,C.POINTER(C.c_uint32),P8,C.c_size_t]
        dll.dotty_os_project_read.restype=C.c_uint32
        self._path=str(root)
        self._wide=_utf16(self._path)
        self._root=dll.dotty_os_project_open(self._wide,len(self._wide))
        if not self._root:raise ValueError('root refused')
        self._id=(C.c_uint8*24)()
        if dll.dotty_os_base_identity(self._root,self._id,24):
            self.close()
            raise ValueError('identity refused')
    def close(self):
        if self._root:
            self._native.dotty_os_close_base(self._root)
            self._root=0
    def __enter__(self):return self
    def __exit__(self,typ,value,tb):self.close()
    def read(self,relative):
        # Caller chooses via trusted file picker; no general model browsing.
        if not self._root:raise ValueError('closed')
        r=_utf16(relative);o=(C.c_uint8*CAP)();n=C.c_uint32();fid=(C.c_uint8*24)()
        code=self._native.dotty_os_project_read(self._root,self._wide,len(self._wide),self._id,24,r,len(r),o,CAP,C.byref(n),fid,24)
        if code:raise ValueError(f'file refused ({code})')
        raw=bytes(o[:n.value])
        return Snapshot(relative,bytes(fid),raw,sha256(raw).hexdigest())
    def verify_unchanged(self,old):
        # Preview/diagnostics guard only. No write permission and no guarantee
        # of unchanged state after this read. Atomic compare-and-swap is not
        # provided by this read API.
        current=self.read(old.relative)
        return current==old
