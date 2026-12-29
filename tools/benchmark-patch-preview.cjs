'use strict';
const fs=require('node:fs'),path=require('node:path');
const {performance}=require('node:perf_hooks'),assert=require('node:assert/strict');
const native=require('../app/patch-preview.cjs');
const original=require('../app/patch-preview-reference.cjs');
const filename='src\\demo.js';
const cases=[
 ['hello\nworld\n','hello','there'],
 ['\ufeffhello\r\nworld\r\n','hello','there'],
 ['hello\r\nworld\r\n','hello\nworld','new\nlast'],
 ['\ufeffhello\nworld','hello',''],
 ['hello','hello','\nnew\n'],
 ['top\nfoo\tbar\nlast','foo\tbar','\ta\n'],
 ['top\r\nfoo\tbar\r\nlast','foo\tbar','\ta\n'],
 ['let 😀=1;\n猫','let 😀=1;','let 😀=2;\nä Ć'],
 ['x\ny\nx','x','y'],
 ['aaaa','aaa','z'],
 ['\ufeffhello\r\nworld\n','hello','after'],
 ['hello\r\nworld\nworld','absent','x'],
 ['hello','ell','x'],
 ['foo\nbarbaz','bar','z'],
 ['foo\r\nbarbaz','bar','z'],
 ['foo\r\nbar\r\n','not here','x'],
 ['foo\rbar','foo','x'],
 ['foo\rbar','foo\rbar','z'],
 ['foo\nbar\u2028baz','bar\u2028baz','z'],
 ['foo\n\tbar\n','\tbar',''],
 ['', 'hi','bye'],
 ['x\n'+'a'.repeat(262142),'x','xx'], // source max, growth rejected
 ['x\n'+'a'.repeat(262140),'x','xx'], // just within result cap
 ['x\n','x','\ud800'], // UTF-16 fallback preserves size error
 ['😀\n','\ud800','a'], // partial surrogate fallback preserves ambiguous/error
 ['foo\nfoo\n','foo\nfoo','foo'],
 ['foo\nfoo\n','foo','foo'],
 ['\ufefffoo\n','foo','bar'],
 ['\ufefffoo\n','\ufefffoo','bar'],
 ['top\n'+'x\n'.repeat(30000)+'END','END','X']
];
let seed=0x4519;function rng(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/2**32;}
for(let k=0;k<256;k++){
 const sep=k%2?'\r\n':'\n';
 const lines=Array.from({length:3+Math.floor(rng()*25)},(_,i)=>'line'+i+' '+['ä','😀','猫','\t','x','é',''][Math.floor(rng()*7)]+' END');
 const from=Math.floor(rng()*lines.length),count=Math.min(1+Math.floor(rng()*5),lines.length-from);
 const before=lines.slice(from,from+count).join('\n'),after='changed '+(k%3?'😀':'\t')+(k%4?'':'\n');
 let text=(k%3===0?'\ufeff':'')+lines.join(sep)+(k%5===0?sep:'');
 if(k%11===0)text+=sep+before.replaceAll('\n',sep);
 if(k%13===0&&sep==='\r\n')text+='\n';
 if(k%17===0)text=text.replace(lines[from],'partial '+lines[from]);
 cases.push([text,before,after]);
}
function result(fn,text,before,after){try{return {ok:true,...fn(text,filename,{before,after})};}catch(e){return {ok:false,error:e.message};}}
let direct=0,jsFallback=0;
for(const [text,before,after] of cases){
 const a=result(original.preview,text,before,after),b=result(native.preview,text,before,after);
 assert.deepEqual(b,a);
 if([text,before,after].every(s=>s.isWellFormed())){
  const c=result(native.nativePreview,text,before,after);
  assert.deepEqual(c,a);
  direct++;
 }else jsFallback++;
}
console.log('PARITY:',cases.length,'cases;',direct,'direct native,',jsFallback,'UTF-16 fallback; exact next/diff bytes/error precedence.');
// Representative single-file preview including serialization, alloc, WASM
// call, strict UTF-8 output decoding. Large calls use transient instances.
// Shared mode is a lower bound (but retains the larger heap).
const repeat=n=>'// comment ä 😀\n'.repeat(n);
const benchmarks=[
 ['tiny LF','hello\nworld\n','world','after',2000],
 ['8 KiB LF',repeat(400)+'target\n','target','changed',300],
 ['64 KiB LF',repeat(3200)+'target\n','target','changed',100],
 ['256 KiB LF',repeat(12000)+'target\n','target','changed',30],
 ['256 KiB CRLF',repeat(12000).replaceAll('\n','\r\n')+'target\r\n','target','changed',30],
 ['repeated long needle','a'.repeat(250000)+'\n'+('a'.repeat(899)+'b\n'),'a'.repeat(899)+'b','done',20]
];
const median=v=>[...v].sort((a,b)=>a-b)[Math.floor(v.length/2)];
for(const [name,text,before,after,count] of benchmarks){
 const spec={before,after};const expected=original.preview(text,filename,spec);
 const actual=native.nativePreview(text,filename,spec);assert.deepEqual(actual,expected);
 const shared=native.nativePreview(text,filename,spec,{forceShared:true});assert.deepEqual(shared,expected);
 const run=fn=>{let sum=0;const start=performance.now();for(let i=0;i<count;i++){const a=fn();sum+=a.next.length+a.diff.length;}return [performance.now()-start,sum];};
 const js=()=>original.preview(text,filename,spec),wasm=()=>native.nativePreview(text,filename,spec),warm=()=>native.nativePreview(text,filename,spec,{forceShared:true});
 for(let i=0;i<2;i++){run(js);run(wasm);run(warm);}
 let a=[],b=[],c=[];
 for(let i=0;i<5;i++){
  const orderings=[[js,wasm,warm],[wasm,warm,js],[warm,js,wasm]],order=orderings[i%3];
  const found=order.map(fn=>run(fn));assert.equal(found[0][1],found[1][1]);assert.equal(found[0][1],found[2][1]);
  a.push(found[order.indexOf(js)][0]);b.push(found[order.indexOf(wasm)][0]);c.push(found[order.indexOf(warm)][0]);
 }
 const j=median(a)/count,w=median(b)/count,s=median(c)/count;
 console.log(JSON.stringify({name,bytes:Buffer.byteLength(text),count,jsMs:j,bloodMs:w,bloodSharedMs:s,ratio:w/j,ratioShared:s/j}));
}
console.log('wasmBytes',fs.statSync(path.join(__dirname,'../app/dotty-core.wasm')).size);
