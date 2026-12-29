'use strict';
const {test}=require('node:test'),assert=require('node:assert/strict');
const policy=require('../media-policy.cjs'),{loadCore}=require('../core.cjs');
const outcome=fn=>{try{return fn()}catch(e){return e.message}};
function header(w,h){const b=Buffer.alloc(33);Buffer.from('89504e470d0a1a0a0000000d49484452','hex').copy(b);b.writeUInt32BE(w,16);b.writeUInt32BE(h,20);return b;}
function direct(name,data,args){const e=loadCore(),p=e.blood_alloc(data.length,16)>>>0;assert.ok(p);try{new Uint8Array(e.memory.buffer,p,data.length).set(data);return e[name](p,data.length,...args);}finally{e.blood_free(p,data.length);}}
test('native PNG framing/dimensions preserve exact errors, only read header',()=>{
 const e=loadCore();assert.equal(typeof e.dotty_media_png_header,'function');
 const vals=[0,1,16,1280,1281,4096,8192,8193,0xffffffff];
 for(const w of vals)for(const h of vals){
  const b=header(w,h),ref=outcome(()=>policy.pngHeaderReference(b)),actual=outcome(()=>policy.pngHeader(b));
  assert.deepEqual(actual,ref);
  assert.equal(direct('dotty_media_png_header',b,[33n]),typeof ref==='object'?BigInt(w)*4294967296n+BigInt(h):1n);
 }
 for(let i=0;i<16;i++){const b=header(1280,720);b[i]^=1;assert.equal(outcome(()=>policy.pngHeader(b)),'png');assert.equal(direct('dotty_media_png_header',b,[33n]),0n);}
 for(const n of [0,32,33,12000000,12000001]){
  const b=Buffer.alloc(n);header(1280,720).copy(b);
  assert.deepEqual(outcome(()=>policy.pngHeader(b)),outcome(()=>policy.pngHeaderReference(b)));
 }
 const before=e.memory.buffer.byteLength;for(let i=0;i<50;i++)policy.pngHeader(header(8192,1000));assert.equal(e.memory.buffer.byteLength,before);
});
test('native capture rectangle exact safe integer limit',()=>{
 const e=loadCore();assert.equal(typeof e.dotty_media_capture_rect,'function');
 const values=[-1,0,31,32,33,1000,2000,2000000,Number.MAX_SAFE_INTEGER,Infinity,NaN,1.5];
 for(const x of values)for(const w of values)for(const h of values){
  const r={x,y:0,width:w,height:h};assert.equal(policy.captureRect(r),policy.captureRectReference(r));
 }
});
test('attachment limit and extension/MIME rules match both existing caller policies',()=>{
 assert.equal(typeof loadCore().dotty_media_attachment,'function');
 const names=['x','foo.jpg','photo.PNG','a.jpeg','a.gif','a.WEBP','a.bmp','a.tif','a.tiff','a.heic','a.HEIF','a.avif','a.svg','a.ICO','a.gz','a.png.zip','a.png ','A.é','a.ß','a.İ','薯.png','e\u0301.JPG','a.PNG\n','a.','x'.repeat(256),'a/b','..',' ',''];
 const types=['','IMAGE/PNG','image/png','image/','imAge/','images/','image','image\u0130','application/octet-stream',' IMAGE/PNG'];
 const sizes=[0,1,20971519,20971520,20971521,536870911,536870912,536870913,Number.MAX_SAFE_INTEGER];
 for(const name of names)for(const type of types)for(const size of sizes)for(const mode of [false,true])assert.equal(policy.attachmentAllowed(name,type,size,mode),policy.attachmentReference(name,type,size,mode),JSON.stringify({name,type,size,mode}));
 for(const name of ['x','photo.PNG','a.HEIC','a.tar.gz'])for(const type of ['','IMAGE/','image/','other'])for(const size of sizes)for(const mode of [false,true]){
  const b=Buffer.from(name+type.slice(0,6),'ascii'),out=direct('dotty_media_attachment',b,[BigInt(name.length),BigInt(size),mode?1:0]);
  assert.equal(out!==0,policy.attachmentReference(name,type,size,mode));
 }
});
