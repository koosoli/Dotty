'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const cp=require('node:child_process'),{EventEmitter}=require('node:events');
const {StringDecoder}=require('node:string_decoder');
const realSpawn=cp.spawn;
const root=__dirname,exe=path.join(root,'dottydiag-unicode-fixture.exe');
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
const token='a'.repeat(64),marker=Buffer.from('\x01FIXTURE_COMPLETE');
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
function native(records,allow){
 const input=Buffer.concat(records.flatMap(x=>[x,Buffer.from('\n')]));
 const p=cp.spawnSync(exe,allow?['--allow-offline-tests']:[],{cwd:root,input,windowsHide:true,maxBuffer:16*1024*1024,timeout:15000});
 assert(!p.error,p.error?.message);assert.equal(p.status,0);assert.equal(p.stderr.length,0);
 assert(!p.stdout.includes(token));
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
  raw('{"jsonrpc":"2.0","id":10,"method":"initial\\u0069ze","params":{"_meta":{"dottyToken":"'+token.replace(/a/g,'\\u0061')+'"}}}'),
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
 console.log('PASS '+cases+' semantic differential replies; launches='+launches+' cancels='+killed);
}
main().catch(e=>{console.error(e);process.exitCode=1});
