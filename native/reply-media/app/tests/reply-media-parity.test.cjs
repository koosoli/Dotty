'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),zlib=require('node:zlib');
const fs=require('node:fs'),path=require('node:path');
const adapter=require('../reply-media.cjs'),{loadCore}=require('../core.cjs');
const prefix='data:image/png;base64,',gate=[2,1,14,2,1,14,1,1];
function chunk(tag,bytes=Buffer.alloc(0)){
 const data=Buffer.concat([Buffer.from(tag,'ascii'),bytes]),out=Buffer.alloc(data.length+8);
 out.writeUInt32BE(bytes.length);data.copy(out,4);out.writeUInt32BE(zlib.crc32(data),data.length+4);return out;
}
function png(w=1280,h=720,extras=[]){
 const hdr=Buffer.alloc(13);hdr.writeUInt32BE(w);hdr.writeUInt32BE(h,4);hdr[8]=8;hdr[9]=6;
 return Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',hdr),...extras,chunk('IDAT'),chunk('IEND')]);
}
const dataUrl=b=>prefix+b.toString('base64');
function reference(value,g=gate){
 if(g.length!==8||g[0]===0||g[1]===0||g[2]!==14||g[0]!==g[3]||g[1]!==g[4]||g[2]!==g[5]||g[6]!==1||g[7]!==1)return null;
 if(!adapter.envelopeReference(value))return null;
 const encoded=value.slice(prefix.length);
 if(!encoded||encoded.length%4)return null;
 const bytes=Buffer.from(encoded,'base64');
 if(bytes.toString('base64')!==encoded||bytes.length<45||bytes.length>6000000||bytes.subarray(0,8).toString('hex')!=='89504e470d0a1a0a')return null;
 let pos=8,n=0,width=0,height=0,idat=false;
 while(pos+12<=bytes.length&&++n<=4096){
  const count=bytes.readUInt32BE(pos),tag=bytes.readUInt32BE(pos+4);
  if(count>bytes.length-pos-12||zlib.crc32(bytes.subarray(pos+4,pos+8+count))!==bytes.readUInt32BE(pos+8+count))return null;
  if(n===1){if(tag!==0x49484452||count!==13)return null;width=bytes.readUInt32BE(pos+8);height=bytes.readUInt32BE(pos+12);if(!width||!height||width>1280||height>1280)return null;}
  else if(tag===0x49484452)return null;
  if(tag===0x49444154)idat=true;pos+=12+count;
  if(tag===0x49454e44)return count===0&&idat&&pos===bytes.length?{width,height,bytes}:null;
 }
 return null;
}
test('reply envelope acceptance remains permissive in Electron, strict native bridge matches canonical bytes and gate',()=>{
 assert.equal(typeof loadCore().dotty_reply_media_decode,'function');
 for(const url of [prefix,prefix+'AB==',prefix+'@@@@',prefix+'🙂'])assert.equal(adapter.envelopeReference(url),true);
 const fixtures=[dataUrl(png()),dataUrl(png(1,1)),dataUrl(png(1280,1280)),dataUrl(png(1281,1)),dataUrl(png(0,1)),
  dataUrl(png(1,1,[chunk('iCCP',Buffer.from([1,2,3]))])),dataUrl(png(1,1,[chunk('IHDR',Buffer.alloc(13))])),
  dataUrl(png(1,1,Array(4093).fill(chunk('tEXt')))),dataUrl(png(1,1,Array(4094).fill(chunk('tEXt')))),
  dataUrl(png(1,1,[chunk('tEXt',Buffer.alloc(5999900))])),
  dataUrl(png(1,1,[chunk('tEXt',Buffer.alloc(6000000))])),
  prefix,prefix+'AB==',prefix+'AAAA',prefix+'AA=A',prefix+'AA\r\n',prefix+'____',prefix+'🙂',null,'https://example.invalid'];
 const valid=png();
 for(const x of [0,4,8,12,16,24,29,32,33,40,valid.length-1]){
  const b=Buffer.from(valid);b[x]^=1;fixtures.push(dataUrl(b));
 }
 fixtures.push(dataUrl(Buffer.concat([valid,Buffer.from([0])])),dataUrl(valid.subarray(0,-1)),dataUrl(valid).replace(/=/g,''));
 for(const value of fixtures)assert.deepEqual(adapter.strictDecode(value,gate),reference(value),String(value).slice(0,60));
 for(let i=0;i<8;i++){const bad=gate.slice();bad[i]++;assert.equal(adapter.strictDecode(dataUrl(valid),bad),null);}
});
test('native thumbnail scale exact IEEE-754 order and bounded geometry',()=>{
 const e=loadCore();assert.equal(typeof e.dotty_reply_media_scale,'function');
 let count=0;
 for(let w=64;w<=8192;w+=19)for(let h=64;h<=8192;h+=23){
  const ref=adapter.scaleReference(w,h),v=e.dotty_reply_media_scale(BigInt(w),BigInt(h));
  assert.equal(v,ref?BigInt(ref.width)*65536n+BigInt(ref.height):0n);count++;
 }
 for(const max of [1281,2560,3840,5120,6400,7680,8192])for(let n=64;n<=max;n++){
  for(const [w,h] of [[n,max],[max,n]]){
   const ref=adapter.scaleReference(w,h),v=e.dotty_reply_media_scale(BigInt(w),BigInt(h));
   assert.equal(v,ref?BigInt(ref.width)*65536n+BigInt(ref.height):0n);count++;
  }
 }
 console.log('Exact scale comparisons',count);
});
module.exports={reference,dataUrl,png,gate};
