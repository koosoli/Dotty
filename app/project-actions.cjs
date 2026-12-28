'use strict';
const fs=require('node:fs/promises');
const path=require('node:path');
const {randomUUID}=require('node:crypto');
const {spawn}=require('node:child_process');
const {readSource}=require('./project-check.cjs');

function patchSpec(raw){
  if(typeof raw!=='string'||raw.length>12000)throw Error('size');
  const spec=require('./protocol.js').parse(raw,'patch')?.item;
  const valid=s=>typeof s==='string'&&s.length<=900&&!/[\x00-\x08\x0b-\x1f\x7f\u200b-\u200f\u202a-\u202e\u2066-\u2069\ufeff]/u.test(s);
  if(!spec||Object.keys(spec).sort().join()!=='after,before,file,v'||spec.v!==1||
     typeof spec.file!=='string'||!/^(?:[\w-]+\/)*[\w.-]+\.(?:cjs|js|mjs|ts|json)$/i.test(spec.file)||
     !valid(spec.before)||!valid(spec.after)||!spec.before.trim()||spec.before===spec.after)throw Error('schema');
  return spec;
}
async function review(folder,file,raw){
  const spec=patchSpec(raw);
  const {text,relative}=await readSource(folder,file);
  if(relative.split(path.sep).join('/')!==spec.file)throw Error('target');
  const crlf=text.includes('\r\n');
  if(crlf&&text.replaceAll('\r\n','').includes('\n'))throw Error('mixed');
  const normalize=s=>crlf?s.replaceAll('\n','\r\n'):s;
  const old=normalize(spec.before),replacement=normalize(spec.after);
  const i=text.indexOf(old);
  if(i<0||i!==text.lastIndexOf(old))throw Error('ambiguous');
  const end=i+old.length;
  if((i>0&&text[i-1]!=='\n'&&!(i===1&&text[0]==='\ufeff'))||
     (end<text.length&&!text.startsWith(crlf?'\r\n':'\n',end)))throw Error('partial line');
  const next=text.slice(0,i)+replacement+text.slice(end);
  if(Buffer.byteLength(next)>262144||Buffer.from(next).toString()!==next)throw Error('size');
  const mark=(prefix,s)=>s.split('\n').map(line=>prefix+line.replaceAll('\t','    ')).join('\n');
  const line=text.slice(0,i).split('\n').length;
  const diff=relative+' @ '+line+'\n'+mark('- ',spec.before)+'\n'+mark('+ ',spec.after);
  return Object.freeze({folder,file,text,next,diff});
}
async function apply(plan,undo=false){
  const {folder,file,text,next}=plan;
  const expected=undo?next:text;
  const current=await readSource(folder,file);
  if(current.text!==expected)throw Error('changed');
  const temp=path.join(path.dirname(file),'.dotty-'+randomUUID()+'.tmp');
  const handle=await fs.open(temp,'wx',current.mode);
  try{
    try{await handle.writeFile(undo?text:next);await handle.sync();}
    finally{await handle.close();}
    if((await readSource(folder,file)).text!==expected)throw Error('changed');
    await fs.rename(temp,file);
  }catch(error){await fs.unlink(temp).catch(()=>{});throw error;}
}
function argumentsFor(file){
  const limit='--max-old-space-size=64';
  switch(path.extname(file).toLowerCase()){
    case '.json':case '.ts':
      return Object.freeze([limit,'--no-warnings',path.join(__dirname,'parse-input.cjs'),path.extname(file).slice(1).toLowerCase()]);
    case '.mjs':return Object.freeze([limit,'--input-type=module','--check','-']);
    case '.cjs':case '.js':return Object.freeze([limit,'--check','-']);
    default:throw Error('format');
  }
}
function undoStack(){
  const changes=[];
  return {
    latest:()=>changes.at(-1),
    clear:()=>{changes.length=0;},
    record(plan){
      if(changes.length&&plan.folder!==changes.at(-1).folder)changes.length=0;
      changes.push(plan);
      if(changes.length>5)changes.shift();
    },
    async revert(plan){
      if(!plan||plan!==changes.at(-1))throw Error('changed');
      await apply(plan,true);
      changes.pop();
    }
  };
}
async function runCheck(folder,file,approve,signal){
  const {text}=await readSource(folder,file);
  const args=argumentsFor(file);
  if(!await approve({exe:process.execPath,args,folder,file})||signal.aborted)return null;
  if((await readSource(folder,file)).text!==text)throw Error('changed');
  const start=Date.now();
  const env={ELECTRON_RUN_AS_NODE:'1'};
  if(process.env.SystemRoot)env.SystemRoot=process.env.SystemRoot;
  return new Promise((resolve,reject)=>{
    const child=spawn(process.execPath,args,{cwd:folder,env,shell:false,windowsHide:true,timeout:12000,signal});
    const result={stdout:'',stderr:''};
    for(const key of ['stdout','stderr'])child[key].on('data',data=>{
      result[key]=(result[key]+data.toString()).slice(0,2048);
    });
    child.on('error',reject);
    child.stdin.on('error',()=>{});
    child.stdin.end(text);
    child.on('close',(exitCode,termination)=>{
      for(const key of ['stdout','stderr'])result[key]=result[key].replace(/[\x00-\x08\x0b-\x1f\u202a-\u202e\u2066-\u2069]/gu,' ');
      resolve({...result,exitCode,termination,ms:Date.now()-start});
    });
  });
}
module.exports={patchSpec,review,apply,runCheck,undoStack};
