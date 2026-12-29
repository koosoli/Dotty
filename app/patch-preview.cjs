'use strict';
const {loadCore,transientCore}=require('./core.cjs');
const reference=require('./patch-preview-reference.cjs');
const errors=['','', 'mixed','ambiguous','partial line','size'];

function nativePreview(text,relative,spec,{forceShared=false,getCore}={}){
 const values=[text,spec.before,spec.after,relative];
 if(values.some(v=>typeof v!=='string'||!v.isWellFormed()))return null;
 const parts=values.map(v=>Buffer.from(v,'utf8'));
 if(parts[0].length>262144||!parts[1].length||parts[1].length>2700||parts[2].length>2700||!parts[3].length||parts[3].length>12000)return null;
 const inputSize=16+parts.reduce((s,p)=>s+p.length,0);
 const cap=Math.min(290000,8+parts[0].length+2*parts[2].length+parts[3].length+4*(parts[1].length+parts[2].length)+64);
 let e,src=0,dst=0,status,next,diff;
 try{
  e=getCore?getCore():(forceShared||inputSize+cap<=32768)?loadCore():transientCore();
  if(typeof e.dotty_patch_preview!=='function')return null;
  src=e.blood_alloc(inputSize,16)>>>0;dst=e.blood_alloc(cap,16)>>>0;
  if(!src||!dst)return null;
  const input=Buffer.from(e.memory.buffer,src,inputSize);
  let at=16;
  for(let i=0;i<parts.length;i++){
    input.writeUInt32LE(parts[i].length,4*i);parts[i].copy(input,at);at+=parts[i].length;
  }
  status=e.dotty_patch_preview(src,inputSize,dst,cap)>>>0;
  if(status===1){
    const out=Buffer.from(e.memory.buffer,dst,cap),nextLen=out.readUInt32LE(0),diffLen=out.readUInt32LE(4);
    if(nextLen>262144||nextLen+diffLen+8>cap)return null;
    next=new TextDecoder('utf-8',{fatal:true,ignoreBOM:true}).decode(out.subarray(8,8+nextLen));
    diff=new TextDecoder('utf-8',{fatal:true,ignoreBOM:true}).decode(out.subarray(8+nextLen,8+nextLen+diffLen));
  }
 }catch{return null;}
 finally{try{if(dst)e.blood_free(dst,cap);if(src)e.blood_free(src,inputSize);}catch{}}
 if(errors[status])throw Error(errors[status]);
 return status===1?{next,diff}:null;
}
// This is a feasibility wrapper. Original readSource/path identity, patchSpec,
// review approval, exact reread and apply/undo logic stay on the host.
function preview(text,relative,spec,options){return nativePreview(text,relative,spec,options)??reference.preview(text,relative,spec);}
module.exports={preview,nativePreview};
