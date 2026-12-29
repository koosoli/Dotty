'use strict';
const fs=require('node:fs'),vm=require('node:vm'),path=require('node:path');
const assert=require('node:assert/strict'),{performance}=require('node:perf_hooks');
const {raster}=require('../app/scene-raster.cjs');
// Same-realm Node execution of the unchanged original draw method.
const {draw}=require('../app/tests/scene-reference.cjs');
function sceneReference(objects,yaw,pitch){
  let pixels;
  const ctx={
    createImageData:(w,h)=>({data:new Uint8ClampedArray(w*h*4)}),
    putImageData:frame=>{pixels=frame.data;},
    beginPath(){},moveTo(){},lineTo(){},stroke(){},fillText(){}
  };
  draw({width:360,height:200,getContext:()=>ctx},objects,yaw,pitch);
  return Buffer.from(pixels);
}
const obj=(shape,at,size)=>({shape,at,size,label:shape});
const base=[
  [obj('cube',[0,0,0],1.5)],
  [obj('sphere',[0,0,0],1.5)],
  [obj('cylinder',[0,0,0],1.5)],
  [obj('cube',[0,0,0],2),obj('cube',[0,0,0],2)],
  [obj('sphere',[0,0,0],2),obj('sphere',[0,0,0],2)],
  [obj('cylinder',[0,0,0],2),obj('cylinder',[0,0,0],2)],
  [obj('cube',[-3,-3,-3],3),obj('sphere',[3,3,3],.5),obj('cylinder',[3,-3,3],3),obj('cube',[0,0,0],1)],
  [obj('sphere',[-.7,.3,0],1.2),obj('cube',[.3,0,.4],1.7),obj('cylinder',[0,-.8,0],2.2),obj('sphere',[.1,.4,.7],.5)]
];
function equal(objects,yaw,pitch){
 const expect=sceneReference(objects,yaw,pitch),value=raster(objects,yaw,pitch);
 assert.ok(value,'native frame unavailable');
 const bytes=Buffer.from(value);
 if(!bytes.equals(expect)){
  let diff=0,first;
  for(let i=0;i<bytes.length;i++)if(bytes[i]!==expect[i]){diff++;first??={i,xy:[Math.floor(i/4)%360,Math.floor(i/4/360)],channel:i%4,expect:expect[i],got:bytes[i]};}
  throw Error(JSON.stringify({yaw,pitch,objects,diff,first}));
 }
 return bytes.length;
}
let count=0,total=0;
for(const objects of base)for(const [yaw,pitch] of [[.6,.35],[0,0],[Math.PI/2,0],[.6,1.35],[.6,-1.35],[Math.PI,0]]){total+=equal(objects,yaw,pitch);count++;}
const seed=0x5ce1e;
let rng=seed;
function rand(){rng=(Math.imul(rng,1664525)+1013904223)>>>0;return rng/2**32;}
for(let k=0;k<12;k++){
 const objects=Array.from({length:1+Math.floor(rand()*4)},()=>obj(['cube','sphere','cylinder'][Math.floor(rand()*3)],[rand()*6-3,rand()*6-3,rand()*6-3],.5+rand()*2.5));
 total+=equal(objects,rand()*Math.PI*2-Math.PI,rand()*2.7-1.35);count++;
}
// Malformed renderer inputs and explicit native-missing fallback.
for(const [objects,yaw,pitch] of [
 [[],0,0],[Array(5).fill(base[0][0]),0,0],[base[0],Infinity,0],[base[0],0,NaN],[base[0],0,1.36],
 [[obj('bad',[0,0,0],1)],0,0],[[obj('cube',[0,0,4],1)],0,0],[[obj('cube',[0,0,0],.49)],0,0],
 [[obj('cube',[0,NaN,0],1)],0,0],[[obj('cube',[0,0],1)],0,0]
])assert.equal(raster(objects,yaw,pitch),null);
assert.equal(raster(base[0],0,0,()=>({})),null);
console.log('Parity',count,'frames',total,'exact RGBA bytes; malformed input and fallback passed.');
const samples=base.slice(6);
for(let i=0;i<2;i++)for(const o of samples){sceneReference(o,.6,.35);raster(o,.6,.35);}
const a=[],b=[];
for(let rep=0;rep<7;rep++){
 const run=(f,list)=>{const t=performance.now();for(const o of samples)f(o,.6,.35);list.push(performance.now()-t);};
 if(rep%2){run(raster,b);run(sceneReference,a);}else{run(sceneReference,a);run(raster,b);}
}
const med=x=>x.sort((x,y)=>x-y)[3];
const js=med(a)/samples.length,native=med(b)/samples.length;
console.log(JSON.stringify({node:process.version,framesPerRepeat:samples.length,medianJsMsPerFrame:js,medianBloodMsPerFrame:native,ratio:native/js,wasmBytes:fs.statSync(path.join(__dirname,'../app/dotty-core.wasm')).size}));
