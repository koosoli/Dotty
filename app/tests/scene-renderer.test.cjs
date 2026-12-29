'use strict';
const fs=require('node:fs'),vm=require('node:vm'),path=require('node:path');
const assert=require('node:assert/strict'),{test}=require('node:test');
const {draw:reference}=require('./scene-reference.cjs');
const {raster}=require('../scene-raster.cjs');

const objects=[
 {shape:'cube',at:[-.6,.2,0],size:1.4,label:'Cube'},
 {shape:'sphere',at:[.2,0,.4],size:1.6,label:'Sphere'},
 {shape:'cylinder',at:[.7,-.4,0],size:1.8,label:'Cylinder'}
];
function context(canvas){
  return {
    createImageData:(w,h)=>({data:new Uint8ClampedArray(w*h*4)}),
    putImageData:frame=>{canvas.pixels=Buffer.from(frame.data);},
    beginPath(){},moveTo(){},lineTo(){},stroke(){},fillText(){}
  };
}
class Element{
  constructor(tag,root=false){this.tagName=tag;this.children=[];this.parent=null;this.dataset={};this.style={};this.root=root;this._text='';this.attrs={};}
  append(...items){for(const item of items){if(item instanceof Element){item.parent=this;this.children.push(item);}else this._text+=String(item);}}
  replaceChildren(...items){for(const child of this.children)child.parent=null;this.children=[];this._text='';this.append(...items);}
  get childElementCount(){return this.children.length;}
  get isConnected(){return this.root||!!this.parent?.isConnected;}
  set textContent(value){this.replaceChildren();this._text=String(value);}
  get textContent(){return this._text+this.children.map(c=>c.textContent).join('');}
  setAttribute(k,v){this.attrs[k]=String(v);}
  click(){this.onclick?.();}
  getContext(){return this.ctx??=context(this);}
}
const delay=ms=>new Promise(r=>setTimeout(r,ms));
async function waitFrame(canvas,after=0){
  let deadline=Date.now()+2500;
  while(Number(canvas.dataset.sceneFrame||0)<=after&&Date.now()<deadline)await delay(5);
  assert.ok(Number(canvas.dataset.sceneFrame||0)>after,'frame timed out');
}
function referenceBytes(yaw,pitch){
  const c=new Element('canvas');c.width=360;c.height=200;
  reference(c,objects,yaw,pitch);return c.pixels;
}
const modulePath=path.join(__dirname,'../dotty-core.wasm');
const mod=new WebAssembly.Module(fs.readFileSync(modulePath));
let nativeCalls=0,bridgeCalls=0,returnNull=false;
function instrumentedCore(){
  const e=new WebAssembly.Instance(mod,{}).exports;
  e.__wasm_call_ctors?.();
  return {...e,dotty_scene_raster(...args){nativeCalls++;return e.dotty_scene_raster(...args);}};
}
const doc={createElement:tag=>new Element(tag)};
const localApi={sceneRaster:(os,yaw,pitch)=>{
  bridgeCalls++;
  assert.equal(os.length,3);
  assert.deepEqual(Object.keys(os[0]).sort(),['at','shape','size']); // no labels/content
  return new Promise(resolve=>setImmediate(()=>resolve(returnNull?null:raster(os,yaw,pitch,instrumentedCore))));
}};
const src=fs.readFileSync(path.join(__dirname,'../scene.js'),'utf8');
const env={document:doc,window:{dotty:localApi},ArrayBuffer};
vm.runInNewContext(src+'\nglobalThis.mount=dottyScene;',env);
test('actual local 3D entry point makes one frame call, orbits, coalesces, closes and falls back',async()=>{
 const figure=new Element('figure',true);
 env.mount(figure,{title:'Fixture',objects},false);
 const [toggle,host]=figure.children;
 assert.equal(host.childElementCount,0);
 toggle.click();
 const [canvas,controls]=host.children;
 assert.equal(controls.children.length,5);
 await waitFrame(canvas);
 assert.equal(bridgeCalls,1);assert.equal(nativeCalls,1);
 assert.equal(canvas.dataset.sceneEngine,'blood');
 assert.deepEqual(canvas.pixels,referenceBytes(.6,.35));

 const compare=async(button,yaw,pitch)=>{
  const before=Number(canvas.dataset.sceneFrame),n=nativeCalls;
  controls.children[button].click();await waitFrame(canvas,before);
  assert.equal(nativeCalls,n+1);
  assert.equal(canvas.dataset.sceneEngine,'blood');
  assert.deepEqual(canvas.pixels,referenceBytes(yaw,pitch));
 };
 for(const [button,yaw,pitch] of [[0,.6-Math.PI/8,.35],[1,.6+Math.PI/8,.35],[2,.6,.6],[3,.6,.1]]){
   await compare(button,yaw,pitch);await compare(4,.6,.35);
 }
 // Burst inputs coalesce to <=2 native calls and latest result.
 let before=Number(canvas.dataset.sceneFrame),n=nativeCalls;
 controls.children[0].click();controls.children[0].click();controls.children[1].click();
 await waitFrame(canvas,before);
 assert.equal(nativeCalls,n+2);
 assert.deepEqual(canvas.pixels,referenceBytes(.6-Math.PI/8,.35));

 // Closing while a frame is in flight must not apply it to a detached canvas.
 before=Number(canvas.dataset.sceneFrame);controls.children[1].click();toggle.click();await delay(20);
 assert.equal(canvas.isConnected,false);assert.equal(host.childElementCount,0);
 assert.equal(Number(canvas.dataset.sceneFrame),before);

 // Reopen using unavailable ABI => synchronous original renderer fallback.
 returnNull=true;toggle.click();
 const fallback=host.children[0];await waitFrame(fallback);
 assert.equal(fallback.dataset.sceneEngine,'js');
 assert.deepEqual(fallback.pixels,referenceBytes(.6,.35));
 assert.equal(figure.children[0].attrs['aria-expanded'],'true');

 // Shader/label path remains on actual canvas API; no CSP/remote bridge changes.
 const main=fs.readFileSync(path.join(__dirname,'../main.cjs'),'utf8');
 const preload=fs.readFileSync(path.join(__dirname,'../preload.cjs'),'utf8');
 assert.match(main,/ipcMain\.handle\('dotty:scene-raster',\(e,objects,yaw,pitch\)=>own\(e,avatar\)/);
 assert.match(preload,/sceneRaster:\(objects,yaw,pitch\)=>ipcRenderer\.invoke\('dotty:scene-raster',objects,yaw,pitch\)/);
 console.log('Actual mount/5 controls, exact frame+orbit/reset, one whole-frame native call, coalescing, close and original fallback: PASS');
});
