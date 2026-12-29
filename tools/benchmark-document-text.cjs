'use strict';
const {performance}=require('node:perf_hooks'),assert=require('node:assert/strict');
const R=require('../app/document-text-reference.cjs'),B=require('../app/document-text.cjs');
const card=(type,fields)=>({v:1,type,title:'Document',...fields});
const items=[
 card('scene3d',{objects:[{label:'Sphere',shape:'sphere',at:[-0,1e-8,-2.5],size:1},{label:'Cube',shape:'cube',at:[2,-3,3],size:0.5}]}),
 card('bar',{bars:[['a',0],['b',5e-324],['c',1e9]]}),
 card('table',{columns:['A','B','C'],rows:Array.from({length:20},(_,i)=>[i,-i,'Item & \u{1f600} '+i])}),
 card('calculator',{a:-5e-324,b:1e9,op:'/'}),
 card('checklist',{items:Array.from({length:12},(_,i)=>'Check '+i+' \u4e2d')}),
 card('poll',{options:['a','b','c']}),
 card('quiz',{options:['A','B','C'],answer:0}),
];
const data=items.map(item=>'Before\n\x60\x60\x60dotty-visual\n'+JSON.stringify(item)+'\n\x60\x60\x60\nAfter');
for(const raw of data)assert.equal(B.documentText(raw),R.documentText(raw));
function execute(fn,n){let sum=0;const start=performance.now();for(let i=0;i<n;i++)sum+=fn(data[i%data.length]).length;return [performance.now()-start,sum];}
const count=5000;
assert.equal(execute(R.documentText,100)[1],execute(B.documentText,100)[1]);
const js=[],blood=[];
for(let i=0;i<7;i++){
 const order=i%2?[[B.documentText,blood],[R.documentText,js]]:[[R.documentText,js],[B.documentText,blood]];
 const sums=order.map(([fn,arr])=>{const [ms,s]=execute(fn,count);arr.push(ms);return s;});
 assert.equal(sums[0],sums[1]);
}
const median=a=>[...a].sort((a,b)=>a-b)[3];
console.log(JSON.stringify({name:'plain visual document text',operations:count,js_ms:+median(js).toFixed(3),blood_ms:+median(blood).toFixed(3),ratio_blood_over_js:+(median(blood)/median(js)).toFixed(3)}));
