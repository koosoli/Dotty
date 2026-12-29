'use strict';
const appSource=require('node:path').resolve(process.env.DOTTY_NATIVE_APP_DIR||require('node:path').join(__dirname,'../../../app'));

const test=require('node:test'),assert=require('node:assert/strict'),vm=require('node:vm');
const {script}=require(require('node:path').join(appSource,'reply-image.cjs'));
const route='https://chatgpt.com/dots/abcdefghijk';
function image({url=route,self=false,id='a',hidden=false,count=1,blocked=false,width=512,attachment=false,rectOnly=false,covered=false,dataUrl="fixture"}={}){
 const element={getClientRects:()=>[1],closest:()=>null};
 const button={getAttribute:k=>k==='aria-label'?'Test.png ausklappen':null};
 const img={...element,complete:true,naturalWidth:width,naturalHeight:512,clientWidth:128,clientHeight:128,alt:'Test.png',closest:q=>hidden?true:q==='button'&&attachment?button:null,getBoundingClientRect:()=>({x:10,y:15,right:138,bottom:143})};
 const row={...element,getAttribute:()=>id,classList:{contains:()=>self},querySelectorAll:q=>(attachment?q==='button img':q==='.message-text img')?Array.from({length:count},(_,i)=>i?{...img}:img):[]};
 const root={...element,querySelectorAll:()=>[row]};
 const document={querySelectorAll:()=>[root],elementFromPoint:()=>covered?button:img,createElement:()=>({
   getContext:()=>({drawImage(){}}),toDataURL:()=>{if(blocked)throw Error();return dataUrl;}
 })};
 return vm.runInNewContext(script(route,'a',rectOnly),{URL,location:{href:url},document,innerWidth:500,innerHeight:500,getComputedStyle:()=>({visibility:'visible',opacity:'1'})});
}
test('only exact latest displayed assistant pixels',()=>{
 assert.equal(image(),'fixture');
 for(const opt of [{url:route+'z'},{self:true},{id:'b'},{hidden:true},{count:2},{count:0},{blocked:true},{width:9999}])
   assert.equal(image(opt),null);
});

test('single original image attachment is recognized; explicit capture requires exact non-occluded bounds',()=>{
 assert.equal(image({attachment:true}),'fixture');
 assert.deepEqual(JSON.parse(JSON.stringify(image({attachment:true,rectOnly:true}))),{x:10,y:15,width:128,height:128});
 assert.equal(image({attachment:true,rectOnly:true,covered:true}),null);
});

test('native rect and bounded PNG wire consume actual DOM candidate fixtures',()=>{
 const {spawnSync}=require('node:child_process'),path=require('node:path'),zlib=require('node:zlib');
 const run=(mode,value)=>spawnSync(path.join(process.env.DOTTY_NATIVE_FIXTURE_DIR||path.join(__dirname,'..'),'transport-fixture.exe'),[mode],{input:JSON.stringify(value),encoding:'utf8',windowsHide:true});
 const rect=image({attachment:true,rectOnly:true});const r=run('rect',rect);assert.equal(r.status,0);assert.deepEqual(JSON.parse(r.stdout),[10,15,128,128]);
 assert.notEqual(run('rect',image({attachment:true,rectOnly:true,covered:true})).status,0);
 function png(width=1){
  const chunk=(type,data)=>{const t=Buffer.from(type),len=Buffer.alloc(4),crc=Buffer.alloc(4);len.writeUInt32BE(data.length);crc.writeUInt32BE(zlib.crc32(Buffer.concat([t,data])));return Buffer.concat([len,t,data,crc]);};
  const hdr=Buffer.alloc(13);hdr.writeUInt32BE(width);hdr.writeUInt32BE(1,4);hdr[8]=8;hdr[9]=6;
  return Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',hdr),chunk('IDAT',zlib.deflateSync(Buffer.from([0,255,0,0,255]))),chunk('IEND',Buffer.alloc(0))]);
 }
 const bytes=png();const dataUrl='data:image/png;base64,'+bytes.toString('base64');
 const p=run('png',image({dataUrl}));assert.equal(p.status,0);assert.deepEqual(JSON.parse(p.stdout),[1,1,bytes.length]);
 assert.notEqual(run('png',image({dataUrl,blocked:true})).status,0);
 assert.notEqual(run('png',image({dataUrl:'data:image/png;base64,'+png(1281).toString('base64')})).status,0);
 const broken=Buffer.from(bytes);broken[broken.length-1]^=1;assert.notEqual(run('png',image({dataUrl:'data:image/png;base64,'+broken.toString('base64')})).status,0);
 assert.notEqual(run('png','data:image/png;base64,'+Buffer.concat([bytes,Buffer.from([1])]).toString('base64')).status,0);
});
