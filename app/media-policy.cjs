'use strict';
const {loadCore}=require('./core.cjs');
// Reference preserves the exact pre-port framing/dimension error distinction.
function pngHeaderReference(bytes){
 if(bytes.length<33||bytes.length>12000000||bytes.subarray(0,16).toString('hex')!=='89504e470d0a1a0a0000000d49484452')throw Error('png');
 const width=bytes.readUInt32BE(16),height=bytes.readUInt32BE(20);
 if(!width||!height||width>8192||height>8192||width*height>12000000)throw Error('dimensions');
 return {width,height};
}
function callBytes(symbol,bytes,args){
 let ptr=0,e;
 try{
  e=loadCore();if(typeof e[symbol]!=='function')return null;
  ptr=e.blood_alloc(bytes.length,16)>>>0;if(!ptr)return null;
  new Uint8Array(e.memory.buffer,ptr,bytes.length).set(bytes);
  return e[symbol](ptr,bytes.length,...args);
 }catch{return null;}
 finally{if(ptr)try{e.blood_free(ptr,bytes.length);}catch{}}
}
function pngHeader(bytes){
 if(!Buffer.isBuffer(bytes)||bytes.length<33||bytes.length>12000000)return pngHeaderReference(bytes);
 const result=callBytes('dotty_media_png_header',bytes.subarray(0,33),[BigInt(bytes.length)]);
 if(result===null)return pngHeaderReference(bytes);
 if(result===0n)throw Error('png');
 if(result===1n)throw Error('dimensions');
 return {width:Number(result>>32n),height:Number(result&0xffffffffn)};
}
function captureRectReference(r){
 return !!r&&['x','y','width','height'].every(k=>Number.isSafeInteger(r[k]))&&r.x>=0&&r.y>=0&&r.width>=32&&r.height>=32&&r.width*r.height<=2000000;
}
function captureRect(r){
 if(!r||!['x','y','width','height'].every(k=>Number.isSafeInteger(r[k])&&r[k]>=0))return false;
 try{
  const e=loadCore();if(typeof e.dotty_media_capture_rect==='function'){const native=e.dotty_media_capture_rect(BigInt(r.x),BigInt(r.y),BigInt(r.width),BigInt(r.height))===1;const reference=captureRectReference(r);return native===reference?native:reference;}
 }catch{}
 return captureRectReference(r);
}
// Keep Unicode normalization, locale-dependent names and MIME conversion in
// the host. Native ASCII path is bounded to 261 bytes; no file content/path.
function attachmentReference(name,type,size,chooser=false){
 const image=chooser?/\.(png|jpe?g|gif|webp|bmp|tiff?)$/i.test(name):
   /^image\//i.test(type)||/\.(?:png|jpe?g|gif|webp|bmp|tiff?|heic|heif|avif|svg|ico)$/i.test(name);
 return size<=(image?20:512)*1024*1024;
}
function attachmentAllowed(name,type,size,chooser=false){
 // Conservatively delegate only common ASCII names. In bridge mode upstream
 // filename checks stay in place; chooser has subtly different existing semantics.
 if(typeof name!=='string'||!Number.isSafeInteger(size)||size<0||name.length<1||name.length>255||
   !/^[\x20-\x7e]+$/.test(name)||/[\\/]/.test(name)||!name.trim()||name==='.'||name==='..')return attachmentReference(name,type,size,chooser);
 const prefix=type.slice(0,6);
 if(!/^[\x00-\x7f]*$/.test(prefix))return attachmentReference(name,type,size,chooser);
 const result=callBytes('dotty_media_attachment',Buffer.from(name+prefix,'ascii'),[BigInt(name.length),BigInt(size),chooser?1:0]);
 const reference=attachmentReference(name,type,size,chooser);
 const native=result===1||result===2;
 return result===null||native!==reference?reference:native;
}
module.exports={pngHeader,pngHeaderReference,captureRect,captureRectReference,attachmentAllowed,attachmentReference};
