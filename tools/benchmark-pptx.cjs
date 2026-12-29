'use strict';
const {performance}=require('node:perf_hooks'),assert=require('node:assert/strict');
const {pptx,slides,packSlides}=require('../app/pptx.cjs');
const R=require('../app/pptx-slide-reference.cjs'),B=require('../app/pptx-slides.cjs');
const samples=Array.from({length:5},(_,i)=>Array.from({length:1+i},(_,j)=>({title:'Deck & '+(j+1),points:Array.from({length:1+j%4},(_,k)=>'Bullet & text '+k+' \u{1f600}')})));
const raw=samples.map(pages=>'\x60\x60\x60dotty-slides\n'+JSON.stringify({v:1,slides:pages})+'\n\x60\x60\x60');
const old=raw=>{const pages=slides(raw);return packSlides(pages,R.slidesXml(pages));};
for(let i=0;i<samples.length;i++){
 assert.deepEqual(B.slidesXml(samples[i]),R.slidesXml(samples[i]));
 assert.deepEqual(pptx(raw[i]),old(raw[i]));
}
function execute(fn,n){let sum=0;const start=performance.now();for(let i=0;i<n;i++){const value=fn(i);sum+=Buffer.isBuffer(value)?value.length:value.reduce((n,s)=>n+Buffer.byteLength(s),0);}return [performance.now()-start,sum];}
function run(label,reference,native,n){
 assert.equal(execute(reference,50)[1],execute(native,50)[1]);
 const js=[],blood=[];
 for(let i=0;i<7;i++){
  const order=i%2?[[native,blood],[reference,js]]:[[reference,js],[native,blood]];
  const sums=order.map(([fn,arr])=>{const [ms,s]=execute(fn,n);arr.push(ms);return s;});
  assert.equal(sums[0],sums[1]);
 }
 const median=a=>[...a].sort((a,b)=>a-b)[3];
 console.log(JSON.stringify({label,operations:n,js_ms:+median(js).toFixed(3),blood_ms:+median(blood).toFixed(3),ratio:+(median(blood)/median(js)).toFixed(3)}));
}
run('presentation slide XML parts',i=>R.slidesXml(samples[i%5]),i=>B.slidesXml(samples[i%5]),500);
run('PPTX complete package',i=>old(raw[i%5]),i=>pptx(raw[i%5]),500);
