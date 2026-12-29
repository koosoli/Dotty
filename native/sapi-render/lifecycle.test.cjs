'use strict';
const fs=require('node:fs'),path=require('node:path');
const {spawn}=require('node:child_process'),{performance}=require('node:perf_hooks');
const assert=require('node:assert/strict'),test=require('node:test');
const exe=path.join(__dirname,'dotty-sapi-render-fixture.exe');
const cap=2*1024*1024;
function fixture(mode,{signal,timeout=5000,onStarted}={}){
 if(!['D','E','d','e','T'].includes(mode))return Promise.resolve({reason:'invalid',started:false});
 if(signal?.aborted)return Promise.resolve({reason:'cancel',started:false});
 return new Promise(resolve=>{
   const begin=performance.now(),p=spawn(exe,[],{windowsHide:true,stdio:['pipe','pipe','ignore'],shell:false,
      env:{SystemRoot:process.env.SystemRoot||'',WINDIR:process.env.WINDIR||process.env.SystemRoot||''}});
   let reason=null,length=0,settled=false;const chunks=[];
   const abort=why=>{if(reason||settled)return;reason=why;try{p.kill();}catch{}};
   const cancel=()=>abort('cancel');
   const timer=setTimeout(()=>abort('timeout'),timeout);
   signal?.addEventListener('abort',cancel,{once:true});
   const finish=code=>{
     if(settled)return;settled=true;clearTimeout(timer);signal?.removeEventListener('abort',cancel);
     const data=reason?Buffer.alloc(0):Buffer.concat(chunks,length);
     resolve({reason:reason||(code===0&&data.length>=46&&data.toString('ascii',0,4)==='RIFF'?'ok':'engine'),started:true,pid:p.pid,
       closed:true,exitCode:code,elapsedMs:performance.now()-begin,data});
   };
   p.on('error',()=>{reason??='spawn';});
   p.on('close',finish);
   p.stdout.on('data',chunk=>{
     if(reason)return;
     length+=chunk.length;
     if(length>cap){abort('overflow');return;}
     chunks.push(chunk);
   });
   p.stdin.on('error',()=>{if(!reason)abort('pipe');});
   onStarted?.(p.pid);
   if(signal?.aborted){cancel();return;}
   p.stdin.end(mode);
 });
}
function notAlive(pid){
 try{process.kill(pid,0);return false;}catch(e){if(e.code==='ESRCH')return true;throw e;}
}
test('cancel before spawning never starts fixture worker',async()=>{
 const signal=AbortSignal.abort();
 assert.deepEqual(await fixture('D',{signal}),{reason:'cancel',started:false});
 assert.deepEqual(await fixture('X'),{reason:'invalid',started:false});
});
test('timeout kills non-audio waiting fixture and waits for close',async()=>{
 const r=await fixture('T',{timeout:100});
 assert.equal(r.reason,'timeout');
 assert.equal(r.closed,true);assert.ok(r.pid);
 assert.ok(notAlive(r.pid));assert.equal(r.data.length,0);
 console.log('Timeout close ms',r.elapsedMs.toFixed(2));
});
test('AbortSignal kills fixed native waiting fixture with no COM/audio',async()=>{
 const c=new AbortController();let timer;
 const r=await fixture('T',{signal:c.signal,onStarted:()=>{timer=setTimeout(()=>c.abort(),60);}});
 clearTimeout(timer);
 assert.equal(r.reason,'cancel');assert.equal(r.closed,true);
 assert.ok(notAlive(r.pid));assert.equal(r.data.length,0);
 console.log('Cancel close ms',r.elapsedMs.toFixed(2));
});
test('abort a fixed memory-render worker without speaker output',async()=>{
 const c=new AbortController();let timer;
 const r=await fixture('D',{signal:c.signal,onStarted:()=>{timer=setTimeout(()=>c.abort(),15);}});
 clearTimeout(timer);
 assert.equal(r.reason,'cancel');assert.equal(r.closed,true);
 assert.ok(notAlive(r.pid));assert.equal(r.data.length,0);
 console.log('Render cancel close ms',r.elapsedMs.toFixed(2));
});
test('normal fixture worker returns only bounded RIFF memory bytes and exits',async()=>{
 const r=await fixture('E');
 assert.equal(r.reason,'ok');assert.equal(r.closed,true);assert.ok(notAlive(r.pid));
 assert.equal(r.data.readUInt32LE(4),r.data.length-8);
 assert.equal(r.data.readUInt16LE(20),1);assert.equal(r.data.readUInt32LE(24),22050);
 assert.equal(r.data.readUInt16LE(34),16);assert.equal(r.data.readUInt32LE(42),r.data.length-46);
});
