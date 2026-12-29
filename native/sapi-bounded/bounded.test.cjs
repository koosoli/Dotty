'use strict';
const assert=require('node:assert/strict'),test=require('node:test'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const {encode,waveValid,renderFrame}=require('./render-worker.cjs');
const exe=path.join(__dirname,'dotty-sapi-render.exe');
const de={label:'Microsoft Hedda Desktop',locale:'de-DE',text:'Guten Morgen, dies ist ein kurzer Test.'};
const en={label:'Microsoft David Desktop',locale:'en-US',text:'Good morning, this is a short test.'};
function notAlive(pid){try{process.kill(pid,0);return false;}catch(e){if(e.code==='ESRCH')return true;throw e;}}
function raw(b){return spawnSync(exe,[],{windowsHide:true,input:b,maxBuffer:2200000,timeout:6000});}
test('valid frames produce exact bounded full WAV, DE/EN default and varied rate',async()=>{
 for(const r of [de,en,{...de,rate:-2,volume:70},{...en,rate:2,volume:60}]){
   const out=await renderFrame(exe,encode(r));assert.equal(out.reason,'ok');assert.ok(waveValid(out.data,2097152));assert.ok(notAlive(out.pid));
 }
});
test('a memory bound too small fails closed, no WAV',()=>{
 for(const maxPCM of [2,1024,32768]){
   const r=raw(encode({...de,maxPCM}));assert.equal(r.stdout.toString('ascii'),'ERR!');
 }
});
test('invalid frame grammar fails closed before synthesis',()=>{
 const valid=encode(de), cases=[];
 const mod=(off,val,n=1)=>{const b=Buffer.from(valid);if(n===1)b[off]=val;else if(n===2)b.writeUInt16LE(val,off);else b.writeUInt32LE(val,off);return b;};
 cases.push(mod(0,0),mod(4,0,2),mod(4,257,2),mod(6,0,2),mod(8,513,2),mod(10,11,2),mod(10,65525,2),mod(12,101,2),mod(14,2,2),mod(16,3,4),mod(20,1,4),mod(24,0,2));
 cases.push(mod(valid.length-2,0xd800,2),mod(valid.length-2,0xdc00,2),valid.subarray(0,valid.length-1),Buffer.concat([valid,Buffer.from([0])]));
 for(const b of cases){const r=raw(b);assert.equal(r.stdout.toString('ascii'),'ERR!',b.subarray(0,24).toString('hex'));}
});
test('wrong exact locale, label or case does not fall back',()=>{
 for(const item of [{...de,locale:'en-US'},{...de,label:'microsoft Hedda Desktop'},{...en,label:'Unknown Synthetic Voice'}]){
   assert.equal(raw(encode(item)).stdout.toString('ascii'),'ERR!');
 }
});
test('host rejects invalid frame inputs including lone surrogate, NUL, rate, volume',()=>{
 for(const item of [{...de,text:'a\0b'},{...de,text:'\ud800'},{...de,text:'\udc00'},{...de,text:'a'.repeat(513)},{...de,rate:11},{...de,volume:-1},{...de,maxPCM:3},{...de,locale:'de_DE'}]){
   assert.throws(()=>encode(item),/invalid request/);
 }
});
test('plain text XML-like and supplementary Unicode accepts synthetic fixture',async()=>{
 const out=await renderFrame(exe,encode({...en,text:'Synthetic text: <test> & emoji \u{1f642}.'}));
 assert.equal(out.reason,'ok');assert.ok(waveValid(out.data,2097152));
});
test('precancel never starts worker',async()=>{
 assert.deepEqual(await renderFrame(exe,encode(de),{signal:AbortSignal.abort()}),{reason:'cancel',started:false});
});
test('abort and timeout reap exact worker, suppress all WAV and do not replay',async()=>{
 const long=encode({...de,text:'Dies ist ein Test. '.repeat(24)});
 const control=new AbortController();
 const r=await renderFrame(exe,long,{signal:control.signal,onStarted:()=>setTimeout(()=>control.abort(),20)});
 assert.equal(r.reason,'cancel');assert.ok(r.closed);assert.ok(notAlive(r.pid));assert.equal(r.data.length,0);
 const t=await renderFrame(exe,long,{timeout:10});assert.equal(t.reason,'timeout');assert.ok(t.closed);assert.ok(notAlive(t.pid));assert.equal(t.data.length,0);
 console.log('cancel-close-ms',r.elapsedMs.toFixed(2),'timeout-close-ms',t.elapsedMs.toFixed(2));
});
