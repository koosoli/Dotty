"""Actual native Blood C ABI differential state tests; pure/no filesystem APIs."""
import ctypes as C,random
from pathlib import Path
from pure_reference import Model,ZERO_TOKEN,ZERO_BIND,ZERO_ID,MAX
ROOT=Path(__file__).resolve().parent
dll=C.WinDLL(str(ROOT/'serviceprobe.dll'))
U=C.c_uint64
class Id(C.Structure):
    _fields_=[(k,U) for k in ('a','b','c')]
    def tuple(self):return self.a,self.b,self.c
class Hash(C.Structure):
    _fields_=[(k,U) for k in ('a','b','c','d')]
    def tuple(self):return self.a,self.b,self.c,self.d
class Token(C.Structure):
    _fields_=[(k,U) for k in ('generation','serial','nonce_a','nonce_b','expiry')]
    def tuple(self):return tuple(getattr(self,k) for k,_ in self._fields_)
class Binding(C.Structure):
    _fields_=[('root',Id),('workspace_present',U),('workspace',Id),('target_present',U),('target',Id),('kind',U),('length',U),('bytes_hash',Hash),('manifest_hash',Hash)]
    def tuple(self):
        return self.root.tuple(),self.workspace_present,self.workspace.tuple(),self.target_present,self.target.tuple(),self.kind,self.length,self.bytes_hash.tuple(),self.manifest_hash.tuple()
class State(C.Structure):
    _fields_=[(k,U) for k in ('magic','closed','owner','thread_id','generation','serial','now','mode')]+[('root',Id),('picker',Token),('output',Token),('binding',Binding)]
    def snapshot(self):
        return tuple(getattr(self,k) for k,_ in self._fields_[:8])+(self.root.tuple(),self.picker.tuple(),self.output.tuple(),self.binding.tuple())
assert C.sizeof(Id)==24 and C.sizeof(Hash)==32 and C.sizeof(Token)==40 and C.sizeof(Binding)==168 and C.sizeof(State)==336
P=C.POINTER
ARGS={'init':[U,P(Id)],'tick':[],'begin_picker':[U,U,U],'finish_picker':[P(Token),U,P(Id)],'prepare':[U,U,P(Binding)],'approve':[P(Token),U,P(Binding)],'revise':[],'reset_root':[U,P(Id)],'close':[]}
FN={}
for op,types in ARGS.items():
    f=getattr(dll,'dotty_service_'+op);f.argtypes=[P(State),U,U,U]+types;f.restype=C.c_uint32;FN[op]=f
dll.blood_thread_enter.argtypes=[];dll.blood_thread_leave.argtypes=[];dll.blood_last_trap_code.argtypes=[]
def bind(b):
    r,wp,w,tp,t,k,n,d,m=b
    return Binding(Id(*r),wp,Id(*w),tp,Id(*t),k,n,Hash(*d),Hash(*m))
def native(state,op,owner,thread,now,*args):
    if op in ('init','reset_root'):mode,root=args;args=(mode,C.byref(Id(*root)))
    elif op=='finish_picker':token,yes,root=args;args=(C.byref(Token(*token)),yes,C.byref(Id(*root)))
    elif op=='prepare':a,b,evidence=args;args=(a,b,C.byref(bind(evidence)))
    elif op=='approve':token,yes,evidence=args;args=(C.byref(Token(*token)),yes,C.byref(bind(evidence)))
    dll.blood_thread_enter()
    try:
        result=FN[op](C.byref(state),owner,thread,now,*args)
        assert dll.blood_last_trap_code()==0,(op,'native trap')
        return result
    finally:dll.blood_thread_leave()
