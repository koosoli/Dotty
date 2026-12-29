'use strict';
// A single frame in/out, no per-pixel IPC or external data. Instantiate a
// temporary core so this feature cannot permanently enlarge the resident heap.
const {transientCore}=require('./core.cjs');
function raster(objects,yaw,pitch,getCore=transientCore){
  if(!Array.isArray(objects)||objects.length<1||objects.length>4||
     !Number.isFinite(yaw)||!Number.isFinite(pitch)||Math.abs(pitch)>1.35)return null;
  const shapes=['cube','sphere','cylinder'];
  // No paths, labels, code, chat content or arbitrary dimensions enter WASM.
  if(!objects.every(o=>o&&shapes.includes(o.shape)&&Array.isArray(o.at)&&o.at.length===3&&
    o.at.every(x=>Number.isFinite(x)&&Math.abs(x)<=3)&&Number.isFinite(o.size)&&o.size>=.5&&o.size<=3))return null;
  const s=Math.sin(yaw),c=Math.cos(yaw),u=Math.sin(pitch),v=Math.cos(pitch);
  const extent=Math.max(...objects.map(o=>Math.hypot(...o.at)+o.size*.87));
  const params=Float64Array.from([s,c,u,v,2.12*extent/200,...objects.flatMap(o=>[
    shapes.indexOf(o.shape),...o.at,o.size/2
  ])]);
  let src=0,dst=0,e;
  const length=360*200*4;
  try{
    e=getCore();
    if(typeof e.dotty_scene_raster!=='function')return null;
    src=e.blood_alloc(params.byteLength,16)>>>0;
    dst=e.blood_alloc(length,16)>>>0;
    if(!src||!dst)return null;
    new Float64Array(e.memory.buffer,src,params.length).set(params);
    const n=Number(e.dotty_scene_raster(src,params.length,dst,length));
    return n===length?new Uint8Array(e.memory.buffer,dst,length).slice():null;
  }catch{return null;}
  finally{
    try{if(dst)e.blood_free(dst,length);if(src)e.blood_free(src,params.byteLength);}catch{}
  }
}
module.exports={raster};
