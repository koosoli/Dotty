'use strict';
const {spawn}=require('node:child_process');
const MAX_PCM=2097152, MAX_FRAME=1688;
function validString(s,max,text=false){
 if(typeof s!=='string'||!s.length||s.length>max)return false;
 for(let i=0;i<s.length;i++){
   const v=s.charCodeAt(i);
   if(v<32&&!(text&&[9,10,13].includes(v))||v===65534||v===65535)return false;
   if(v>=0xd800&&v<=0xdbff){const n=s.charCodeAt(++i);if(!(n>=0xdc00&&n<=0xdfff))return false;}
   else if(v>=0xdc00&&v<=0xdfff)return false;
 }return true;
}
function encode({label,locale,text,rate=0,volume=100,maxPCM=MAX_PCM}){
 if(!validString(label,256)||!validString(locale,64)||!/^[a-zA-Z0-9-]+$/.test(locale)||!validString(text,512)||
   !Number.isInteger(rate)||rate<-10||rate>10||!Number.isInteger(volume)||volume<0||volume>100||
   !Number.isInteger(maxPCM)||maxPCM<2||maxPCM>MAX_PCM||maxPCM%2)throw Error('invalid request');
 const h=Buffer.alloc(24);h.write('DSR1');h.writeUInt16LE(label.length,4);h.writeUInt16LE(locale.length,6);h.writeUInt16LE(text.length,8);
 h.writeInt16LE(rate,10);h.writeUInt16LE(volume,12);h.writeUInt16LE(1,14);h.writeUInt32LE(maxPCM,16);
 return Buffer.concat([h,Buffer.from(label,'utf16le'),Buffer.from(locale,'utf16le'),Buffer.from(text,'utf16le')]);
}
function waveValid(b,maxPCM){
 return b.length>=48&&b.length<=maxPCM+46&&b.toString('ascii',0,4)==='RIFF'&&b.readUInt32LE(4)===b.length-8&&
 b.toString('ascii',8,16)==='WAVEfmt '&&b.readUInt32LE(16)===18&&b.readUInt16LE(20)===1&&b.readUInt16LE(22)===1&&
 b.readUInt32LE(24)===22050&&b.readUInt32LE(28)===44100&&b.readUInt16LE(32)===2&&b.readUInt16LE(34)===16&&
 b.readUInt16LE(36)===0&&b.toString('ascii',38,42)==='data'&&b.readUInt32LE(42)===b.length-46&&!(b.length%2);
}
// exe must be host-verified fixed resource path using existing helper integrity policy.
// request must originate from host UI and exact same-account voice-list match.
// This process implementation never plays, retries, or returns partial WAV.
function renderFrame(exe,frame,{signal,timeout=5000,onStarted}={}){
 if(!Buffer.isBuffer(frame)||frame.length<24||frame.length>MAX_FRAME||!Number.isInteger(timeout)||timeout<1||timeout>120000||
     frame.readUInt32LE(16)>MAX_PCM)return Promise.resolve({reason:'invalid',started:false});
 if(signal?.aborted)return Promise.resolve({reason:'cancel',started:false});
 const maxPCM=frame.readUInt32LE(16), cap=Math.max(4,maxPCM+46);
 return new Promise(resolve=>{
   const begin=performance.now(),p=spawn(exe,[],{windowsHide:true,stdio:['pipe','pipe','ignore'],shell:false,
      env:{SystemRoot:process.env.SystemRoot||'',WINDIR:process.env.WINDIR||process.env.SystemRoot||''}});
   let reason=null,length=0,settled=false;const chunks=[];
   const abort=why=>{if(reason||settled)return;reason=why;try{p.kill();}catch{}};
   const cancel=()=>abort('cancel'),timer=setTimeout(()=>abort('timeout'),timeout);
   signal?.addEventListener('abort',cancel,{once:true});
   const finish=code=>{
     if(settled)return;settled=true;clearTimeout(timer);signal?.removeEventListener('abort',cancel);
     let data=reason?Buffer.alloc(0):Buffer.concat(chunks,length);
     if(!reason&&(code!==0||!waveValid(data,maxPCM))){reason='engine';data=Buffer.alloc(0);}
     resolve({reason:reason||'ok',started:true,pid:p.pid,closed:true,elapsedMs:performance.now()-begin,data});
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
   p.stdin.end(frame);
 });
}
module.exports={encode,waveValid,renderFrame};
