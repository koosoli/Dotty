'use strict';
const {spawn}=require('node:child_process'),path=require('node:path');
const fs=require('node:fs/promises'),{createHash}=require('node:crypto');
const HELPER='dotty-sapi-list.exe',INTEGRITY='dotty-sapi-list.integrity.json';
const PINNED_ARCHIVE='99ce754484151e748bb0a02d67c5e2889c25ba56f1b1a805a28bc4d96d3f3cbb';
const HEX=/^[0-9a-f]{64}$/;
const decoder=new TextDecoder('utf-8',{fatal:true,ignoreBOM:true});
function parse(data){
 if(!Buffer.isBuffer(data)||data.length<6||data.length>32768||data.subarray(0,4).toString('ascii')!=='DSV1')return null;
 const n=data.readUInt16LE(4);
 if(n>128)return null;
 const voices=[];let ptr=6;
 try{
  for(let i=0;i<n;i++){
   if(ptr+4>data.length)return null;
   const a=data.readUInt16LE(ptr),b=data.readUInt16LE(ptr+2);ptr+=4;
   if(!a||a>2048||!b||b>128||ptr+a+b>data.length)return null;
   const name=decoder.decode(data.subarray(ptr,ptr+a));ptr+=a;
   const lang=decoder.decode(data.subarray(ptr,ptr+b));ptr+=b;
   if(!name||/[\x00-\x1f\x7f]/u.test(name)||!/^[a-zA-Z0-9-]+$/.test(lang))return null;
   voices.push({name,lang});
  }
  return ptr===data.length?voices:null;
 }catch{return null;}
}
function sameIdentity(a,b){
 return !!a&&!!b&&a.isFile()&&b.isFile()&&a.dev===b.dev&&a.ino===b.ino&&a.size===b.size&&
   a.mtimeMs===b.mtimeMs&&a.ctimeMs===b.ctimeMs;
}
async function boundedFile(dir,name,limit){
 const file=path.join(dir,name);
 const start=await fs.lstat(file);
 if(!start.isFile()||start.size<1||start.size>limit)return null;
 // Reject file symlinks/reparse redirects, even if they target valid bytes.
 const actual=await fs.realpath(file);
 if(actual.toLowerCase()!==file.toLowerCase())return null;
 const handle=await fs.open(file,'r');
 try{
   const first=await handle.stat();
   if(!sameIdentity(start,first))return null;
   const bytes=Buffer.alloc(first.size);
   let pos=0;
   while(pos<bytes.length){
     const result=await handle.read(bytes,pos,bytes.length-pos,pos);
     if(!result.bytesRead)return null;
     pos+=result.bytesRead;
   }
   const last=await handle.stat(),current=await fs.lstat(file);
   if(!sameIdentity(first,last)||!sameIdentity(first,current))return null;
   return {file,bytes,stamp:current};
 }finally{await handle.close();}
}
function validPE(data){
 if(data.length<64||data[0]!==77||data[1]!==90)return false;
 const pe=data.readUInt32LE(0x3c);
 return pe+6<=data.length&&data.subarray(pe,pe+4).equals(Buffer.from([80,69,0,0]))&&data.readUInt16LE(pe+4)===0x8664;
}
// The release archive SHA authenticates this generated manifest and binary
// together for normal package verification. This local guard detects stale,
// corrupt or mismatched helper bytes; it is not Authenticode and cannot secure
// an installation controlled by an attacker who can rewrite the host itself.
async function verifyHelper(directory,version){
 try{
   if(typeof version!=='string')return null;
   const dir=await fs.realpath(directory);
   const meta=await boundedFile(dir,INTEGRITY,4096);
   if(!meta)return null;
   const m=JSON.parse(decoder.decode(meta.bytes));
   const keys=['appVersion','compilerArchiveSha256','compilerVersion','helper','schema','sha256','size','sourceSha256'];
   if(!m||typeof m!=='object'||Array.isArray(m)||Object.keys(m).sort().join(',')!==keys.join(',')||
      m.schema!==1||m.helper!==HELPER||m.appVersion!==version||m.compilerArchiveSha256!==PINNED_ARCHIVE||
      typeof m.compilerVersion!=='string'||!/^blood 0\.0\.26\b/.test(m.compilerVersion)||
      !Number.isInteger(m.size)||m.size<64||m.size>512*1024||
      typeof m.sha256!=='string'||!HEX.test(m.sha256)||typeof m.sourceSha256!=='string'||!HEX.test(m.sourceSha256))return null;
   const exe=await boundedFile(dir,HELPER,512*1024);
   if(!exe||exe.bytes.length!==m.size||!validPE(exe.bytes)||
      createHash('sha256').update(exe.bytes).digest('hex')!==m.sha256)return null;
   return {file:exe.file,stamp:exe.stamp};
 }catch{return null;}
}
async function launchVerified(verified){
 try{if(!sameIdentity(verified.stamp,await fs.lstat(verified.file)))return null;}
 catch{return null;}
 return new Promise(resolve=>{
  let p,settled=false,length=0;const chunks=[];
  const finish=value=>{if(settled)return;settled=true;resolve(value);};
  try{
   p=spawn(verified.file,[],{
    windowsHide:true,stdio:['ignore','pipe','ignore'],timeout:5000,shell:false,
    cwd:path.dirname(verified.file),env:{SystemRoot:process.env.SystemRoot||'',WINDIR:process.env.WINDIR||process.env.SystemRoot||''}});
  }catch{return finish(null);}
  p.stdout.on('data',chunk=>{
   if(settled)return;
   length+=chunk.length;
   if(length>32768){p.kill();return finish(null);}
   chunks.push(chunk);
  });
  p.on('error',()=>finish(null));
  p.on('close',code=>finish(code===0?parse(Buffer.concat(chunks,length)):null));
 });
}
function createNativeList({directory=__dirname,version=require('./package.json').version,launch=launchVerified,platform=process.platform}={}){
 return async()=>{
   if(platform!=='win32')return null;
   const verified=await verifyHelper(directory,version);
   if(!verified)return null;
   try{return await launch(verified);}catch{return null;}
 };
}
const listNative=createNativeList();
// The first native list must match System.Speech's actual list in the same
// process/account context. Revalidate on any native label/order/language
// change; never substitute unverified raw SAPI tokens for usable voices.
function createParityList({native=listNative,reference,clock=Date.now,ttl=300000}){
 let verified=null,verifiedAt=0,pending=null,revision=0;
 const keyOf=list=>{
   if(!Array.isArray(list)||list.length>128||list.some(v=>!v||typeof v.name!=='string'||typeof v.lang!=='string'))return null;
   return JSON.stringify(list.map(v=>[v.name,v.lang]));
 };
 async function check(){
   let candidate=null,old=null;
   try{candidate=await native();}catch{}
   const key=keyOf(candidate),now=clock();
   if(key!==null&&key===verified&&now>=verifiedAt&&now-verifiedAt<ttl)return candidate;
   const epoch=revision;
   try{old=await reference();}catch{}
   if(epoch===revision){verified=key!==null&&key===keyOf(old)?key:null;verifiedAt=clock();}
   return Array.isArray(old)?old:[];
 }
 const list=async()=>{
   if(!pending)pending=check().finally(()=>{pending=null;});
   return (await pending).map(v=>({...v}));
 };
 // A speech-engine failure invalidates the proof but never automatically
 // retries speech (which might duplicate part of an already-played utterance).
 list.invalidate=()=>{verified=null;verifiedAt=0;revision++;};
 return list;
}
module.exports={parse,verifyHelper,createNativeList,listNative,createParityList};
