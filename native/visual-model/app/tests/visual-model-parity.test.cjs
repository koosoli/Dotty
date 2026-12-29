'use strict';
const {test}=require('node:test'),assert=require('node:assert/strict');
const {visual,parse}=require('../protocol.js'),{visualNative,prepare,chartMax}=require('../visual-model.cjs'),{loadCore}=require('../core.cjs');
// Reference matches the pre-port JS validation and does not delegate to native.
const ref=(raw)=>{
 const block=parse(raw,'visual');if(!block)return null;
 const {item}=block;
 const safe=(s,n)=>typeof s==='string'&&s.length<=n&&s.trim()&&!/[\x00-\x1f<>\u202a-\u202e\u2066-\u2069]/u.test(s);
 if(!safe(item.title,80))return null;
 const fields=keys=>Object.keys(item).sort().join()===keys;
 const list=(arr,min,max,limit)=>Array.isArray(arr)&&arr.length>=min&&arr.length<=max&&arr.every(x=>safe(x,limit));
 const numeric=n=>Number.isFinite(n)&&Math.abs(n)<=1e9;
 switch(item.type){
  case 'scene3d':return fields('objects,title,type,v')&&Array.isArray(item.objects)&&item.objects.length>=1&&item.objects.length<=4&&item.objects.every(o=>o&&Object.keys(o).sort().join()==='at,label,shape,size'&&['cube','sphere','cylinder'].includes(o.shape)&&safe(o.label,24)&&Array.isArray(o.at)&&o.at.length===3&&o.at.every(x=>Number.isFinite(x)&&Math.abs(x)<=3)&&Number.isFinite(o.size)&&o.size>=0.5&&o.size<=3)?block:null;
  case 'checklist':return fields('items,title,type,v')&&list(item.items,1,12,100)?block:null;
  case 'poll':case 'quiz':{const quiz=item.type==='quiz';if(!fields(quiz?'answer,options,title,type,v':'options,title,type,v')||!list(item.options,2,6,80)||new Set(item.options).size!==item.options.length)return null;return !quiz||Number.isInteger(item.answer)&&item.answer>=0&&item.answer<item.options.length?block:null;}
  case 'table':return fields('columns,rows,title,type,v')&&list(item.columns,1,5,40)&&Array.isArray(item.rows)&&item.rows.length>0&&item.rows.length<=20&&item.rows.every(row=>Array.isArray(row)&&row.length===item.columns.length&&row.every(cell=>safe(cell,100)||numeric(cell)))?block:null;
  case 'calculator':return fields('a,b,op,title,type,v')&&['+','-','*','/'].includes(item.op)&&numeric(item.a)&&numeric(item.b)?block:null;
 }
 if(Object.keys(item).sort().join()!=='bars,title,type,v'||item.type!=='bar'||!safe(item.title,80)||!Array.isArray(item.bars)||!item.bars.length||item.bars.length>12)return null;
 for(const pair of item.bars)if(!Array.isArray(pair)||pair.length!==2||!safe(pair[0],40)||!Number.isFinite(pair[1])||pair[1]<0||pair[1]>1e9)return null;
 return block;
};
const fence=item=>'before\n```dotty-visual\n'+JSON.stringify(item)+'\n```\nafter';
const base={v:1,title:'Chart'};
const cases=[
 {...base,type:'bar',bars:[['a',1],['b',9]]},
 {...base,type:'checklist',items:['h','i']},
 {...base,type:'poll',options:['a','b']},
 {...base,type:'quiz',options:['a','b'],answer:1},
 {...base,type:'table',columns:['a','b'],rows:[['one',2],[3,'four']]},
 {...base,type:'calculator',a:-3,b:5,op:'+'},
 {...base,type:'scene3d',objects:[{label:'Sphere',shape:'sphere',size:1,at:[0,0,0]}]}
];
test('native typed visual model matches exact reference across all types, controls/trim UTF16 and numeric limits',()=>{
 assert.equal(typeof loadCore().dotty_visual_model,'function');
 const strings=['',null,1,false,' ','\u00a0','\u1680','\u2000','\u200a','\u2028','\u2029','\u202f','\u205f','\u3000','\ufeff','\u0085','\u180e','\u200b','a\x00','a\x1f','a\x7f','<','>','a\u202a','a\u202e','a\u2066','a\u2069','Ã©','e\u0301','ðŸ™‚','\ud800','a'.repeat(24),'a'.repeat(25),'a'.repeat(40),'a'.repeat(41),'a'.repeat(80),'a'.repeat(81),'a'.repeat(100),'a'.repeat(101)];
 const numbers=[null,false,'1',-1e9-1,-1e9,-3,-1,-0,0,0.499,0.5,1,2.4,3,3.001,1e9,1e9+1,Infinity,NaN];
 let count=0;
 const verify=(item)=>{
   const raw=fence(item),expected=ref(raw);
   assert.deepEqual(visual(raw),expected,raw);
   const parsed=parse(raw,'visual');
   if(parsed){const result=visualNative(parsed.item);if(result!==undefined)assert.equal(result,!!expected,raw);}
   count++;
 };
 for(const item of cases){
  verify(item);
  for(const s of strings){
   verify({...item,title:s});
   if(item.type==='bar')verify({...item,bars:[[s,1]]});
   if(item.type==='checklist')verify({...item,items:[s]});
   if(item.type==='quiz'||item.type==='poll')verify({...item,options:['reference',s]});
   if(item.type==='table'){verify({...item,columns:[s],rows:[[1]]});verify({...item,columns:['c'],rows:[[s]]});}
   if(item.type==='scene3d')verify({...item,objects:[{...item.objects[0],label:s}]});
  }
  for(const n of numbers){
   if(item.type==='bar')verify({...item,bars:[['a',n]]});
   if(item.type==='quiz')verify({...item,answer:n});
   if(item.type==='table')verify({...item,columns:['v'],rows:[[n]]});
   if(item.type==='calculator'){verify({...item,a:n});verify({...item,b:n});}
   if(item.type==='scene3d'){verify({...item,objects:[{...item.objects[0],size:n}]});verify({...item,objects:[{...item.objects[0],at:[0,n,0]}]});}
  }
  for(const x of [{v:2},{type:'other'},{type:[item.type]},{extra:1}])verify({...item,...x});
 }
 for(const s of strings.filter(x=>typeof x==='string'))for(const t of strings.filter(x=>typeof x==='string')){
  verify({...base,type:'poll',options:[s,t]});
 }
 for(const item of [
   {...base,type:'bar',bars:Array(12).fill(['a',1])},{...base,type:'bar',bars:Array(13).fill(['a',1])},
   {...base,type:'table',columns:['1','2','3','4','5'],rows:Array(20).fill(['a',2,'b',4,'c'])},
   {...base,type:'table',columns:['1','2','3','4','5'],rows:Array(20).fill([1,2,3,4,5])},
   {...base,type:'table',columns:['a'],rows:Array(21).fill(['a'])},
   {...base,type:'quiz',options:['a','a'],answer:1},
   {...base,type:'scene3d',objects:Array(4).fill(cases.at(-1).objects[0])},
   {...base,type:'scene3d',objects:Array(5).fill(cases.at(-1).objects[0])}
 ])verify(item);
 assert.ok(count>1300); console.log('Exact visual cases:',count);
});
test('chart max remains exact and native missing export fallback works',()=>{
 for(const a of [[0],[1],[0.2,0.5],[1e9,3],[0,-0],Array(12).fill(1e-10)])assert.equal(chartMax(a),Math.max(1,...a));
 for(const a of [[],[NaN],[Infinity],[-1],[1e9+1],Array(13).fill(1)])assert.equal(chartMax(a),null);
 assert.equal(visualNative(cases[0],()=>({})),undefined);
 assert.equal(chartMax([0,5],()=>({})),5);
});

test('native direct malformed ABI frames reject without host validation',()=>{
 const e=loadCore();
 const model=prepare(cases[0]),bytes=Buffer.from(model.frame,'utf16le');
 const run=(kind,data,numbers)=>{
  const src=e.blood_alloc(data.length||2,16)>>>0,dst=e.blood_alloc(Math.max(8,numbers.length*8),16)>>>0;
  try{
   new Uint8Array(e.memory.buffer,src,data.length).set(data);
   new Float64Array(e.memory.buffer,dst,numbers.length).set(numbers);
   return e.dotty_visual_model(kind,src,data.length,dst,numbers.length);
  }finally{e.blood_free(src,data.length||2);e.blood_free(dst,Math.max(8,numbers.length*8));}
 };
 assert.equal(run(model.kind,bytes,model.nums),1);
 for(const n of [0,1,2,3,bytes.length-1,bytes.length-2])assert.equal(run(model.kind,bytes.subarray(0,n),model.nums),0);
 for(const n of [[NaN,1],[Infinity,1],[-1,1],[1e9+1,1],[],[1,2,3]])assert.equal(run(model.kind,bytes,n),0);
 for(const kind of [0,8,-1,99])assert.equal(run(kind,bytes,model.nums),0);
 const extra=Buffer.concat([bytes,Buffer.from([0,0])]);assert.equal(run(model.kind,extra,model.nums),0);
 const huge=Buffer.from(bytes);huge.writeUInt16LE(65535);assert.equal(run(model.kind,huge,model.nums),0);
});
