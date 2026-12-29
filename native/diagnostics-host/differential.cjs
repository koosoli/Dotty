'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const cp=require('node:child_process'),{EventEmitter}=require('node:events');
const {StringDecoder}=require('node:string_decoder');
const realSpawn=cp.spawn;
const root=__dirname,exe=path.join(root,'dottydiag-host-fixture.exe');
let child=null, launches=0, killed=0;
cp.spawn=(program,args,opts)=>{
 assert.strictEqual(program,process.execPath);
 assert.deepStrictEqual(args.slice(2),['app/tests/dot-bridge.test.cjs','app/tests/project-check.test.cjs','app/tests/protocol.test.cjs']);
 assert.strictEqual(args[0],'--test');assert.equal(opts.shell,false);assert.equal(opts.windowsHide,true);assert.equal(opts.timeout,15000);
 assert.deepStrictEqual(Object.keys(opts.env).sort(),['SystemRoot','TEMP','TMP']);
 assert.equal(child,null); launches++;
 const event=new EventEmitter();
 event.kill=()=>{event.cancelled=true;killed++;return true};
 child=event;return event;
};
const {server}=require('./reference/tools/diagnostics.cjs');
cp.spawn=realSpawn;
const secret=require('node:crypto').randomBytes(32),token=secret.toString('hex'),marker=Buffer.from('\x01FIXTURE_COMPLETE');
const init=Buffer.from(JSON.stringify({jsonrpc:'2.0',id:10,method:'initialize',params:{_meta:{dottyToken:token},clientInfo:{name:'synthetic',version:'1'}}}));
const ready=Buffer.from('{"jsonrpc":"2.0","method":"notifications/initialized"}');
const msg=(method,id,params)=>Buffer.from(JSON.stringify({jsonrpc:'2.0',id,method,params}));
const raw=(s)=>Buffer.from(s);
const startup=[init,ready];
const complete=()=>{if(child){const c=child;child=null;c.emit('close',c.cancelled?null:0)}};
async function reference(records,allow=false){
 assert.equal(child,null);
 const api=server(token,allow),out=[],pending=[];
 const oldNow=Date.now;Date.now=()=>0;
 const flush=()=>new Promise(r=>setImmediate(r));
 try{
  let decoder=new StringDecoder('utf8'),line='',oversize=false;
  async function receive(s){try{const result=await api.dispatch(JSON.parse(s));if(result)out.push(JSON.parse(JSON.stringify(result)));}catch{out.push({jsonrpc:'2.0',id:null,error:{code:-32600,message:'Invalid request'}})}}
  const input=Buffer.concat(records.flatMap(x=>[x,Buffer.from('\n')]));
  // Fragment every input at arbitrary byte boundaries, same as Node's stream decoder.
  for(let i=0;i<input.length;){
   const n=Math.min(input.length-i,1+(i*29+11)%29), data=decoder.write(input.subarray(i,i+n));i+=n;
   for(const c of data){
    if(c==='\n'){
     if(!oversize&&line.trim()){
      if(line==='\x01FIXTURE_COMPLETE'){complete();await flush()}
      else {pending.push(receive(line));await flush()}
     }
     line='';oversize=false;
    }else if(line.length>=8192)oversize=true;
    else if(!oversize)line+=c;
   }
  }
  api.stop();complete();await Promise.all(pending);return out;
 }finally{Date.now=oldNow}
}
function frame(type,payload=Buffer.alloc(0)){
 const header=Buffer.alloc(12);header.write('DTH3');header[4]=type;header.writeUInt32LE(payload.length,8);
 return Buffer.concat([header,payload]);
}
function boot(rawSecret,allow,pack=Buffer.from('tampered-fixture')){
 return frame(0,Buffer.concat([rawSecret,Buffer.from([Number(allow)]),pack]));
}
function nativeFrames(frames,expectToken=token){
 const input=Buffer.concat(frames);
 const p=cp.spawnSync(exe,[],{cwd:root,input,windowsHide:true,maxBuffer:16*1024*1024,timeout:15000});
 assert(!p.error,p.error?.message);assert.equal(p.status,0);assert.equal(p.stderr.length,0);
 assert(!p.stdout.includes(expectToken));
 return p.stdout.toString('utf8').trim().split('\n').filter(Boolean).map(line=>{
 const x=JSON.parse(line), id=x.id;
 assert.equal(line,JSON.stringify(x),'exact JSON.stringify wire');
 if(typeof id==='number'||id===null){
  const prefix='{"jsonrpc":"2.0","id":'+JSON.stringify(id)+',';
  assert(line.startsWith(prefix),'numeric wire differs: '+line.slice(0,100)+' expected '+prefix);
 }
 return x;
 });
}
function native(records,allow){
 return nativeFrames([boot(secret,allow),...records.map(x=>x.equals(marker)?frame(4,Buffer.from([3])):frame(1,x))]);
}
async function diff(records,allow,label){
 const expected=await reference(records,allow), actual=native(records,allow);
 assert.equal(actual.length,expected.length,label+' length');
 for(let i=0;i<actual.length;i++)assert.deepStrictEqual(actual[i],expected[i],label+' response '+i);
 return actual.length;
}
async function main(){
 let cases=0;
 cases+=await diff([
  msg('tools/list',1),ready,msg('ping',2),msg('initialize',3,{_meta:{dottyToken:'b'.repeat(64)}}),
  raw('{"jsonrpc":"2.0","id":10,"method":"initial\\u0069ze","params":{"_meta":{"dottyToken":"'+[...token].map(c=>'\\u'+c.charCodeAt(0).toString(16).padStart(4,'0')).join('')+'"}}}'),
  msg('tools/list',4),ready,msg('tools/list',5),msg('tools/call',6,{name:'dotty_fixture',arguments:{}}),msg('tools/call',7,{name:'dotty_info'}),msg('tools/call',8,{name:'dotty_tests'}),msg('tools/call',9,{name:'dotty_info',arguments:{file:'synthetic-secret-path'}}),msg('shell',11),
  raw('{"jsonrpc":"2.0","id":1,"id":"second","method":"ping"}'),
  raw('{"jsonrpc":"2.0","id":1,"\\u0069d":"💙","method":"ping"}'),
  raw('{"jsonrpc":"2.0","method":"ping","id":"\\ud800"}'),
  raw('{"jsonrpc":"2.0","method":"ping","id":"\\udfff"}'),
  msg('ping','\b\t\n\f\r\0\u0001\u007f\u2028\u2029é💙\ud800'),

  raw('{"jso\\u006erpc":"2.0","id":"𐀀","method":"p\\u0069ng"}'),
  raw('{"jsonrpc":"2.0","method":"ping","id":-0}'),
  raw('{"jsonrpc":"2.0","method":"ping","id":1e309}'),
  raw('{"jsonrpc":"2.0","method":"ping","id":-1e309}'),
  raw('{"jsonrpc":"2.0","method":"ping","id":1e-9999}'),
  raw('{"jsonrpc":"2.0","method":"ping","id":9007199254740993}'),
  raw('{"jsonrpc":"2.0","method":"ping","id":1.00000000000000011102230246251565404236316680908203125}'),
  raw('{"jsonrpc":"2.0","method":"ping","id":5e-324}'),
  Buffer.concat([raw('{"jsonrpc":"2.0","method":"ping","id":"'),Buffer.from([0xf0,0x9f,0x61,0xe2,0x82,0xed,0xa0,0x80,0xff]),raw('"}')]),
  raw('{"jsonrpc":"2.0","id":1,"method":"unknown","method":"ping"}'),
  raw('{"a":[1,]}'),raw('{"a":1e}'),raw('{"a":01}'),raw('{"a":"\\q"}'),raw('{"a":"\u0000"}'),raw('\uFEFF'),raw('\uFEFF{"jsonrpc":"2.0"}'),raw('['+'['.repeat(4094)+']'.repeat(4095)),raw('{"a":['+'0,'.repeat(2000)+'0]}')
 ],false,'Unicode grammar and auth');
 const ping='{"jsonrpc":"2.0","method":"ping","id":22}';
 let r=[...startup,raw(ping+' '.repeat(8192-ping.length)),raw(ping+' '.repeat(8193-ping.length)),raw('{"jsonrpc":"2.0","method":"ping","id":"'+('€'.repeat(8150))+'"}'),msg('ping',23)];
 r.push(raw(' '.repeat(8191)+'💙'),raw(' '.repeat(8192)+'💙'),raw('{"jsonrpc":"2.0","method":"ping","id":"'+'x'.repeat(8000)+'"}'));
 r.push(raw('{"jsonrpc":"2.0","method":"ping","id":1'+'0'.repeat(8000)+'e-8000}'),raw('{"jsonrpc":"2.0","method":"ping","id":1e'+'9'.repeat(8000)+'}'));
 cases+=await diff(r,false,'line length and UTF16');
 cases+=await diff([
  ...startup,msg('tools/list',20),msg('tools/call','💙',{name:'dotty_tests'}),msg('tools/call',21,{name:'dotty_tests'}),msg('notifications/cancelled',undefined,{requestId:'other'}),msg('ping',22),marker,
  msg('tools/call','\ud800',{name:'dotty_tests'}),raw('{"jsonrpc":"2.0","method":"notifications/cancelled","params":{"requestId":"\\ud800"}}'),marker,
  raw('{"jsonrpc":"2.0","id":9007199254740993,"method":"tools/call","params":{"name":"dotty_tests"}}'),raw('{"jsonrpc":"2.0","method":"notifications/cancelled","params":{"requestId":9007199254740992}}'),marker,
  msg('tools/call',0,{name:'dotty_tests'}),msg('notifications/cancelled',undefined,{requestId:'0'}),marker,
  raw('{"jsonrpc":"2.0","id":1e309,"method":"tools/call","params":{"name":"dotty_tests"}}'),raw('{"jsonrpc":"2.0","method":"notifications/cancelled","params":{"requestId":1e999}}'),marker,
  msg('tools/call','pending-eof',{name:'dotty_tests'})
 ],true,'offline synthetic runner and cancellation');
 assert.equal(launches,6);assert.equal(killed,4);
 let seed=789;const rnd=()=>{seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed};
 const methods=['ping','tools/list','tools/call','unknown'],names=['dotty_info','dotty_fixture','dotty_tests','shell'],args=[{},null,[],{path:'synthetic-secret-path'},42];
 r=[...startup];for(let i=0;i<1400;i++){const method=methods[rnd()%4],name=names[rnd()%4],a=args[rnd()%5],id=i%5?('🔬'+String.fromCharCode(rnd()%65536)+i):(rnd()*.32);r.push(msg(method,id,{name,arguments:a}));}
 // Decimal IDs: long random precision, tie boundaries, tiny/huge exponents.
 for(let i=0;i<2000;i++){
  const first=(rnd()%9)+1;let mant=String(first)+'.';for(let j=0;j<20+(rnd()%40);j++)mant+=rnd()%10;
  const number=(rnd()%2?'-':'')+mant+'e'+((rnd()%701)-350);
  r.push(raw('{"jsonrpc":"2.0","method":"ping","id":'+number+'}'));
 }
 cases+=await diff(r,false,'deterministic Unicode and decimal IDs');
 r=[...startup];const bits=Buffer.alloc(8);
 for(let i=0;i<8000;i++){
   // xorshift-like combined independent words, varied IEEE754 exponents.
   bits.writeUInt32LE(rnd(),0);bits.writeUInt32LE(rnd(),4);
   const id=bits.readDoubleLE(0);if(Number.isFinite(id))r.push(msg('ping',id));
 }
 // Powers of two and neighboring binary64 values, including subnormal transitions.
 for(let e=-1074;e<=1023;e+=7){
   const f=2**e;bits.writeDoubleLE(f);const u=bits.readBigUInt64LE();
   for(const z of [u-1n,u,u+1n]){if(z<0n)continue;bits.writeBigUInt64LE(z);const id=bits.readDoubleLE();if(Number.isFinite(id))r.push(msg('ping',id));}
 }
 // Exact halfway decimal with much longer nonzero tail than binary64 parser needs.
 function decimal(n,places){
   let s=n.toString();if(places===0)return s;
   s=s.padStart(places+1,'0');return s.slice(0,-places)+'.'+s.slice(-places);
 }
 const halfCases=[0n,1n,2n,0xfffffffffffffn,0x10000000000000n,0x3ff0000000000000n,0x7feffffffffffffen,0x7fefffffffffffffn];
 for(let i=0;i<60;i++){bits.writeUInt32LE(rnd(),0);bits.writeUInt32LE(rnd()&0x7fefffff,4);halfCases.push(bits.readBigUInt64LE());}
 for(const u of halfCases){
   const exp=Number((u>>52n)&0x7ffn), mant=(u&0xfffffffffffffn)+(exp?0x10000000000000n:0n);
   const shift=(exp?exp-1023-52:-1074)-1;
   let integer=2n*mant+1n,places=0;
   if(shift>=0)integer<<=BigInt(shift);else{places=-shift;integer*=5n**BigInt(places);}
   const extra=1000,base=integer*(10n**BigInt(extra));
   for(const v of [base-1n,base,base+1n]){
     const id=decimal(v,places+extra);
     r.push(raw('{"jsonrpc":"2.0","method":"ping","id":'+id+'}'));
   }
 }
 cases+=await diff(r,false,'IEEE754 exact wire canonicalization');
 r=[...startup];
 // Raw UTF8 malformed/maximal-subpart cases, including chunk boundaries.
 for(let i=0;i<2200;i++){
   const bytes=[];for(let j=0;j<1+(rnd()%12);j++)bytes.push(128+(rnd()%128));
   r.push(Buffer.concat([raw('{"jsonrpc":"2.0","method":"ping","id":"'),Buffer.from(bytes),raw('"}')]));
 }
 cases+=await diff(r,false,'malformed UTF8 replacement');
 r=[...startup];
 let expectedMore=0;
 for(let i=0;i<200;i++){
  const n=1+rnd()%9000000;const digits=String(n);
  const a=digits+'e2',b=String(n*100);
  r.push(raw('{"jsonrpc":"2.0","id":'+a+',"method":"tools/call","params":{"name":"dotty_tests"}}'),
         raw('{"jsonrpc":"2.0","method":"notifications/cancelled","params":{"requestId":'+b+'}}'),marker);
  expectedMore++;
 }
 cases+=await diff(r,true,'same numeric ID across lexical spellings');
 assert.equal(launches,6+expectedMore);assert.equal(killed,4+expectedMore);
 const heartbeat=(now,time,route,reason)=>{
 const b=Buffer.alloc(18);b.writeBigUInt64LE(BigInt(now));b.writeBigUInt64LE(BigInt(time),8);b[16]=route;b[17]=reason;return frame(2,b);
 };
 const clock=now=>{const b=Buffer.alloc(8);b.writeBigUInt64LE(BigInt(now));return frame(3,b)};
 const tick=elapsed=>{const b=Buffer.alloc(8);b.writeBigUInt64LE(BigInt(elapsed));return frame(6,b)};
 const request=(method,id,params)=>frame(1,msg(method,id,params));
 const info=id=>request('tools/call',id,{name:'dotty_info'});
 const test=id=>request('tools/call',id,{name:'dotty_tests'});
 const cancel=id=>request('notifications/cancelled',undefined,{requestId:id});
 const goodPack=Buffer.from('dotty-synthetic-speech-pack-v1');
 let out=nativeFrames([boot(secret,true,goodPack),frame(1,init),frame(1,ready),info(1),
  heartbeat(10000,9999,3,7),info(2),clock(21998),info(3),clock(21999),info(4),
  heartbeat(1000,1001,3,7),info(5),heartbeat(1000,999,4,7),info(6),
  heartbeat(1000,999,0,0),info(7),frame(5),info(8),
  heartbeat(9007199254740992n,0,3,7),info(9),
  clock(100),test('one'),test('busy'),cancel('wrong'),clock(150),frame(4,Buffer.from([3])),
  test('two'),cancel('two'),clock(200),frame(4,Buffer.from([3])),
  test('three'),frame(1,marker),clock(225),frame(4,Buffer.from([3])),
  test('four'),clock(240),frame(4,Buffer.from([1])),
  test('before-timeout'),tick(14999),clock(15239),frame(4,Buffer.from([3])),
  test('timeout'),tick(15000),clock(30239),frame(4,Buffer.from([3])),
  test('eof'),clock(30249)
 ]);
 let by=new Map(out.filter(x=>x.id!==null).map(x=>[x.id,x]));
 const payload=id=>JSON.parse(by.get(id).result.content[0].text);
 assert.equal(payload(1).nanoVerified,true);assert.equal(payload(1).liveState,'unavailable');
 assert.deepStrictEqual(payload(2).liveState,{route:'exact',reason:'ready'});
 assert.deepStrictEqual(payload(3).liveState,{route:'exact',reason:'ready'});assert.equal(payload(4).liveState,'unavailable');
 assert.equal(payload(5).liveState,'unavailable');assert.equal(payload(6).liveState,'unavailable');
 assert.deepStrictEqual(payload(7).liveState,{route:'unselected',reason:'choose-dot'});assert.equal(payload(8).liveState,'unavailable');assert.equal(payload(9).liveState,'unavailable');
 assert.equal(by.get('busy').error.code,-32002);
 assert.deepStrictEqual(payload('one'),{exit:0,durationMs:50,ok:true});
 assert.deepStrictEqual(payload('two'),{exit:null,durationMs:50,ok:false});
 assert.deepStrictEqual(payload('three'),{exit:0,durationMs:25,ok:true});
 assert.deepStrictEqual(payload('four'),{exit:1,durationMs:15,ok:false});
 assert.deepStrictEqual(payload('before-timeout'),{exit:0,durationMs:14999,ok:true});
 assert.deepStrictEqual(payload('timeout'),{exit:null,durationMs:15000,ok:false});
 assert.deepStrictEqual(payload('eof'),{exit:null,durationMs:10,ok:false});
 assert(out.some(x=>x.id===null&&x.error?.code===-32600),'forged marker remains malformed untrusted JSON');
 // Independent process capability cannot be replayed. 32 fresh random secrets,
 // no argv/env, all private bootstrap frames; never output any key.
 const crypto=require('node:crypto');
 for(let i=0;i<32;i++){
  const random=crypto.randomBytes(32),hex=random.toString('hex');
  const h=request('initialize',i+1000,{_meta:{dottyToken:hex}});
  const r=nativeFrames([boot(random,false,i%2?goodPack:Buffer.from('modified')),frame(1,init),h,frame(1,ready),info(1),test(2)],hex);
  assert.equal(r[0].error.code,-32001);
  assert.equal(r[1].result.protocolVersion,'2025-06-18');
  assert.equal(JSON.parse(r[2].result.content[0].text).nanoVerified,!!(i%2));
  assert.equal(r[3].error.code,-32602);
 }
 // Malformed/truncated/repeated bootstrap and invalid host framing must never
 // authorize; unknown request cannot turn into host control.
 assert.deepStrictEqual(nativeFrames([frame(1,init),frame(1,ready)]),[]);
 assert.deepStrictEqual(nativeFrames([boot(secret,true).subarray(0,25),frame(1,init)]),[]);
 assert.deepStrictEqual(nativeFrames([frame(0,Buffer.concat([secret,Buffer.from([2])])),frame(1,init)]),[]);
 assert.deepStrictEqual(nativeFrames([boot(Buffer.alloc(32),true),frame(1,init)]),[]);
 assert.deepStrictEqual(nativeFrames([boot(secret,true),boot(secret,true),frame(1,init)]),[]);
 assert.deepStrictEqual(nativeFrames([boot(secret,true),frame(1,init),frame(1,ready),frame(9),info(1)]).length,1);
 console.log('PASS '+cases+' differential replies; '+launches+' mock starts/'+killed+' cancels; 32 private random bootstrap sessions + heartbeat/pack/host-only lifecycle tests');
}
main().catch(e=>{console.error(e);process.exitCode=1});
