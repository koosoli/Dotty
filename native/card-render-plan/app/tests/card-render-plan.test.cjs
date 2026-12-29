'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),vm=require('node:vm'),fs=require('node:fs'),path=require('node:path');
const {plan,renderPlan}=require('../card-render-plan.cjs'),{loadCore}=require('../core.cjs'),protocol=require('../protocol.js');
const src=fs.readFileSync(path.join(__dirname,'..','protocol.js'),'utf8');
class Node{
 constructor(tag,text=''){this.tag=tag;this.textContent=text;this.children=[];this.attrs={};this.checked=false;}
 setAttribute(k,v){this.attrs[k]=String(v);}
 append(...nodes){this.children.push(...nodes.map(n=>typeof n==='string'?new Node('#text',n):n));}
 replaceChildren(...nodes){this.children=[];this.append(...nodes);}
 get valueAsNumber(){return !this.value?.length?NaN:Number(this.value);}
}
const document={createElement:t=>new Node(t),createTextNode:t=>new Node('#text',t)};
const uuid=()=> 'fixed-id';
const reference=vm.runInNewContext(src+'\n;dottyProtocol',{document,crypto:{randomUUID:uuid}});
function canonical(n){
 const props={};for(const k of ['className','scope','type','name','min','max','step','value','checked'])if(n[k]!==undefined)props[k]=n[k];
 return {tag:n.tag,text:n.textContent,attrs:n.attrs,props,children:n.children.map(canonical)};
}
function all(n,tag){return [...(n.tag===tag?[n]:[]),...n.children.flatMap(x=>all(x,tag))];}
const base={v:1,title:'Card 🙂'};
const cards=[
 {...base,type:'bar',bars:[['zero',0],['fraction',0.001],['huge',1e9],['emoji 🙂',2]]},
 {...base,type:'bar',bars:Array.from({length:12},(_,i)=>['label'+i,i+.25])},
 {...base,type:'table',columns:['First','Second'],rows:[['é',2],[-0,'🙂']]},
 {...base,type:'table',columns:['A','B','C','D','E'],rows:Array(20).fill(['a',1,2.5,'e\u0301','\ud800'])},
 {...base,type:'checklist',items:['Read','Write']},
 {...base,type:'checklist',items:Array.from({length:12},(_,i)=>'Item '+i)},
 {...base,type:'poll',options:['blue','green','red']},
 {...base,type:'quiz',options:['yes','no','maybe'],answer:1},
 ...['+','-','*','/'].map(op=>({...base,type:'calculator',a:1,b:3,op})),
 {...base,type:'calculator',a:0,b:0,op:'/'}
];
const raw=item=>'Before\n```dotty-visual\n'+JSON.stringify(item)+'\n```\nAfter';
test('native card node batch exactly matches reference DOM structure, properties and interactions for both languages',()=>{
 assert.equal(typeof loadCore().dotty_card_render_plan,'function');
 let count=0,maxNodes=0;
 for(const item of cards)for(const de of [true,false]){
  const block=protocol.visual(raw(item));assert.ok(block);
  const a=new Node('root'),b=new Node('root');
  reference.render(a,raw(item),de);
  const data=plan(block);assert.ok(data);
  const bindings=renderPlan(document,b,block,de,data,protocol.calculate,uuid);
  assert.deepEqual(canonical(b),canonical(a),item.type+' '+de);
  maxNodes=Math.max(maxNodes,data.length/4);count+=data.length/4;
  if(['checklist','poll','quiz'].includes(item.type)){
   const aa=all(a,'input'),bb=all(b,'input');
   for(let i=0;i<aa.length;i++){
    aa[i].checked=bb[i].checked=true;aa[i].onchange();bb[i].onchange();
    assert.deepEqual(canonical(b),canonical(a));
   }
  }
  if(item.type==='calculator'){
   const aa=all(a,'input'),bb=all(b,'input'),controls=all(a,'div')[0];
   for(const [x,y] of [['1','0'],['','2'],['1e9','1e9'],['-4.25','2.1']]){
    aa[0].value=bb[0].value=x;aa[1].value=bb[1].value=y;
    controls.oninput();bindings.controls.oninput();
    assert.deepEqual(canonical(b),canonical(a));
   }
  }
 }
 assert.equal(maxNodes,131);console.log('Reference DOM plans:',cards.length*2,'nodes:',count,'largest:',maxNodes);
});
test('native direct count/shape bounds and unsupported scenes remain fallback',()=>{
 const e=loadCore(),p=e.blood_alloc(2560,16)>>>0;
 try{
  for(const [k,r,c] of [[0,1,1],[7,1,1],[1,13,1],[2,0,1],[3,1,1],[4,7,1],[5,21,5],[5,20,6],[6,1,1]])assert.equal(e.dotty_card_render_plan(k,r,c,p,640),0n);
  assert.equal(e.dotty_card_render_plan(1,1,1,p,639),0n);
 }finally{e.blood_free(p,2560);}
 assert.equal(plan({item:{type:'scene3d'}}),null);
 assert.equal(plan(protocol.visual(raw(cards[0])),()=>({})),null);
});
