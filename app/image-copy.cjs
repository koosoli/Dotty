'use strict';
const fs=require('node:fs/promises');

const reference=require('./image-metrics-reference.cjs');
const {loadCore,transientCore}=require('./core.cjs');
function dimensions(data){
 if(!Buffer.isBuffer(data)||data.length<33||data.length>12000000)throw Error('size');
 // PNG only requires 33 header bytes after validating the original file length.
 // Keep small header reads in the existing core; large JPEGs use a temporary
 // instance so selected files cannot permanently grow the resident WASM memory.
 const input=data[0]===137?data.subarray(0,33):data;
 let e;try{e=input.length<=65536?loadCore():transientCore();}catch{return reference.dimensions(data);}
 if(typeof e.dotty_image_dimensions!=='function')return reference.dimensions(data);
 let result,ptr=0;
 try{ptr=e.blood_alloc(input.length,16)>>>0;if(!ptr)throw Error('allocation');new Uint8Array(e.memory.buffer,ptr,input.length).set(input);result=e.dotty_image_dimensions(ptr,input.length);}
 catch{return reference.dimensions(data);}
 finally{if(ptr)e.blood_free(ptr,input.length);}
 if(result===0n)throw Error('dimensions');
 return{width:Number(result>>32n),height:Number(result&0xffffffffn)};
}
function bounds({width,height},mode){
 if(![width,height].every(n=>Number.isInteger(n)&&n>0&&n<=8192)||width*height>12000000)throw Error('bounds');
 const id=mode==='full'?0:mode==='square'?1:mode==='wide'?2:-1;if(id<0)throw Error('crop');
 let e;try{e=loadCore();}catch{return reference.bounds({width,height},mode);}
 if(typeof e.dotty_image_crop!=='function')return reference.bounds({width,height},mode);
 const result=e.dotty_image_crop(BigInt(width),BigInt(height),id);
 if(result===0n)throw Error('crop');
 const mask=65535n;return{x:Number((result>>48n)&mask),y:Number((result>>32n)&mask),width:Number((result>>16n)&mask),height:Number(result&mask)};
}

async function readImage(file){
  if(!/\.(png|jpe?g)$/i.test(file)||/^[/\\]{2}/.test(file)||file.slice(2).includes(':'))throw Error('path');
  const stat=await fs.lstat(file);
  if(!stat.isFile()||stat.size>12000000||await fs.realpath(file)!==file)throw Error('size');
  const handle=await fs.open(file,'r');
  try{
    const current=await handle.stat();
    if(current.ino!==stat.ino||current.dev!==stat.dev||current.size!==stat.size)throw Error('changed');
    const data=Buffer.alloc(stat.size);
    if((await handle.read(data,0,data.length,0)).bytesRead!==data.length)throw Error('read');
    return data;
  }finally{await handle.close();}
}

function prepare(nativeImage,data,mode,maxEdge){
  const size=dimensions(data),area=bounds(size,mode);
  const image=nativeImage.createFromBuffer(data);
  if(image.isEmpty()||image.getSize().width!==size.width||image.getSize().height!==size.height)throw Error('decode');
  let result=mode==='full'?image:image.crop(area);
  if(result.isEmpty()||result.getSize().width!==area.width||result.getSize().height!==area.height)throw Error('crop');
  if(maxEdge!==undefined){
    if(![256,640,1280].includes(maxEdge))throw Error('edge');
    if(Math.max(area.width,area.height)>maxEdge){
      const scale=maxEdge/Math.max(area.width,area.height);
      result=result.resize({width:Math.max(1,Math.round(area.width*scale)),
        height:Math.max(1,Math.round(area.height*scale)),quality:'best'});
    }
  }
  return {result,area,resized:maxEdge!==undefined&&Math.max(area.width,area.height)>maxEdge};
}
function encodeReference(result,format){
  if(format==='png')return result.toPNG();
  if(format==='jpg')return result.toJPEG(90);
  throw Error('format');
}
function convert(nativeImage,data,mode,format,maxEdge){
  return encodeReference(prepare(nativeImage,data,mode,maxEdge).result,format);
}
// Internal approved-only API. Callers must complete explicit Save consent
// before invoking; previews and generic conversion retain the sync API.
async function convertApproved(nativeImage,data,mode,format,maxEdge){
  const {result,area,resized}=prepare(nativeImage,data,mode,maxEdge);
  if(format==='png'&&!resized){
    const output=await require('./opaque-png.cjs').tryOpaquePng(nativeImage,data,area,result);
    if(output)return output;
  }
  return encodeReference(result,format);
}
module.exports={dimensions,bounds,readImage,convert,convertApproved};
