'use strict';
const {performance}=require('node:perf_hooks'),assert=require('node:assert/strict');
const reference=require('../app/speech-text-reference.cjs'),native=require('../app/speech-text.cjs');
const prefs={language:'de',speechEngine:'auto'};
const testSegments=['Hallo. Ein Test. ','**Hallo**. Heute testen wir das Mini-Chat Fenster. ','Wunderbar! Es gibt etwas Neues. '].flatMap(s=>[1,6,25,100,180].map(n=>s.repeat(n)));
const testEligible=['Hallo Welt!', 'a'.repeat(349), 'a'.repeat(350), 'a'.repeat(351),'äöüÄÖÜß','\u00a0Hallo','\ud800','#','abc\u0000def','👋'];
for(const s of testSegments)assert.deepEqual(native.segments(s),reference.segments(s));
for(const s of testEligible)assert.equal(native.eligible(s,prefs),reference.eligible(s,prefs));
function run(mod,name,samples,count){
 let sum=0;const start=performance.now();
 for(let i=0;i<count;i++){
  const result=mod[name](samples[i%samples.length],prefs);
  sum+=name==='segments'?result.length+result[0].length:Number(result);
 }
 return [performance.now()-start,sum];
}
function bench(name,samples,count){
 run(reference,name,samples,300);run(native,name,samples,300);
 const results=[[],[]],modules=[reference,native];
 for(let i=0;i<7;i++){
  const order=i%2?[1,0]:[0,1],pair=[];
  for(const j of order){const [ms,check]=run(modules[j],name,samples,count);results[j].push(ms);pair.push(check);}
  assert.equal(pair[0],pair[1]);
 }
 const med=results.map(a=>[...a].sort((a,b)=>a-b)[3]);
 console.log(name,count,'ops, medians JS',med[0].toFixed(3),'Blood',med[1].toFixed(3),'ratio',(med[1]/med[0]).toFixed(3));
}
bench('segments',testSegments,1500);bench('eligible',testEligible,20000);
