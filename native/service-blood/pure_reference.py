"""Independent pure reference model of the LocalService lifecycle.

Matches prior Python UI fixture semantics with explicit typed status, serial
and monotonic clock guards. No file, OS, profile, credentials or picker access.
"""
from dataclasses import dataclass
MAX=(1<<64)-1
ZERO_ID=(0,0,0)
ZERO_HASH=(0,0,0,0)
ZERO_TOKEN=(0,0,0,0,0)
ZERO_BIND=(ZERO_ID,0,ZERO_ID,0,ZERO_ID,0,0,ZERO_HASH,ZERO_HASH)
MAGIC=0x4453545356433031
@dataclass
class Model:
    magic:int=0;closed:int=0;owner:int=0;thread:int=0;generation:int=0;serial:int=0;now:int=0;mode:int=0
    root:tuple=ZERO_ID;picker:tuple=ZERO_TOKEN;output:tuple=ZERO_TOKEN;binding:tuple=ZERO_BIND
    def snapshot(self):
        return (self.magic,self.closed,self.owner,self.thread,self.generation,self.serial,self.now,self.mode,self.root,self.picker,self.output,self.binding)
    def cancel_output(self):self.output=ZERO_TOKEN;self.binding=ZERO_BIND
    def invalidate(self):
        self.cancel_output();self.picker=ZERO_TOKEN
        if self.generation==MAX:self.closed=1;return False
        self.generation+=1;return True
    @staticmethod
    def root_valid(mode,root):return mode in (0,1) and root!=ZERO_ID
    def valid_binding(self,b):
        root,wp,w,tp,t,kind,length,digest,manifest=b
        return (root==self.root and kind in (0,1) and 0<length<=16*1024*1024 and wp in (0,1) and tp in (0,1)
          and ((not wp and self.mode==1 and w==ZERO_ID and not tp) or (wp and w!=ZERO_ID and ((self.mode==0 and w==root) or (self.mode==1 and w!=root))))
          and ((not tp and t==ZERO_ID) or (tp and t!=ZERO_ID and t!=w and t!=root)))
    def tick(self,owner,thread,now):
        if self.magic!=MAGIC or self.closed or not owner or not thread or owner!=self.owner or thread!=self.thread or now<self.now:return False
        self.now=now
        if self.output[1] and now>self.output[4]:self.cancel_output()
        if self.picker[1] and now>self.picker[4]:self.picker=ZERO_TOKEN
        return True
    def issue(self,a,b):
        if not (a or b) or self.now>MAX-120000:return ZERO_TOKEN
        if self.serial==MAX:self.cancel_output();self.picker=ZERO_TOKEN;self.closed=1;return ZERO_TOKEN
        self.serial+=1;return self.generation,self.serial,a,b,self.now+120000
    def init(self,owner,thread,now,mode,root):
        if self.magic or not owner or not thread or not self.root_valid(mode,root):return 0
        self.magic=MAGIC;self.owner=owner;self.thread=thread;self.generation=1;self.serial=0
        self.now=now;self.mode=mode;self.root=root;self.closed=0;self.picker=self.output=ZERO_TOKEN;self.binding=ZERO_BIND
        return 1
    def call(self,op,owner,thread,now,*args):
        if op=='init':return self.init(owner,thread,now,*args)
        if not self.tick(owner,thread,now):return 0
        if op=='tick':return 1
        if op=='revise':return int(self.invalidate())
        if op=='close':self.invalidate();self.closed=1;return 1
        if op=='reset_root':
            mode,root=args
            if not self.root_valid(mode,root) or not self.invalidate():return 0
            self.mode=mode;self.root=root;return 1
        if op=='begin_picker':
            purpose,a,b=args
            if purpose!=0:return 0
            if self.picker[1]:return 2
            token=self.issue(a,b)
            if not token[1]:return 0
            self.picker=token;return 1
        if op=='finish_picker':
            token,accepted,root=args
            if accepted not in (0,1):return 0
            if not self.picker[1] or token[0]!=self.generation or token!=self.picker:return 2
            self.picker=ZERO_TOKEN
            if not accepted:return 3
            if not self.root_valid(0,root):return 4
            if not self.invalidate():return 0
            self.mode=0;self.root=root;return 1
        if op=='prepare':
            a,b,binding=args
            if not self.valid_binding(binding):return 0
            if self.output[1] or self.picker[1]:return 2
            token=self.issue(a,b)
            if not token[1]:return 0
            self.binding=binding;self.output=token;return 1
        if op=='approve':
            token,accepted,evidence=args
            if accepted not in (0,1):return 0
            if self.picker[1] or not self.output[1] or token[0]!=self.generation or token!=self.output:return 2
            matched=evidence==self.binding and self.valid_binding(evidence)
            self.cancel_output()
            if not accepted:return 3
            return 1 if matched else 4
        raise AssertionError(op)
