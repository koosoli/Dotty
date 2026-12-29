'use strict';
const {test}=require('node:test'),assert=require('node:assert/strict');
const fs=require('node:fs'),crypto=require('node:crypto'),cp=require('node:child_process'),{EventEmitter}=require('node:events');
const {compatible,tryOpaquePng}=require('../opaque-png.cjs');
const {convert,convertApproved}=require('../image-copy.cjs');
const chunk=(tag,bytes=Buffer.alloc(0))=>{const out=Buffer.alloc(bytes.length+12);out.writeUInt32BE(bytes.length);out.write(tag,4,'ascii');bytes.copy(out,8);return out;};
function png(w=640,h=480,extra=Buffer.alloc(0)){
 const hdr=Buffer.alloc(13);hdr.writeUInt32BE(w);hdr.writeUInt32BE(h,4);hdr[8]=8;hdr[9]=2;
 return Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',hdr),extra,chunk('IDAT',Buffer.alloc(w*h)),chunk('IEND')]);
}
test('opaque PNG structural gate accepts only simple bounded RGB8',()=>{
 const valid=png();assert.deepEqual(compatible(valid),{width:640,height:480});
 for(const data of [png(2049,10),png(1001,1000),png(640,480,chunk('gAMA',Buffer.alloc(4))),png(640,480,chunk('tRNS',Buffer.alloc(2))),Buffer.concat([valid,Buffer.from([1])]),valid.subarray(0,-1)])assert.equal(compatible(data),null);
 for(const offset of [24,25,26,27,28]){const data=Buffer.from(valid);data[offset]=99;assert.equal(compatible(data),null);}
});
const ref=Buffer.from('original');
const bitmap={isEmpty:()=>false,getSize:()=>({width:640,height:480}),toPNG:()=>ref,toJPEG:()=>ref,toBitmap:()=>ref};
const native={createFromBuffer:()=>({...bitmap,crop:()=>bitmap,resize:()=>bitmap})};
test('fallback preserves source validation, default sync encoder and actual resize',async()=>{
 assert.strictEqual(convert(native,png(),'full','png'),ref);
 assert.strictEqual(await convertApproved(native,png(),'full','png',256),ref);
 assert.strictEqual(await convertApproved(native,png(),'full','jpg'),ref);
 // Synthetic framed PNG has invalid CRC; installed worker rejects it.
 assert.strictEqual(await convertApproved(native,png(),'full','png'),ref);
 assert.equal(await tryOpaquePng(native,png(),{x:0,y:0,width:641,height:480},bitmap),null);
 await assert.rejects(convertApproved(native,png(),'full','png',7),/edge/);
});
test('approved worker is asynchronous, bounded and killed on timeout or output overflow',{skip:process.platform!=='win32'},async t=>{
 // Mock only child and artifact verification, never start an arbitrary binary.
 const stamp={isFile:()=>true,size:619008,dev:1,ino:2,mtimeMs:3,ctimeMs:4};
 let changed=false,redirect=false,reads=0;
 t.mock.method(fs.promises,'realpath',async file=>redirect&&file.endsWith('.exe')?file+'.redirect':file);
 t.mock.method(fs.promises,'lstat',async()=>({...stamp,ino:changed&&reads?999:stamp.ino}));
 t.mock.method(fs.promises,'open',async()=>({
   stat:async()=>stamp,read:async(buffer,offset,length)=>{reads++;buffer.fill(0,offset,offset+length);return{bytesRead:length};},
   close:async()=>{}
 }));
 t.mock.method(crypto,'createHash',()=>({update:()=>({digest:()=> '5fae9a14716b1a653ba9ebb84fa2d8fa6e62fc2d9d4547d439a13e1c24a9bd5c'})}));
 let action='timeout',kills=0,spawns=0;
 t.mock.method(cp,'spawn',(exe,args,opts)=>{
   assert.equal(args.length,0);assert.equal(opts.windowsHide,true);assert.equal(opts.shell,false);
   spawns++;
   const child=new EventEmitter();
   for(const name of ['stdin','stdout','stderr'])child[name]=new EventEmitter();
   child.kill=()=>{kills++;child.emit('close',null,'SIGTERM');return true;};
   child.stdin.end=bytes=>{
     assert.equal(bytes.length,16+png().length);
     if(action==='stdout')setImmediate(()=>child.stdout.emit('data',Buffer.alloc(640*480*4+65537)));
     if(action==='stderr')setImmediate(()=>child.stderr.emit('data',Buffer.alloc(65537)));
     if(action==='error')setImmediate(()=>child.emit('error',Error('child failed')));
     if(action==='ok')setImmediate(()=>{child.stdout.emit('data',Buffer.from('ok'));child.emit('close',0,null);});
   };
   return child;
 });
 let tick=false;
 const paused=convertApproved(native,png(),'full','png').then(output=>{assert.equal(tick,true);return output;});
 setImmediate(()=>{tick=true;});
 assert.strictEqual(await paused,ref);assert.equal(kills,1);
 for(const type of ['stdout','stderr','error']){action=type;assert.strictEqual(await convertApproved(native,png(),'full','png'),ref);}
 assert.equal(kills,4);
 action='ok';assert.deepEqual(await convertApproved(native,png(),'full','png'),Buffer.from('ok'));
 assert.equal(spawns,5);
 reads=0;changed=true;assert.strictEqual(await convertApproved(native,png(),'full','png'),ref);
 changed=false;redirect=true;assert.strictEqual(await convertApproved(native,png(),'full','png'),ref);
 assert.equal(spawns,5);
});
