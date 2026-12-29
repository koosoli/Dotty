'use strict';
const {performance}=require('node:perf_hooks'),assert=require('node:assert/strict');
const {visual}=require('../app/protocol.js');
const {xlsx,packRows}=require('../app/xlsx.cjs');
const R=require('../app/xlsx-rows-reference.cjs'),B=require('../app/xlsx-rows.cjs');
const samples=Array.from({length:5},(_,i)=>({v:1,type:'table',title:'Worksheet',columns:['Item','Price','Note'],rows:Array.from({length:4+i*4},(_,j)=>['Item '+j,-j,'=Sample &_x0041_ text '+j])}));
const raw=samples.map(item=>'\x60\x60\x60dotty-visual\n'+JSON.stringify(item)+'\n\x60\x60\x60');
const old=raw=>packRows(R.rows(visual(raw).item));
for(let i=0;i<samples.length;i++){
 assert.equal(B.rows(samples[i]),R.rows(samples[i]));
 assert.deepEqual(xlsx(raw[i]),old(raw[i]));
}
function execute(fn,n){let sum=0;const start=performance.now();for(let i=0;i<n;i++)sum+=fn(i).length;return [performance.now()-start,sum];}
function run(label,reference,native,n){
 assert.equal(execute(reference,200)[1],execute(native,200)[1]);
 const js=[],blood=[];
 for(let i=0;i<7;i++){
  const order=i%2?[[native,blood],[reference,js]]:[[reference,js],[native,blood]];
  const sums=order.map(([fn,arr])=>{const [ms,s]=execute(fn,n);arr.push(ms);return s;});
  assert.equal(sums[0],sums[1]);
 }
 const median=a=>[...a].sort((a,b)=>a-b)[3];
 console.log(JSON.stringify({label,operations:n,js_ms:+median(js).toFixed(3),blood_ms:+median(blood).toFixed(3),ratio:+(median(blood)/median(js)).toFixed(3)}));
}
run('worksheet XML rows',i=>R.rows(samples[i%5]),i=>B.rows(samples[i%5]),2000);
run('XLSX complete package',i=>old(raw[i%5]),i=>xlsx(raw[i%5]),2000);
