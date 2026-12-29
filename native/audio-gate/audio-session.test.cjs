'use strict';
const assert=require('node:assert/strict'),test=require('node:test');
const {selectVoice,createPlayback,createNullSink,renderFrame}=require(process.env.DOTTY_GATE_IMPL==='reference'?'./audio-session-reference.cjs':'./audio-session-blood.cjs');
const path=require('node:path');
const voices=[{name:'Microsoft David Desktop',lang:'en-US'},{name:'Microsoft Hedda Desktop',lang:'de-DE'},{name:'German Natural HD',lang:'de-DE'}];
const pause=ms=>new Promise(r=>setTimeout(r,ms));
function makeWave(n=64){
 const b=Buffer.alloc(n+46);b.write('RIFF');b.writeUInt32LE(n+38,4);b.write('WAVEfmt ',8);b.writeUInt32LE(18,16);
 b.writeUInt16LE(1,20);b.writeUInt16LE(1,22);b.writeUInt32LE(22050,24);b.writeUInt32LE(44100,28);b.writeUInt16LE(2,32);b.writeUInt16LE(16,34);b.write('data',38);b.writeUInt32LE(n,42);b.fill(4,46);return b;
}
function setup(overrides={}){
 const state={route:'synthetic://selected-dot',routeEpoch:1,replyId:'synthetic-1',replySequence:1,text:'Good morning, synthetic test.',
 selected:true,ready:true,busy:false,callActive:false,demo:false,hint:false,quitting:false,language:'en',preferred:'',
 settingsRevision:1,engine:'windows',autoReadAloud:true,autoPending:true,readyAt:1,gesture:0,...overrides.state};
 const sink=overrides.sink||createNullSink({delay:overrides.delay??0});
 let rendered=[],frames=[];
 const render=overrides.render|| (async(frame)=>{
  frames.push(Buffer.from(frame));const data=makeWave();rendered.push(data);return {reason:'ok',data};
 });
 const host=createPlayback({context:()=>state,listVoices:overrides.listVoices|| (async()=>voices),
   isVerifiedLocal:overrides.isVerifiedLocal||(()=>true),render,sink,clock:()=>10,sessionTimeout:overrides.sessionTimeout??1000,drainTimeout:overrides.drainTimeout??100});
 const request=(mode='auto')=>({mode,routeEpoch:state.routeEpoch,replyId:state.replyId,replySequence:state.replySequence,...(mode==='manual'?{gesture:++state.gesture}:{})});
 return{state,sink,host,request,rendered,frames};
}
function label(frame){const n=frame.readUInt16LE(4);return frame.subarray(24,24+2*n).toString('utf16le');}
test('exact legacy voice rank including explicit preference, stable ties & fallback',()=>{
 assert.equal(selectVoice(voices,'de','').name,'German Natural HD');
 assert.equal(selectVoice(voices,'de','Microsoft David Desktop').name,'Microsoft David Desktop');
 assert.equal(selectVoice(voices,'fr','').name,'Microsoft David Desktop');
 assert.equal(selectVoice([{name:'Natural A',lang:'de-AT'},{name:'Natural B',lang:'de-DE'}],'de','').name,'Natural A');
 assert.equal(selectVoice([], 'de',''),null);
});
test('auto is opt-in, stable/delayed/current only; exact selected voice and no duplicate',async()=>{
 const q=setup({state:{language:'de',preferred:'Microsoft Hedda Desktop',autoReadAloud:false}});
 assert.equal((await q.host.read(q.request())).reason,'not-authorized');
 q.state.autoReadAloud=true;q.state.readyAt=11;assert.equal((await q.host.read(q.request())).reason,'not-authorized');
 q.state.readyAt=1;assert.equal((await q.host.read({...q.request(),replyId:'other'})).reason,'stale');
 assert.equal((await q.host.read(q.request())).reason,'ok');
 assert.equal(label(q.frames[0]),'Microsoft Hedda Desktop');
 assert.equal((await q.host.read(q.request())).reason,'duplicate');
 assert.equal(q.sink.counters().attempts,1);
 assert.ok(q.rendered[0].every(v=>v===0)); // released/zeroed only after sink drains
});
test('manual trusted gesture plays once, consumes auto, later gesture can repeat',async()=>{
 const q=setup();
 const a=q.request('manual');assert.equal((await q.host.read(a)).reason,'ok');
 assert.equal((await q.host.read(a)).reason,'not-authorized');
 assert.equal((await q.host.read(q.request())).reason,'duplicate');
 assert.equal((await q.host.read(q.request('manual'))).reason,'ok');
 assert.equal(q.sink.counters().attempts,2);
});
test('no Nano/official replacement, unverified local voice and long text fail closed',async()=>{
 for(const patch of [{engine:'nano'},{engine:'official'},{language:'de',engine:'auto'},{text:'a'.repeat(513)}]){
  const q=setup({state:patch});assert.equal((await q.host.read(q.request())).reason,'unsupported');assert.equal(q.sink.counters().attempts,0);
 }
 const q=setup({isVerifiedLocal:()=>false});
 assert.equal((await q.host.read(q.request())).reason,'unsupported');assert.equal(q.sink.counters().attempts,0);
});
test('call active / malformed / demo / hint / busy / unselected all deny',async()=>{
 for(const patch of [{callActive:true},{demo:true},{hint:true},{busy:true},{selected:false},{quitting:true}]){
  const q=setup({state:patch});assert.equal((await q.host.read(q.request())).reason,'stale');assert.equal(q.sink.counters().attempts,0);
 }
});
test('setting or route change during list prevents synthesis; no stale callbacks',async()=>{
 let resolve;const q=setup({listVoices:()=>new Promise(r=>{resolve=r;})});
 const p=q.host.read(q.request());await pause(0);assert.ok(resolve);
 q.state.settingsRevision++;const stop=q.host.contextChanged();resolve(voices);
 assert.equal((await p).reason,'stale');await stop;assert.equal(q.frames.length,0);
});
test('route/reply changes during render abort and discard synthetic memory bytes',async()=>{
 let complete;const data=makeWave();const q=setup({render:()=>new Promise(r=>{complete=r;})});
 const p=q.host.read(q.request());await pause(0);
 q.state.routeEpoch++;q.state.replyId='synthetic-2';q.state.replySequence++;const drain=q.host.contextChanged();
 complete({reason:'ok',data});assert.equal((await p).reason,'stale');await drain;
 assert.equal(q.sink.counters().attempts,0);assert.ok(data.every(v=>v===0));
});
test('manual toggles active same reply, waits for null sink closure, no replay',async()=>{
 const q=setup({delay:1000});const p=q.host.read(q.request());await pause(5);assert.equal(q.sink.counters().active,1);
 assert.equal((await q.host.read(q.request('manual'))).reason,'cancel');assert.equal((await p).reason,'cancel');
 assert.equal(q.sink.counters().active,0);assert.equal(q.sink.counters().aborted,1);
 assert.equal((await q.host.read(q.request())).reason,'duplicate');
});
test('new reply supersedes and drains previous sink; no overlapping output',async()=>{
 const q=setup({delay:30});const a=q.host.read(q.request());await pause(3);
 q.state.replyId='synthetic-2';q.state.replySequence++;
 const b=q.host.read(q.request());assert.equal((await a).reason,'superseded');assert.equal((await b).reason,'ok');
 assert.equal(q.sink.counters().maxActive,1);assert.equal(q.sink.counters().completed,1);
});
test('auto revocation or call arrival stops current sink immediately',async()=>{
 for(const key of ['autoReadAloud','callActive']){
  const q=setup({delay:1000});const p=q.host.read(q.request());await pause(3);
  q.state[key]=!q.state[key];await q.host.contextChanged();assert.equal((await p).reason,'stale');
  assert.equal(q.sink.counters().active,0);assert.equal(q.sink.counters().aborted,1);
 }
});
test('cancel-resistant sink quarantine, no false drain and no overlapping sink',async()=>{
 let finish,attempts=0;const sink={play:()=>{attempts++;return new Promise(r=>{finish=r;});}};
 const q=setup({sink,drainTimeout:15});const a=q.host.read(q.request());await pause(3);
 q.state.replyId='synthetic-2';q.state.replySequence++;
 assert.equal((await q.host.read(q.request())).reason,'blocked');assert.equal(attempts,1);assert.ok(q.host.pending());
 finish('complete');assert.equal((await a).reason,'superseded');assert.equal(q.host.pending(),false);
});
test('render invalid WAV / sink error / timeout never replays automatically',async()=>{
 const q=setup({render:async()=>({reason:'ok',data:Buffer.from('RIFF')})});
 assert.equal((await q.host.read(q.request())).reason,'engine');assert.equal(q.sink.counters().attempts,0);
 assert.equal((await q.host.read(q.request())).reason,'duplicate');
 const r=setup({sink:{play:async()=>{throw Error('synthetic sink failure');}}});
 assert.equal((await r.host.read(r.request())).reason,'engine');assert.equal((await r.host.read(r.request())).reason,'duplicate');
 const t=setup({delay:1000,sessionTimeout:15});assert.equal((await t.host.read(t.request())).reason,'timeout');assert.equal(t.sink.counters().active,0);
});
test('actual bounded native worker into synthetic null sink only',{skip:process.env.DOTTY_NULL_REAL!=='1'},async()=>{
 const exe=path.resolve(__dirname,'../agent-platform-sapi-bounded-a1/dotty-sapi-render.exe');
 for(const [language,preferred,text] of [['de','Microsoft Hedda Desktop','Guten Morgen, dies ist ein kurzer Test.'],['en','Microsoft David Desktop','Good morning, this is a short test.']]){
  const q=setup({state:{language,preferred,text},render:(frame,opts)=>renderFrame(exe,frame,opts),sessionTimeout:6000});
  assert.equal((await q.host.read(q.request())).reason,'ok');assert.equal(q.sink.counters().completed,1);
 }
});

test('concurrent auto polling consumes once before first await',async()=>{
 const q=setup({delay:15});const r=q.request();
 const [a,b]=await Promise.all([q.host.read(r),q.host.read(r)]);
 assert.equal(a.reason,'ok');assert.equal(b.reason,'duplicate');assert.equal(q.sink.counters().attempts,1);
});
test('non-boolean provider proof is refused',async()=>{
 const q=setup({isVerifiedLocal:()=>Promise.resolve(true)});
 assert.equal((await q.host.read(q.request())).reason,'unsupported');assert.equal(q.sink.counters().attempts,0);
});