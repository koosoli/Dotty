import json, random, pathlib, subprocess
P=pathlib.Path(__file__).parent
exe=P/'dottydiag-fixture.exe'
t='a'*64
def m(method,params=None,id=1,notify=False):
    x={'jsonrpc':'2.0','method':method}
    if not notify:x['id']=id
    if params is not None:x['params']=params
    return json.dumps(x,separators=(',',':'),ensure_ascii=True).encode()
def run(records):
    p=subprocess.run([str(exe)],input=b'\n'.join(records)+b'\n',stdout=subprocess.PIPE,stderr=subprocess.PIPE,timeout=10,creationflags=subprocess.CREATE_NO_WINDOW,cwd=P)
    assert p.returncode==0,(p.returncode,p.stderr[:100])
    assert not p.stderr
    assert t.encode() not in p.stdout
    return [json.loads(x) for x in p.stdout.splitlines()]
init=m('initialize',{'_meta':{'dottyToken':t},'protocolVersion':'2025-06-18','clientInfo':{'name':'synthetic','version':'1'}},id=10)
ready=m('notifications/initialized',notify=True)
res=run([m('tools/list',id=1),ready,m('ping',id=2),m('initialize',{'_meta':{'dottyToken':'b'*64}},id=3),init,m('tools/list',id=4),ready,m('tools/list',id=5),m('tools/call',{'name':'dotty_fixture','arguments':{}},id=6),m('tools/call',{'name':'dotty_info'},id=7),m('tools/call',{'name':'dotty_tests'},id=8),m('tools/call',{'name':'dotty_info','arguments':{'file':'C:\\synthetic-private'}},id=9),m('shell',id=11),m('ping',id='string-\"id')])
by={x['id']:x for x in res}
for i in [1,2,3,4]: assert by[i]['error']['code']==-32001
assert by[10]['result']['protocolVersion']=='2025-06-18'
assert [x['name'] for x in by[5]['result']['tools']]==['dotty_info','dotty_fixture']
assert json.loads(by[6]['result']['content'][0]['text'])=={'parts':5,'eligible':True}
assert json.loads(by[7]['result']['content'][0]['text'])=={'version':'0.0.0-fixture','platform':'win32','nanoVerified':False,'liveState':'unavailable'}
assert by[8]['error']['code']==-32602 and by[9]['error']['code']==-32602
assert by[11]['error']['code']==-32601 and by['string-"id']['result']=={}
assert 'synthetic-private' not in json.dumps(res)
invalid=[b'{"jsonrpc":"2.0","method":"ping","id":1,"id":2}',b'{"jsonrpc":"2.0","method":"ping","id":1,"\\u0069d":2}',b'{a}',b'{"a":[1,]}',b'{"a":1e}',b'{"a":01}',b'{"a":"\\q"}',b'{"a":"\x00"}',b'{"a":"\xff"}',b'{"a":'+b'['*17+b'0'+b']'*17+b'}',b'{"a":['+b'0,'*128+b'0]}']
assert all(x['error']['code']==-32600 and x['id'] is None for x in run(invalid))
# Oversized line discarded, next request unaffected. Exact line boundary allows trailing spaces.
ping=m('ping',id=22)
res=run([init,ready,ping+b' '*(8192-len(ping)),ping+b' '*(8193-len(ping)),m('ping',id=23)])
assert [x['id'] for x in res]==[10,22,23]
r=random.Random(789)
records=[init,ready]
exp=[]
for i in range(1200):
    reqid=i+100
    method=r.choice(['ping','tools/list','tools/call','unknown'])
    name=r.choice(['dotty_info','dotty_fixture','dotty_tests','shell'])
    args=r.choice([{},None,[],{'path':'secret-synthetic-path'},42])
    p={'name':name,'arguments':args}
    records.append(m(method,p,id=reqid))
    exp.append((reqid,method,name,args))
out=run(records)[1:]
assert len(out)==len(exp)
for actual,(id,method,name,args) in zip(out,exp):
    assert actual['id']==id
    if method=='ping':assert actual['result']=={}
    elif method=='tools/list':assert len(actual['result']['tools'])==2
    elif method=='unknown':assert actual['error']['code']==-32601
    elif args!={} or name not in ['dotty_info','dotty_fixture']:assert actual['error']['code']==-32602
    else: assert len(actual['result']['content'])==1
assert run([m('ping',id=99)])==[{'jsonrpc':'2.0','id':99,'error':{'code':-32001,'message':'Unauthorized'}}]
print('PASS: handshake, redaction, 11 malformed, exact 8192/8193 framing, 1200 dispatch cases, per-process auth reset')
