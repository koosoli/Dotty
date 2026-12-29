'use strict';
const {loadCore}=require('./core.cjs');
const kinds={bar:1,checklist:2,poll:3,quiz:4,table:5,calculator:6};
const TAGS=[null,'#text','figure','figcaption','table','tr','th','td','div','meter','span','label','input','output'];
const ROOT=0xffffffff,LENGTH=160*4,MAX_BYTES=LENGTH*4;
// One fixed native batch per already validated visual card. This is a staged
// native host interface, not a new exposed renderer IPC.
function dimensions(item){
 const k=kinds[item.type];
 if(k===1)return [k,item.bars.length,1];
 if(k===2)return [k,item.items.length,1];
 if(k===3||k===4)return [k,item.options.length,1];
 if(k===5)return [k,item.rows.length,item.columns.length];
 if(k===6)return [k,1,2];
 return null;
}
function plan(block,getCore=loadCore){
 if(!block||!block.item)return null;
 const shape=dimensions(block.item);if(!shape)return null;
 let e,ptr=0;
 try{
  e=getCore();if(typeof e.dotty_card_render_plan!=='function')return null;
  ptr=e.blood_alloc(MAX_BYTES,16)>>>0;if(!ptr)return null;
  const n=Number(e.dotty_card_render_plan(...shape,ptr,LENGTH));
  if(!Number.isInteger(n)||n<4||n>131)return null;
  const data=new Uint32Array(e.memory.buffer,ptr,n*4).slice();
  for(let i=0;i<n;i++){
   const [parent,tag,role,slot]=data.subarray(i*4,i*4+4);
   if((parent!==ROOT&&parent>=i)||!TAGS[tag]||role>21||slot>99)return null;
  }
  return data;
 }catch{return null;}
 finally{try{if(ptr)e.blood_free(ptr,MAX_BYTES);}catch{}}
}
// A source-driven reference adapter using exactly the original fixed DOM
// structure/class names/property semantics. Keep Chromium/WebView styling;
// native pixel rendering is a separate, unverified backend.
function renderPlan(doc,el,block,de,data,calculate,uuid){
 const {item,before,after}=block;
 const max=item.type==='bar'?Math.max(1,...item.bars.map(x=>x[1])):0;
 const options=item.items||item.options||[];
 const cells=item.type==='table'?item.rows.flat():[];
 const nodes=[],roots=[],inputs=[];
 const group=['checklist','poll','quiz'].includes(item.type)?'dotty-'+uuid():null;
 let output=null,controls=null;
 for(let i=0;i<data.length/4;i++){
  const [parent,tag,role,slot]=data.subarray(i*4,i*4+4);
  let node;
  if(tag===1){
   const text=role===1?before:role===2?after:role===11?String(item.bars[slot][1]):role===15?options[slot]:role===20?item.op:'';
   node=doc.createTextNode(text);
  }else{
   node=doc.createElement(TAGS[tag]);
   switch(role){
    case 3:node.className='local-chart';break;
    case 4:node.className='dotty-card';break;
    case 5:node.textContent=item.title;break;
    case 6:node.textContent=(de?'Lokal \u00b7 ':'Local \u00b7 ')+item.title;break;
    case 7:node.scope='col';node.textContent=String(item.columns[slot]);break;
    case 8:node.textContent=String(cells[slot]);break;
    case 9:node.textContent=item.bars[slot][0];break;
    case 10:node.max=max;node.value=item.bars[slot][1];node.setAttribute('aria-label',item.bars[slot][0]);break;
    case 13:case 14:node.type=role===13?'checkbox':'radio';node.name=group;inputs.push(node);break;
    case 16:case 17:case 21:
      node.setAttribute('aria-live','polite');output=node;
      if(role===16)node.textContent='0 / '+options.length;
      break;
    case 18:case 19:{
      const k=role===18?'a':'b';
      node.type='number';node.min='-1000000000';node.max='1000000000';node.step='any';
      node.setAttribute('aria-label',k.toUpperCase());node.value=String(item[k]);
      inputs.push(node);controls=nodes[parent];break;
    }
   }
  }
  nodes.push(node);if(parent===ROOT)roots.push(node);else nodes[parent].append(node);
 }
 if(item.type==='calculator'){
  const update=()=>{const v=calculate(item.op,...inputs.map(x=>x.valueAsNumber));output.textContent=v===null?'\u2014':'= '+String(v);};
  controls.oninput=update;update();
 }else if(group){
  inputs.forEach((input,index)=>{input.onchange=()=>{
   if(item.type==='checklist')output.textContent=inputs.filter(x=>x.checked).length+' / '+options.length;
   else if(item.type==='poll')output.textContent=(de?'Lokal gew\u00e4hlt: ':'Local choice: ')+options[index];
   else output.textContent=index===item.answer?(de?'Richtig':'Correct'):(de?'Noch einmal':'Try again');
  };});
 }
 el.replaceChildren(...roots);
 return {nodes,inputs,output,controls};
}
function prepareCard(raw,getCore=loadCore){
 const block=require('./protocol.js').visual(raw);if(!block)return null;
 const data=plan(block,getCore);return data?{block,data}:null;
}
module.exports={prepareCard,plan,renderPlan};
