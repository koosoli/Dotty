'use strict';
// Candidate for explicitly approved local PNG copy/crop only. No startup load,
// no persistent codec process, no generic preview/attachment path.
const fs=require('node:fs'),path=require('node:path'),crypto=require('node:crypto');
const PIXELS=1000000,MAX_INPUT=4000000,MAX_CHUNKS=512,MAX_OUTPUT=4065536;
const WORKER_SHA='5fae9a14716b1a653ba9ebb84fa2d8fa6e62fc2d9d4547d439a13e1c24a9bd5c';
function compatible(data){
  if(!Buffer.isBuffer(data)||data.length<57||data.length>MAX_INPUT||
    data.subarray(0,16).toString('hex')!=='89504e470d0a1a0a0000000d49484452')return null;
  const w=data.readUInt32BE(16),h=data.readUInt32BE(20);
  if(!w||!h||w>2048||h>2048||w*h>PIXELS||
    data[24]!==8||data[25]!==2||data[26]!==0||data[27]!==0||data[28]!==0)return null;
  let p=33,n=1,idat=0;
  while(p+12<=data.length&&n++<MAX_CHUNKS){
    const len=data.readUInt32BE(p),tag=data.readUInt32BE(p+4);
    if(len>data.length-p-12)return null;
    if(tag===0x49444154){if(!len)return null;idat++;}
    else if(tag===0x49454e44)return len===0&&idat>0&&p+12===data.length?{width:w,height:h}:null;
    else return null;
    p+=12+len;
  }
  return null;
}
// No CRC shortcut: native gate repeats this structural check and verifies CRCs,
// then the pinned official PNG decoder validates the raster.
function sameIdentity(a,b){
  return a.isFile()&&b.isFile()&&a.dev===b.dev&&a.ino===b.ino&&a.size===b.size&&
    a.mtimeMs===b.mtimeMs&&a.ctimeMs===b.ctimeMs;
}
async function encode(data,area){
  if(process.platform!=='win32')return null;
  const dir=await fs.promises.realpath(__dirname);
  const executable=path.join(dir,'dotty-opaque-worker.exe');
  const start=await fs.promises.lstat(executable);
  if(!start.isFile()||start.size!==619008)return null;
  if((await fs.promises.realpath(executable)).toLowerCase()!==executable.toLowerCase())return null;
  const handle=await fs.promises.open(executable,'r');
  try{
    const first=await handle.stat();
    if(!sameIdentity(start,first))return null;
    const bytes=Buffer.alloc(first.size);
    for(let offset=0;offset<bytes.length;){
      const {bytesRead}=await handle.read(bytes,offset,bytes.length-offset,offset);
      if(!bytesRead)return null;
      offset+=bytesRead;
    }
    const last=await handle.stat();
    if(!sameIdentity(first,last)||crypto.createHash('sha256').update(bytes).digest('hex')!==WORKER_SHA)return null;
  }finally{await handle.close();}
  // Last identity + canonical path checks directly before spawn. This rejects
  // stale/mismatched/reparse-redirected helpers; not a protection against
  // an attacker who can rewrite the host installation itself.
  if((await fs.promises.realpath(executable)).toLowerCase()!==executable.toLowerCase()||
    !sameIdentity(start,await fs.promises.lstat(executable)))return null;
  const header=Buffer.alloc(16);
  header.writeUInt32BE(area.x,0);header.writeUInt32BE(area.y,4);
  header.writeUInt32BE(area.width,8);header.writeUInt32BE(area.height,12);
  const cap=Math.min(MAX_OUTPUT,area.width*area.height*4+65536);
  // One bounded child per approved conversion. A timeout or protocol violation
  // terminates it without blocking the main Electron event loop.
  return new Promise(resolve=>{
    const child=require('node:child_process').spawn(executable,[],{
      shell:false,windowsHide:true,stdio:['pipe','pipe','pipe'],
      cwd:dir,env:{SystemRoot:process.env.SystemRoot||'C:\\Windows',WINDIR:process.env.WINDIR||'C:\\Windows'}
    });
    let settled=false,length=0,stderrLength=0;
    const chunks=[];
    const timer=setTimeout(()=>finish(null,true),2000);
    function finish(output,terminate=false){
      if(settled)return;
      settled=true;clearTimeout(timer);
      if(terminate){try{child.kill();}catch{}}
      resolve(output);
    }
    child.on('error',()=>finish(null,true));
    child.stdin.on('error',()=>finish(null,true));
    child.stdout.on('error',()=>finish(null,true));
    child.stderr.on('error',()=>finish(null,true));
    child.stdout.on('data',chunk=>{
      if(settled)return;
      length+=chunk.length;
      if(length>cap){finish(null,true);return;}
      chunks.push(chunk);
    });
    child.stderr.on('data',chunk=>{
      if(settled)return;
      stderrLength+=chunk.length;
      if(stderrLength>65536)finish(null,true);
    });
    child.on('close',(code,signal)=>{
      if(settled)return;
      finish(code===0&&signal===null&&length>0?Buffer.concat(chunks,length):null);
    });
    child.stdin.end(Buffer.concat([header,data]));
  });
}

async function tryOpaquePng(nativeImage,data,area,reference,allowSmallOrLowEntropy=false){
  try{
    const size=compatible(data);
    if(!size||!area||!reference)return null;
    const {x,y,width,height}=area;
    if(![x,y,width,height].every(Number.isInteger)||x<0||y<0||width<1||height<1||
      x+width>size.width||y+height>size.height)return null;
    // Loading/compiling an extra module is not worthwhile for tiny or highly
    // compressible PNGs. This heuristic does not determine correctness.
    if(!allowSmallOrLowEntropy&&(width*height<262144||data.length<size.width*size.height))return null;
    const output=await encode(data,area);
    if(!output)return null;
    // Preserve existing source decode/crop validation and independently
    // require exact pixel equality for this actual selected image.
    const decoded=nativeImage.createFromBuffer(output);
    if(decoded.isEmpty()||decoded.getSize().width!==width||decoded.getSize().height!==height)return null;
    if(reference.isEmpty()||reference.getSize().width!==width||reference.getSize().height!==height)return null;
    if(!decoded.toBitmap().equals(reference.toBitmap()))return null;
    return output;
  }catch{return null;}
}
module.exports={tryOpaquePng,compatible};
