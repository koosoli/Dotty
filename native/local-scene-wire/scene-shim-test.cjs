const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict'),path=require('node:path');
const repo=path.resolve(__dirname,'../..');const {raster}=require(path.join(repo,'app/scene-raster.cjs'));
const cases=[];let calls=0,sceneBusy=false;
const ctx={Promise,Math,Array,Number,Uint8Array,atob,document:{body:{dataset:{panel:'reply'}}},request:async(op,args)=>{assert.equal(op,'scene-raster');calls++;cases.push(args.params);return Buffer.alloc(288000,133).toString('base64');},sceneBusy};
vm.createContext(ctx);vm.runInContext(fs.readFileSync(path.join(__dirname,'scene-raster-shim.js'),'utf8'),ctx);
(async()=>{
 for(let k=0;k<25;k++){
  const objects=Array.from({length:1+k%4},(_,j)=>({shape:['cube','sphere','cylinder'][(k+j)%3],at:[Math.sin(k+j)*3,Math.cos(k-j)*3,(k%7)-3],size:.5+(k%11)*.25}));
  const yaw=k*.177,pitch=(k-12)*.11;
  let expected;
  const memory={buffer:new ArrayBuffer(300000)};let alloc=0;
  const oracle={memory,blood_alloc(){return ++alloc===1?16:1000;},blood_free(){},dotty_scene_raster(src,n,dst,l){expected=[...new Float64Array(memory.buffer,src,n)];new Uint8Array(memory.buffer,dst,l).fill(133);return l;}};
  const old=raster(objects,yaw,pitch,()=>oracle),next=await ctx.sceneRaster(objects,yaw,pitch);
  assert.deepEqual([...cases.at(-1)],expected);assert.equal(Buffer.compare(Buffer.from(old),Buffer.from(next)),0);
 }
 for(const a of [[[],0,0],[[{shape:'invalid',at:[0,0,0],size:1}],0,0],[[{shape:'cube',at:[0,0,4],size:1}],0,0],[[{shape:'cube',at:[0,0,0],size:1}],0,1.36]]){const before=calls;assert.equal(await ctx.sceneRaster(...a),null);assert.equal(calls,before);}
 const objects=[{shape:'sphere',at:[0,0,0],size:1}];ctx.document.body.dataset.panel='settings';assert.equal(await ctx.sceneRaster(objects,0,0),null);ctx.document.body.dataset.panel='peek';
 const prev=ctx.request;ctx.request=async()=> 'a'.repeat(384000);assert.equal((await ctx.sceneRaster(objects,0,0)).length,288000);ctx.request=async()=> 'x';assert.equal(await ctx.sceneRaster(objects,0,0),null);
 let release;ctx.request=()=>new Promise(r=>release=r);const running=ctx.sceneRaster(objects,0,0);assert.equal(await ctx.sceneRaster(objects,0,0),null);release(null);assert.equal(await running,null);ctx.request=prev;
 console.log(JSON.stringify({cases,calls,passed:33}));
})().catch(e=>{console.error(e);process.exitCode=1;});
