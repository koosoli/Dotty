'use strict';
// Reproducible, offline microbenchmark. Same input sequence and operation count
// in both implementations, warm-up first; excludes Electron and network latency.
const {performance}=require('node:perf_hooks'),os=require('node:os');
const assert=require('node:assert/strict');
const G=require('../app/geometry.cjs'),GR=require('../app/geometry-reference.cjs');
const B=require('../app/bubble-size.cjs'),BR=require('../app/bubble-size-reference.cjs');
const P=require('../app/preferences.cjs'),PR=require('../app/preferences-reference.cjs');
const T=require('../app/panel-timeout.cjs'),TR=require('../app/panel-timeout-reference.cjs');
const dimensions=[[290,215],[410,545],[455,745],[1100,1100]],areas=[{width:320,height:400},{width:1920,height:1080},{width:3440,height:1440}];
const samples=['hi','hello world '.repeat(5),'😺 '.repeat(130),'One\nTwo\nThree\nFour','German ä and French é '.repeat(240)];
const prefs=Array.from({length:64},(_,i)=>({size:45+i*2.15,timeout:i*3.1,pollSeconds:i%7,replyVolume:i*1.7,panelSizes:{chat:[320+i*14,350+i*17]},animations:!!(i%2)}));
const masks=Array.from({length:512},(_,i)=>({panel:i%5?'reply':'peek',explicit:true,...Object.fromEntries(['editing','hovered','attachments','sending','dictating','focused','dialog','calling','review'].map((k,j)=>[k,!!(i&(1<<j))]))}));
const bench=[
 ['geometry',100000,G,GR,(m,i)=>{const a=m.footprint(50+i%101),b=m.windowDimensions(i%7?'peek':'none',50+i%101,dimensions[i%4],areas[i%3]);return a.width+a.height+b.height+b.width;}],
 ['bubble sizing + fit',15000,B,BR,(m,i)=>{const a=m.bubbleSize(i%2?'reply':'peek',samples[i%5],!!(i%3));return a[0]+a[1]+m.fittedHeight('reply',a[1],120+i%40,150+i%90,700);}],
 ['preferences clean',5000,P,PR,(m,i)=>{const a=m.clean(prefs[i%64]);return a.size+a.timeout+a.pollSeconds+a.replyVolume+a.panelSizes.chat[0];}],
 ['panel state',100000,T,TR,(m,i)=>Number(m.canFade(masks[i%512]))+Number(m.canDismiss(masks[i%512]))+m.seconds('reply',{timeout:i%180,peekTimeout:18,chatTimeout:0})]
];
if(require('node:fs').existsSync(require('node:path').join(__dirname,'../app/image-metrics-reference.cjs'))){
 const I=require('../app/image-copy.cjs'),IR=require('../app/image-metrics-reference.cjs');
 const headers=Array.from({length:16},(_,i)=>{const b=Buffer.alloc(33);Buffer.from('89504e470d0a1a0a0000000d49484452','hex').copy(b);b.writeUInt32BE(640+i*15,16);b.writeUInt32BE(480+i*13,20);return b;});
 bench.push(['PNG header (bounded shared WASM)',200,I,IR,(m,i)=>{const a=m.dimensions(headers[i%16]);return a.width+a.height;}]);
 bench.push(['image crop',10000,I,IR,(m,i)=>{const a=m.bounds({width:640+i%300,height:480+i%200},i%2?'square':'wide');return a.x+a.y+a.width+a.height;}]);
}
if(require('node:fs').existsSync(require('node:path').join(__dirname,'../app/office-zip-reference.cjs'))){
 const Z=require('../app/office-zip.cjs'),ZR=require('../app/office-zip-reference.cjs');
 const parts=Array.from({length:5},(_,i)=>Object.fromEntries(Array.from({length:5+i*4},(_,j)=>['part/'+j+'.xml','<data>'+('Sample & Unicode text '.repeat(5+j%7))+'</data>'])));
 for(const p of parts)assert.deepEqual(Z.archive(p),ZR.archive(p));
 bench.push(['OOXML stored ZIP archive',2000,Z,ZR,(m,i)=>{const a=m.archive(parts[i%5]);return a.length+a[14];}]);
}
if(require('node:fs').existsSync(require('node:path').join(__dirname,'../app/csv-reference.cjs'))){
 const C=require('../app/csv.cjs'),CR=require('../app/csv-reference.cjs');
 const tables=Array.from({length:5},(_,i)=>'\x60\x60\x60dotty-visual\n'+JSON.stringify({v:1,type:'table',title:'CSV',columns:['Item','Price','Notes'],rows:Array.from({length:4+i*4},(_,j)=>['Item '+j,-j,'=Sample "text" '+j])})+'\n\x60\x60\x60');
 for(const t of tables)assert.deepEqual(C.csv(t),CR.csv(t));
 bench.push(['CSV table output',2000,C,CR,(m,i)=>{const a=m.csv(tables[i%5]);return a.length+a[14];}]);
}
function execute(m,run,count){let sum=0;const start=performance.now();for(let i=0;i<count;i++)sum+=run(m,i);return{ms:performance.now()-start,sum};}
const median=a=>[...a].sort((a,b)=>a-b)[Math.floor(a.length/2)];
const result=[];
for(const [name,count,native,reference,run] of bench){assert.equal(execute(native,run,Math.min(2000,count)).sum,execute(reference,run,Math.min(2000,count)).sum);const js=[],blood=[];for(let i=0;i<7;i++){const order=i%2?[[native,blood],[reference,js]]:[[reference,js],[native,blood]];const outcome=order.map(([m,t])=>{const r=execute(m,run,count);t.push(r.ms);return r.sum;});assert.equal(outcome[0],outcome[1]);}result.push({name,operations:count,js_ms:+median(js).toFixed(3),blood_ms:+median(blood).toFixed(3),ratio_blood_over_js:+(median(blood)/median(js)).toFixed(3)});}
console.log(JSON.stringify({date:new Date().toISOString(),node:process.version,cpu:os.cpus()[0].model,logicalCpu:os.cpus().length,wasmBytes:require('node:fs').statSync(require('node:path').join(__dirname,'../app/dotty-core.wasm')).size,results:result},null,2));
