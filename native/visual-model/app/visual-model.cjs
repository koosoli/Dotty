'use strict';
const {loadCore,transientCore}=require('./core.cjs');
const kinds={bar:1,checklist:2,poll:3,quiz:4,table:5,calculator:6,scene3d:7};
function prepare(item){
 if(!item||typeof item!=='object'||!Object.hasOwn(kinds,item.type))return null;
 const fields=keys=>Object.keys(item).sort().join()===keys;
 const strings=[item.title],nums=[];
 const list=(a,min,max)=>Array.isArray(a)&&a.length>=min&&a.length<=max;
 switch(item.type){
  case 'bar':
   if(!fields('bars,title,type,v')||!list(item.bars,1,12)||!item.bars.every(p=>Array.isArray(p)&&p.length===2))return null;
   for(const [name,value] of item.bars){strings.push(name);nums.push(value);}break;
  case 'checklist':
   if(!fields('items,title,type,v')||!list(item.items,1,12))return null;
   strings.push(...item.items);break;
  case 'poll':case 'quiz':{
   const quiz=item.type==='quiz';
   if(!fields(quiz?'answer,options,title,type,v':'options,title,type,v')||!list(item.options,2,6))return null;
   strings.push(...item.options);if(quiz)nums.push(item.answer);break;
  }
  case 'table':
   if(!fields('columns,rows,title,type,v')||!list(item.columns,1,5)||!list(item.rows,1,20)||
      !item.rows.every(r=>Array.isArray(r)&&r.length===item.columns.length))return null;
   strings.push(...item.columns);nums.push(item.columns.length,item.rows.length);
   for(const row of item.rows)for(const value of row){if(typeof value==='string')strings.push(value);else nums.push(value);}break;
  case 'calculator':
   if(!fields('a,b,op,title,type,v')||!['+','-','*','/'].includes(item.op))return null;
   nums.push(item.a,item.b,['+','-','*','/'].indexOf(item.op));break;
  case 'scene3d':
   if(!fields('objects,title,type,v')||!list(item.objects,1,4)||!item.objects.every(o=>o&&Object.keys(o).sort().join()==='at,label,shape,size'&&
      ['cube','sphere','cylinder'].includes(o.shape)&&Array.isArray(o.at)&&o.at.length===3))return null;
   for(const o of item.objects){strings.push(o.label);nums.push(['cube','sphere','cylinder'].indexOf(o.shape),o.size,...o.at);}break;
 }
 // Original host parser guarantees version 1. Keep number/array/field shape,
 // and never coerce strings, nulls or booleans into native numeric data.
 if(item.v!==1||strings.some(s=>typeof s!=='string'||s.length>100)||nums.some(n=>typeof n!=='number'))return null;
 let frame=String.fromCharCode(strings.length);
 for(const s of strings)frame+=String.fromCharCode(s.length)+s;
 return {kind:kinds[item.type],frame,nums};
}
function visualNative(item,getCore=loadCore){
 const model=prepare(item);if(!model)return false;
 const bytes=Buffer.from(model.frame,'utf16le'),nums=Float64Array.from(model.nums);
 if(bytes.length>32768)return undefined; // Oversized ABI uses existing fallback.
 let e,src=0,numberPtr=0;
 try{
  e=bytes.length+nums.byteLength>32768?transientCore():getCore();
  if(typeof e.dotty_visual_model!=='function')return undefined;
  src=e.blood_alloc(bytes.length,16)>>>0;
  numberPtr=e.blood_alloc(Math.max(8,nums.byteLength),16)>>>0;
  if(!src||!numberPtr)return undefined;
  new Uint8Array(e.memory.buffer,src,bytes.length).set(bytes);
  new Float64Array(e.memory.buffer,numberPtr,nums.length).set(nums);
  const out=e.dotty_visual_model(model.kind,src,bytes.length,numberPtr,nums.length);
  return out===1?true:out===0?false:undefined;
 }catch{return undefined;}
 finally{try{if(src)e.blood_free(src,bytes.length);if(numberPtr)e.blood_free(numberPtr,Math.max(8,nums.byteLength));}catch{}}
}
function chartMax(values,getCore=loadCore){
 if(!Array.isArray(values)||values.length<1||values.length>12||!values.every(v=>Number.isFinite(v)&&v>=0&&v<=1e9))return null;
 let e,ptr=0;
 try{
  e=getCore();if(typeof e.dotty_visual_chart_max!=='function')return Math.max(1,...values);
  ptr=e.blood_alloc(values.length*8,16)>>>0;if(!ptr)return Math.max(1,...values);
  new Float64Array(e.memory.buffer,ptr,values.length).set(values);
  const max=e.dotty_visual_chart_max(ptr,values.length);
  return max>=1&&max<=1e9?max:Math.max(1,...values);
 }catch{return Math.max(1,...values);}
 finally{try{if(ptr)e.blood_free(ptr,values.length*8);}catch{}}
}
module.exports={visualNative,prepare,chartMax};
