'use strict';
const assert=require('node:assert/strict'),test=require('node:test');
const {createGate}=require('./audio-gate.cjs');
const reference=require('./audio-session-reference.cjs'),candidate=require('./audio-session-blood.cjs');
const MAX=Number.MAX_SAFE_INTEGER;
function prng(seed){return n=>{seed=(Math.imul(seed,1664525)+1013904223)>>>0;return (seed>>>8)%n;};}
// Direct policy model is the original JS validate/mark/generation clauses,
// plus exact phase ownership as represented by the reference controller's
// active object, list -> render -> sink await order, and finally release.
function jsGate(){
 let generation=0,consumedEpoch=-1,consumedSeq=-1,lastGesture=-1,active=0,phase=0;
 return {
  admit(route,seq,gesture,mode,flags){
   if(!(flags&1)||route<consumedEpoch)return 'stale';
   if(mode===0){
    if(!(flags&2))return 'not-authorized';
    if(route===consumedEpoch&&seq<=consumedSeq)return 'duplicate';
   }else if(!(flags&4)||gesture<=lastGesture)return 'not-authorized';
   if(route>consumedEpoch){consumedEpoch=route;consumedSeq=-1;}
   consumedSeq=Math.max(consumedSeq,seq);
   if(mode===1)lastGesture=gesture;return null;
  },
  next(){return generation>=MAX?0:++generation;},
  activate(ticket,fresh){if(!ticket||ticket!==generation||active||!fresh)return false;active=ticket;phase=1;return true;},
  current(ticket,fresh,notAborted){return Boolean(ticket&&ticket===generation&&ticket===active&&fresh&&notAborted);},
  advance(ticket,p,fresh,notAborted){if(!this.current(ticket,fresh,notAborted)||p<2||p>3||phase+1!==p)return false;phase=p;return true;},
  finish(ticket){if(!ticket||ticket!==active)return false;active=phase=0;return true;},
  snapshot:()=>[generation,consumedEpoch+1,consumedSeq+1,lastGesture+1,active,phase]
 };
}
test('20,000 deterministic pure transition differential events, exact output and state',()=>{
 const rnd=prng(0xd077beef);
 for(let trace=0;trace<40;trace++){
  const a=jsGate(),b=createGate();let route=0,seq=0,gesture=0;
  for(let i=0;i<500;i++){
   const snapshot=a.snapshot(),ticket=rnd(4)===0?snapshot[4]:rnd(4)===0?Math.max(0,snapshot[0]-1):snapshot[0];
   let op=rnd(7),args;
   if(op===0){if(rnd(8)===0){route++;seq=0;}else if(rnd(2))seq++;if(rnd(2))gesture++;args=['admit',rnd(8)===0?Math.max(0,route-1):route,rnd(4)===0?Math.max(0,seq-1):seq,rnd(4)===0?Math.max(0,gesture-1):gesture,rnd(2),rnd(8)];}
   else if(op===1)args=['next'];
   else if(op===2)args=['activate',ticket,Boolean(rnd(2))];
   else if(op===3)args=['current',ticket,Boolean(rnd(2)),Boolean(rnd(2))];
   else if(op===4)args=['advance',ticket,2+rnd(2),Boolean(rnd(2)),Boolean(rnd(2))];
   else if(op===5)args=['finish',ticket];
   else args=['admit',route,seq,gesture,0,3];
   const [key,...data]=args;
   assert.equal(b[key](...data),a[key](...data),JSON.stringify({trace,i,args}));
   assert.deepEqual(b.snapshot(),a.snapshot());
  }
 }
});
function wave(){
 const b=Buffer.alloc(110);b.write('RIFF');b.writeUInt32LE(102,4);b.write('WAVEfmt ',8);b.writeUInt32LE(18,16);
 b.writeUInt16LE(1,20);b.writeUInt16LE(1,22);b.writeUInt32LE(22050,24);b.writeUInt32LE(44100,28);b.writeUInt16LE(2,32);b.writeUInt16LE(16,34);b.write('data',38);b.writeUInt32LE(64,42);b.fill(7,46);return b;
}
function make(impl,{sinkGate=false,renderGate=false}={}){
 const state={route:'synthetic://selected-dot',routeEpoch:1,replyId:'s1',replySequence:1,text:'Synthetic fixture.',selected:true,ready:true,busy:false,callActive:false,demo:false,hint:false,quitting:false,language:'en',preferred:'',
 settingsRevision:1,engine:'windows',autoReadAloud:true,autoPending:true,readyAt:1,gesture:0};
 const calls=[],stats={sinks:0,active:0,maxActive:0,renders:0,aborts:0};let releaseRender,releaseSink;
 const host=impl.createPlayback({
  context:()=>state,listVoices:async()=>[{name:'David Desktop',lang:'en-US'},{name:'Hedda Desktop',lang:'de-DE'},{name:'German Natural HD',lang:'de-DE'}],
  isVerifiedLocal:()=>true,
  render:async(frame,{signal})=>{
   stats.renders++;const n=frame.readUInt16LE(4);calls.push(frame.subarray(24,24+2*n).toString('utf16le'));
   if(renderGate)await new Promise(r=>{releaseRender=r;});
   return{reason:signal.aborted?'cancel':'ok',data:wave()};
  },
  sink:{play:async({signal})=>{stats.sinks++;stats.active++;stats.maxActive=Math.max(stats.active,stats.maxActive);
   try{if(sinkGate)await new Promise(r=>{releaseSink=r;});if(signal.aborted){stats.aborts++;return'cancel';}return'complete';}finally{stats.active--;}
  }},
  clock:()=>10,sessionTimeout:1000,drainTimeout:10
 });
 const request=(mode)=>({mode,routeEpoch:state.routeEpoch,replySequence:state.replySequence,replyId:state.replyId,...(mode==='manual'?{gesture:++state.gesture}:{})});
 return{state,host,calls,stats,request,releaseRender:()=>releaseRender?.(),releaseSink:()=>releaseSink?.()};
}
test('600 deterministic end-to-end decisions against unchanged JS reference',async()=>{
 const a=make(reference),b=make(candidate),rnd=prng(0x1234caf0);
 for(let i=0;i<600;i++){
  const kind=rnd(10);
  if(kind===0){for(const q of [a,b]){q.state.replySequence++;q.state.replyId='s'+q.state.replySequence;q.state.text='Synthetic fixture '+i;}}
  else if(kind===1){const next=rnd(2);for(const q of [a,b]){q.state.routeEpoch++;q.state.route='synthetic://route'+next;q.state.replySequence=0;q.state.replyId='s0';}}
  else if(kind===2){const bool=Boolean(rnd(2));for(const q of [a,b])q.state.autoReadAloud=bool;}
  else if(kind===3){const bool=Boolean(rnd(2));for(const q of [a,b])q.state.callActive=bool;}
  else if(kind===4){const lang=rnd(2)?'de':'en';for(const q of [a,b]){q.state.language=lang;q.state.settingsRevision++;}}
  else if(kind===5){const bool=Boolean(rnd(2));for(const q of [a,b])q.state.busy=bool;}
  else if(kind===6){const ts=rnd(2)?1:11;for(const q of [a,b])q.state.readyAt=ts;}
  else if(kind===7){const id=rnd(2)?'bad':'Hedda Desktop';for(const q of [a,b]){q.state.preferred=id;q.state.settingsRevision++;}}
  if(kind<=7){assert.deepEqual(await a.host.contextChanged(),await b.host.contextChanged());}
  const mode=rnd(2)?'manual':'auto',rqA=a.request(mode),rqB=b.request(mode);
  if(rnd(5)===0)rqA.replyId=rqB.replyId='wrong';
  if(mode==='manual'&&rnd(5)===0)rqA.gesture=rqB.gesture=0;
  assert.deepEqual(await a.host.read(rqA),await b.host.read(rqB),'event '+i);
  assert.deepEqual(a.stats,b.stats);assert.deepEqual(a.calls,b.calls);assert.equal(a.host.pending(),b.host.pending());
 }
});
const tick=async()=>{for(let i=0;i<8;i++)await Promise.resolve();};
async function race(impl,kind){
 const q=make(impl,kind==='render'?{renderGate:true}:{sinkGate:true});
 const start=q.host.read(q.request('auto'));await tick();
 if(kind==='render'){
  q.state.callActive=true;const stopped=q.host.contextChanged();q.releaseRender();return [await start,await stopped,q.stats,q.host.pending()];
 }
 q.state.replyId='s2';q.state.replySequence++;const second=q.host.read(q.request('auto'));
 const blocked=await second;q.releaseSink();return [await start,blocked,q.stats,q.host.pending()];
}
test('exact reference async cancellation/blocked ownership traces',async()=>{
 for(const kind of ['render','sink'])assert.deepEqual(await race(reference,kind),await race(candidate,kind));
});
