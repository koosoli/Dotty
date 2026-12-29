'use strict';
const {loadCore,transientCore}=require('./core.cjs');
const PREFIX='data:image/png;base64,',URL_LIMIT=8000000,BYTE_LIMIT=6000000;
function envelopeReference(value){
 return typeof value==='string'&&value.startsWith(PREFIX)&&value.length<=URL_LIMIT;
}
function scaleReference(w,h){
 if(![w,h].every(Number.isSafeInteger)||w<64||h<64||w>8192||h>8192||w*h>12000000)return null;
 const scale=Math.min(1,1280/Math.max(w,h));
 return {width:Math.round(w*scale),height:Math.round(h*scale)};
}
function thumbnailDimensions(w,h){
 const ref=scaleReference(w,h);if(!ref)return null;
 try{
  const e=loadCore();if(typeof e.dotty_reply_media_scale==='function'){
   const v=e.dotty_reply_media_scale(BigInt(w),BigInt(h));
   const native={width:Number(v>>16n),height:Number(v&65535n)};
   if(native.width===ref.width&&native.height===ref.height)return native;
  }
 }catch{}
 return ref;
}
// Offline test/native host adapter only. Current Electron keeps the original
// URL acceptance and generation check without decoding a large buffer twice.
function strictDecode(url,gate){
 if(!envelopeReference(url)||!Array.isArray(gate)||gate.length!==8||
  gate.some(n=>!Number.isInteger(n)||n<0||n>0xffffffff)||!gate[0]||!gate[1]||gate[2]!==14||
  gate[0]!==gate[3]||gate[1]!==gate[4]||gate[2]!==gate[5]||gate[6]!==1||gate[7]!==1||
  url.length<=PREFIX.length||/[^\x00-\x7f]/.test(url))return null;
 const input=Buffer.from(url,'ascii'),capacity=Math.floor((url.length-PREFIX.length)/4)*3;
 if(capacity<45||capacity>BYTE_LIMIT)return null;
 let e,src=0,out=0,st=0;
 try{
  e=capacity+input.length>65536?transientCore():loadCore();
  if(typeof e.dotty_reply_media_decode!=='function')return null;
  src=e.blood_alloc(input.length,16)>>>0;out=e.blood_alloc(capacity,16)>>>0;st=e.blood_alloc(32,16)>>>0;
  if(!src||!out||!st)return null;
  new Uint8Array(e.memory.buffer,src,input.length).set(input);
  new Uint32Array(e.memory.buffer,st,8).set(gate);
  const result=e.dotty_reply_media_decode(st,8,src,input.length,out,capacity);
  if(!result)return null;
  const length=Number(result>>32n),width=Number((result>>16n)&65535n),height=Number(result&65535n);
  if(length<45||length>capacity||width<1||width>1280||height<1||height>1280)return null;
  return {width,height,bytes:Buffer.from(new Uint8Array(e.memory.buffer,out,length))};
 }catch{return null;}
 finally{try{if(src)e.blood_free(src,input.length);if(out)e.blood_free(out,capacity);if(st)e.blood_free(st,32);}catch{}}
}
module.exports={envelopeReference,scaleReference,thumbnailDimensions,strictDecode};
