'use strict';
const assert=require('node:assert/strict'),test=require('node:test');
const {EventEmitter}=require('node:events'),{PassThrough}=require('node:stream');
const {gate,OS}=require('./mic-gate.cjs');
const {eligible}=require('./microphone.cjs'),{isChat}=require('./policy.cjs');
const {recognize}=require('./dictation.cjs');
const C={DENY:0,ASK:1,ALLOW:2,ARM:3,START:4,WAIT:5,LISTEN:6,HOLD:7,DRAFT:8,STOP:9,DONE:10};
function newState(purpose,scope=1,r=0,a=0){const g=gate();assert.equal(g.invoke('init',purpose,scope,r,a),1);return g;}
const ticket=g=>g.snapshot()[7];
test('exact actual app microphone.eligible across origins, flags, OS states, expiry',()=>{
 const g=gate();let count=0;
 const origins=['https://chatgpt.com','https://chatgpt.com/dots/abc','https://chatgpt.com:443','https://chatgpt.com.invalid','http://chatgpt.com','https://x@chatgpt.com','https://chatgpt.com:444','https://auth.openai.com','file:///x','not a url','https://chatgpt.com?x=1','https://CHATGPT.COM'];
 const bools=[true,false,undefined,1,'true'];
 for(const origin of origins)for(const mainFrame of bools)for(const selected of bools)for(const audioOnly of bools)
 for(const os of ['granted','not-determined','unknown','denied','restricted','bad'])for(const now of [0,499,500,501]){
   const flags=(isChat(origin)?1:0)|(mainFrame===true?2:0)|(selected===true?4:0)|(audioOnly===true?8:0);
   assert.equal(g.eligible(flags,OS[os]??5,500,now),eligible({origin,mainFrame,selected,audioOnly,os,until:500,now}));count++;
 }
 console.log('actual eligibility cases',count);
});
test('remember toggle never grants; one-time not persisted; actual explicit persistent repeat and revoke',()=>{
 const g=newState(1,1,1,0);assert.equal(g.snapshot()[4],0);
 assert.equal(g.invoke('begin',1,0,0,100,15,2),C.DONE);let t=ticket(g);
 assert.equal(g.invoke('check',1,t,15,2,101),0);
 assert.equal(g.invoke('request',1,t,7,15,2,101),C.ASK);
 assert.equal(g.invoke('resolve',1,t,7,1,15,2,102,0),C.ALLOW);
 assert.equal(g.snapshot()[4],0);assert.equal(g.invoke('request',1,t,8,15,2,103),C.DENY);
 assert.equal(g.invoke('closed',1,t,0,15,2,105),C.DONE);
 assert.equal(g.invoke('begin',1,0,0,106,15,2),C.DENY);
 assert.equal(g.invoke('begin',1,1,0,106,15,2),C.DONE);t=ticket(g);
 assert.equal(g.invoke('request',1,t,8,15,2,107),C.ASK);
 assert.equal(g.invoke('resolve',1,t,8,3,15,2,108,0),C.ALLOW);
 assert.equal(g.invoke('check',1,t,15,2,109),1);
 assert.equal(g.invoke('closed',1,t,0,15,2,110),C.DONE);
 assert.equal(g.invoke('begin',1,2,0,111,15,2),C.DONE);t=ticket(g);
 assert.equal(g.invoke('request',1,t,9,15,2,112),C.ALLOW);
 assert.equal(g.invoke('remember',0),C.STOP);
 assert.equal(g.invoke('check',1,t,15,2,113),0);
 assert.equal(g.invoke('begin',1,3,0,114,15,2),C.DENY);
 assert.equal(g.invoke('closed',1,t,0,15,2,115),C.DONE);
 assert.equal(g.snapshot()[4],0);
});
test('delayed prompt, route change, expiry, OS deny and cross-purpose cannot grant',()=>{
 for(const key of ['scope','remember','expiry','denied']){
  const g=newState(1);g.invoke('begin',1,0,0,100,15,2);const t=ticket(g);
  assert.equal(g.invoke('request',1,t,1,15,2,101),C.ASK);
  if(key==='scope')g.invoke('scope',2);
  if(key==='remember')g.invoke('remember',0);
  assert.equal(g.invoke('resolve',1,t,1,3,15,key==='denied'?3:2,key==='expiry'?30100:102,0),C.DENY);
  assert.equal(g.snapshot()[4],0);
 }
 const call=newState(1,1,1,1),dict=newState(2,1,0,0);
 assert.equal(call.invoke('begin',1,0,0,100,15,2),C.DONE);
 assert.equal(dict.invoke('begin',1,0,7,100,15,2),C.ASK);
 assert.equal(dict.invoke('request',1,ticket(dict),1,15,2,101),C.DENY);
});
test('dictation only explicit grant, OS granted before start, strict event order and bounded draft after close',()=>{
 const g=newState(2);assert.equal(g.invoke('begin',1,0,7,100,15,1),C.ASK);const t=ticket(g);
 assert.equal(g.invoke('armed',1,t,7,15,2,101),C.DENY);
 assert.equal(g.invoke('resolve',1,t,t,3,15,1,102,7),C.ARM);
 assert.equal(g.invoke('armed',1,t,7,15,1,103),C.WAIT);
 assert.equal(g.invoke('listening',1,t,7,15,2,104),C.DENY);
 assert.equal(g.invoke('armed',1,t,7,15,2,105),C.START);
 assert.equal(g.invoke('armed',1,t,7,15,2,105),C.DENY);
 assert.equal(g.invoke('result',1,t,7,15,2,106,10),C.DENY);
 assert.equal(g.invoke('listening',1,t,7,15,2,107),C.LISTEN);
 assert.equal(g.invoke('result',1,t,7,15,2,108,8000),C.HOLD);
 assert.equal(g.invoke('closed',1,t+1,7,15,2,109),C.DENY);
 assert.equal(g.invoke('closed',1,t,7,15,2,109),C.DRAFT);
 assert.equal(g.invoke('closed',1,t,7,15,2,109),C.DENY);
 assert.equal(g.invoke('begin',1,1,7,110,15,2),C.ARM);
});
test('blur/revoke/OS deny/timeout invalidates held draft and exact closing ownership',()=>{
 for(const key of ['blur','revoke','denied','timeout','too-long','empty']){
  const g=newState(2,1,1,1);g.invoke('begin',1,0,7,100,15,2);const t=ticket(g);
  g.invoke('armed',1,t,7,15,2,101);g.invoke('listening',1,t,7,15,2,102);
  if(key==='too-long'||key==='empty')assert.equal(g.invoke('result',1,t,7,15,2,103,key==='empty'?0:8001),C.STOP);
  else{
   assert.equal(g.invoke('result',1,t,7,15,2,103,10),C.HOLD);
   if(key==='revoke')assert.equal(g.invoke('remember',0),C.STOP);
   else assert.equal(g.invoke('poll',1,t,key==='blur'?8:7,15,key==='denied'?3:2,key==='timeout'?18100:104),C.STOP);
  }
  assert.equal(g.invoke('begin',1,1,7,105,15,2),C.DENY);
  assert.equal(g.invoke('closed',1,t+1,7,15,2,106),C.DENY);
  assert.equal(g.invoke('closed',1,t,7,15,2,106),C.DONE);
  assert.equal(g.snapshot()[10],0);
 }
});
const tick=()=>new Promise(r=>setImmediate(r));
function fakeChild(){
 const c=new EventEmitter();c.stdout=new PassThrough();c.stdin=new PassThrough();c.exitCode=null;
 c.commands=[];c.stdin.on('data',x=>c.commands.push(x.toString()));c.kills=0;
 c.kill=()=>{c.kills++;c.exitCode=1;setImmediate(()=>c.emit('close',1));return true;};
 c.line=text=>c.stdout.write(text+'\n');return c;
}
async function refDict({focus1=true,focus2=true,length=8,abort=false}){
 const child=fakeChild(),ctrl=new AbortController();let calls=0,listens=0,spawns=0;
 const promise=recognize({language:'en',signal:ctrl.signal,focused:()=>++calls===1?focus1:focus2,onListening:()=>listens++},()=>{spawns++;return child;});
 if(abort){ctrl.abort();return {outcome:await promise,start:child.commands.length,listens,spawns};}
 child.line('armed');await tick();
 if(focus1){child.line('listening');await tick();child.line('text '+Buffer.from('x'.repeat(length),'utf8').toString('base64'));await tick();}
 const outcome=await promise;return {outcome,start:child.commands.length,listens,spawns};
}
function nativeDict({focus1=true,focus2=true,length=8,abort=false}){
 const g=newState(2,1,1,1);const started=g.invoke('begin',1,0,7,100,15,2);assert.equal(started,C.ARM);const t=ticket(g);
 let start=0,listens=0,outcome;
 if(abort){g.invoke('stop');g.invoke('closed',1,t,7,15,2,101);return {outcome:{ok:false,reason:'cancel'},start,listens,spawns:1};}
 const arm=g.invoke('armed',1,t,focus1?7:8,15,2,102);
 if(arm===C.START){start++;assert.equal(g.invoke('listening',1,t,7,15,2,103),C.LISTEN);listens++;
  const r=g.invoke('result',1,t,focus2?7:8,15,2,104,length);
  const close=g.invoke('closed',1,t,focus2?7:8,15,2,105);
  if(r===C.HOLD&&close===C.DRAFT)outcome={ok:true,text:'x'.repeat(length)};
  else outcome={ok:false,reason:length===0||length>8000?'silence':'cancel'};
 }else{g.invoke('closed',1,t,8,15,2,105);outcome={ok:false,reason:'cancel'};}
 return {outcome,start,listens,spawns:1};
}
test('actual dictation.cjs with injected fake process: exact common focus/text/cancel outcomes',async()=>{
 for(const args of [{},{focus1:false},{focus2:false},{length:0},{length:8001},{length:8000},{abort:true}]){
  assert.deepEqual(nativeDict(args),await refDict(args),JSON.stringify(args));
 }
 const result=await recognize({signal:AbortSignal.abort()},()=>assert.fail('never spawn'));
 assert.equal(result.reason,'cancel');
});
