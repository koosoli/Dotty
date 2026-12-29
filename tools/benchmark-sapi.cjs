'use strict';
// Run only against your own trusted extracted Dotty package. Enumerates
// installed voice labels under the current account; no speech/mic/profile I/O.
const path=require('node:path'),assert=require('node:assert/strict');
const {performance}=require('node:perf_hooks');
const reference=require('../app/local-speech.cjs');
const {createNativeList,verifyHelper,createParityList}=require('../app/sapi-list.cjs');
const appVersion=require('../app/package.json').version;
async function timed(fn){const start=performance.now(),voices=await fn();return{ms:performance.now()-start,voices};}
(async()=>{
 if(process.platform!=='win32')throw Error('Windows voice list required');
 const directory=path.resolve(process.argv[2]||path.join(__dirname,'..','app'));
 if(!await verifyHelper(directory,appVersion))throw Error('Build/locate the exact verified SAPI helper from this app version first');
 const native=createNativeList({directory,version:appVersion});
 const firstRef=await timed(reference.listSystem),firstNative=await timed(native);
 assert.ok(firstRef.voices!==null&&firstNative.voices!==null,'installed lists unavailable');
 assert.deepEqual(firstRef.voices,firstNative.voices);
 const data=[[],[]],impls=[reference.listSystem,native];
 for(let i=0;i<5;i++){
  const order=i%2?[1,0]:[0,1],pair=[];
  for(const j of order){const r=await timed(impls[j]);data[j].push(r.ms);pair.push(r.voices);}
  assert.deepEqual(...pair);
 }
 const med=data.map(a=>[...a].sort((a,b)=>a-b)[2]);
 const guard=createParityList({native,reference:reference.listSystem});
 const checked=await timed(guard),warm=await timed(guard);
 assert.deepEqual(checked.voices,firstRef.voices);assert.deepEqual(warm.voices,firstRef.voices);
 console.log(JSON.stringify({voiceCount:firstRef.voices.length,exactListParity:true,
   medianReferenceMs:+med[0].toFixed(2),medianBloodSapiWithIntegrityMs:+med[1].toFixed(2),
   ratio:+(med[1]/med[0]).toFixed(3),
   guardedInitialMs:+checked.ms.toFixed(2),guardedWarmMs:+warm.ms.toFixed(2),samplesMs:data},null,2));
})().catch(err=>{console.error(err.message);process.exitCode=1;});
