function sceneRaster(objects,yaw,pitch){
  // Preserve exactly the legacy Math trig/hypot inputs to Blood, not a second
  // C++ floating-point implementation. Only a fixed numeric array crosses IPC.
  const shapes=['cube','sphere','cylinder'];
  if(!['reply','peek'].includes(document.body?.dataset.panel)||sceneBusy||!Array.isArray(objects)||objects.length<1||objects.length>4||!Number.isFinite(yaw)||!Number.isFinite(pitch)||Math.abs(pitch)>1.35||!objects.every(o=>o&&shapes.includes(o.shape)&&Array.isArray(o.at)&&o.at.length===3&&o.at.every(x=>Number.isFinite(x)&&Math.abs(x)<=3)&&Number.isFinite(o.size)&&o.size>=.5&&o.size<=3))return Promise.resolve(null);
  const extent=Math.max(...objects.map(o=>Math.hypot(...o.at)+o.size*.87));
  const params=[Math.sin(yaw),Math.cos(yaw),Math.sin(pitch),Math.cos(pitch),2.12*extent/200,...objects.flatMap(o=>[shapes.indexOf(o.shape),...o.at,o.size/2])];
  sceneBusy=true;return request('scene-raster',{params}).then(value=>{
   if(typeof value!=='string'||value.length!==384000||!/^[A-Za-z0-9+/]+$/.test(value))return null;
   try{const bytes=atob(value);if(bytes.length!==288000)return null;const out=new Uint8Array(bytes.length);for(let i=0;i<bytes.length;i++)out[i]=bytes.charCodeAt(i);return out;}catch{return null;}
  }).finally(()=>{sceneBusy=false;});
 }
