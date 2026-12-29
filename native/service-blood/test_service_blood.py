from native_state import *
class Harness:
    def __init__(self):self.native=State();self.model=Model();self.count=0
    def invoke(self,op,owner=11,thread=22,now=100,*args):
        ref=self.model.call(op,owner,thread,now,*args)
        got=native(self.native,op,owner,thread,now,*args)
        assert got==ref,(op,args,got,ref)
        assert self.native.snapshot()==self.model.snapshot(),(op,args,self.native.snapshot(),self.model.snapshot())
        self.count+=1
        return got
def evidence(m,wp=None,tp=0,kind=0,length=123):
    if wp is None:wp=1 if m.mode==0 else 0
    workspace=m.root if m.mode==0 else (7,8,9) if wp else ZERO_ID
    return (m.root,wp,workspace,tp,(10,11,12) if tp else ZERO_ID,kind,length,(1,2,3,4),(5,6,7,8))
h=Harness();r=(1,2,3)
assert h.invoke('init',11,22,100,1,r)==1
b=evidence(h.model)
assert h.invoke('prepare',11,22,100,1,2,b)==1
token=h.model.output
assert h.invoke('begin_picker',11,22,100,0,3,4)==1
pick=h.model.picker
assert h.invoke('approve',11,22,100,token,1,b)==2
assert h.invoke('finish_picker',11,22,100,pick,1,(4,5,6))==1
assert h.invoke('approve',11,22,100,token,1,b)==2
b=evidence(h.model,tp=1)
assert h.invoke('prepare',11,22,100,1,2,b[:4]+(h.model.root,)+b[5:])==0
b=evidence(h.model,tp=1);assert h.invoke('prepare',11,22,100,1,2,b)==1
token=h.model.output;wrong=token[:2]+(0,0)+token[4:]
assert h.invoke('approve',11,22,100,wrong,1,b)==2
bad=b[:-2]+((0,0,0,0),b[-1])
assert h.invoke('approve',11,22,100,token,1,bad)==4
assert h.invoke('approve',11,22,100,token,1,b)==2
assert h.invoke('prepare',11,22,100,1,2,b)==1
token2=h.model.output
assert token2[1]>token[1]
assert h.invoke('approve',11,22,100,token2,0,b)==3
assert h.invoke('prepare',11,22,100,1,2,b)==1
token=h.model.output
assert h.invoke('tick',11,22,120100)==1 and h.model.output[1]
assert h.invoke('tick',11,22,120101)==1 and not h.model.output[1]
assert h.invoke('approve',11,22,120101,token,1,b)==2
assert h.invoke('tick',11,22,1)==0
assert h.invoke('close',11,22,120101)==1
assert h.invoke('init',11,22,120101,1,r)==0
count=h.count
# Explicit overflow guards; privileged state corruption simulated only in test.
for field in ('serial','generation'):
    h=Harness();h.invoke('init',11,22,100,0,r)
    setattr(h.model,field,MAX);setattr(h.native,field,MAX)
    if field=='serial':assert h.invoke('prepare',11,22,100,1,2,evidence(h.model))==0
    else:assert h.invoke('revise',11,22,100)==0
    assert h.model.closed
    count+=h.count
h=Harness();h.invoke('init',11,22,MAX-100,0,r)
assert h.invoke('prepare',11,22,MAX-100,1,2,evidence(h.model))==0
count+=h.count
rng=random.Random(301726)
ops=list(ARGS)
for seed in range(120):
    h=Harness();h.invoke('init',11,22,100,seed%2,r)
    saved=[ZERO_TOKEN];bindings=[ZERO_BIND]
    for _ in range(180):
        m=h.model
        if m.closed:break
        op=rng.choice(ops[1:-1] if rng.random()<.98 else ops)
        owner=11 if rng.random()<.91 else rng.choice([0,99])
        thread=22 if rng.random()<.91 else rng.choice([0,99])
        now=m.now+rng.choice([0,0,1,100,120001]);now=min(now,MAX)
        if rng.random()<.04:now=max(0,m.now-1)
        b=evidence(m,wp=rng.choice([None,1,0]),tp=rng.randrange(2),kind=rng.randrange(3),length=rng.choice([0,1,10,16777216,16777217]))
        if rng.random()<.2:b=(rng.choice([ZERO_ID,r,(4,5,6)]),)+b[1:]
        t=rng.choice([m.output,m.picker,rng.choice(saved)])
        if op=='init' or op=='reset_root':args=(rng.randrange(3),rng.choice([r,ZERO_ID,(4,5,6)]))
        elif op=='prepare':args=(rng.randrange(4),rng.randrange(4),b);bindings.append(b)
        elif op=='begin_picker':args=(rng.randrange(2),rng.randrange(4),rng.randrange(4))
        elif op=='finish_picker':args=(t,rng.randrange(3),rng.choice([r,ZERO_ID,(7,8,9)]))
        elif op=='approve':args=(t,rng.randrange(3),m.binding if rng.random()<.6 else rng.choice(bindings))
        else:args=()
        h.invoke(op,owner,thread,now,*args)
        if h.model.output[1]:saved.append(h.model.output)
        if h.model.picker[1]:saved.append(h.model.picker)
    count+=h.count
print(f'PASS: {count} pure native Blood vs independent Python state/status transitions; C ABI sizes verified')
