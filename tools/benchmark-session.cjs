'use strict';
const assert=require('node:assert/strict');
const {assess}=require('../app/session.cjs'),{assess:ref}=require('../app/session-reference.cjs');
const {classify}=require('../app/live.cjs'),{classify:refLive}=require('../app/live-reference.cjs');
const bit=(x,n)=>Boolean(x&(1<<n));
const status=Array.from({length:256},(_,i)=>({route:bit(i,0),previous:bit(i,4),value:{connected:bit(i,1),callActive:bit(i,2),busy:bit(i,3),draftPresent:bit(i,5),attachmentsPresent:bit(i,6),ready:bit(i,7)}}));
const diagnostics=Array.from({length:256},(_,i)=>Object.fromEntries(['selected','open','exact','loading','call','busy','draft','ready'].map((k,j)=>[k,bit(i,j)])));
function measure(fn,n){let sum=0;const start=performance.now();for(let i=0;i<n;i++)sum+=fn(i&255);return{ms:performance.now()-start,sum};}
const rows=[];
for(const [name,old,next] of [
 ['session assess',i=>ref(status[i].value,status[i].route,status[i].previous).length,i=>assess(status[i].value,status[i].route,status[i].previous).length],
 ['redacted diagnostic classify',i=>refLive(diagnostics[i]).reason.length,i=>classify(diagnostics[i]).reason.length]
]){
  const n=50000,oldTimes=[],newTimes=[];
  assert.equal(measure(old,2048).sum,measure(next,2048).sum);
  for(let j=0;j<7;j++){
    const a= j%2?measure(next,n):measure(old,n);
    const b= j%2?measure(old,n):measure(next,n);
    assert.equal(a.sum,b.sum);oldTimes.push(j%2?b.ms:a.ms);newTimes.push(j%2?a.ms:b.ms);
  }
  const median=x=>x.sort((a,b)=>a-b)[3],o=median(oldTimes),p=median(newTimes);
  rows.push({name,operations:n,js_ms:+o.toFixed(3),blood_ms:+p.toFixed(3),ratio:+(p/o).toFixed(3)});
}
console.log(JSON.stringify({node:process.version,measurements:rows},null,2));
