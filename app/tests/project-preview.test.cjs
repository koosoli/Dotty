'use strict';
const {test}=require('node:test'),assert=require('node:assert/strict');
const fs=require('node:fs/promises'),path=require('node:path'),os=require('node:os');
const {preview,nativePreview}=require('../patch-preview.cjs');
const reference=require('../patch-preview-reference.cjs');
const {loadCore,transientCore}=require('../core.cjs');
const {review}=require('../project-actions.cjs');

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
 ['', 'hi','bye'],
 ['x\n'+'a'.repeat(262142),'x','xx'], // source max, growth rejected
 ['x\n'+'a'.repeat(262140),'x','xx'],
 ['x\n','x','\ud800'],
 ['😀\n','\ud800','a'],
 ['foo\nfoo\n','foo\nfoo','foo'],
 ['foo\nfoo\n','foo','foo'],
 ['\ufefffoo\n','foo','bar'],
 ['\ufefffoo\n','\ufefffoo','bar'],
 ['top\n'+'x\n'.repeat(30000)+'END','END','X'],
 ['x\n'.repeat(100000)+'END','END','X'], // six-digit line offset
 ['😀'.repeat(65535)+'\nX','X','😀'], // near-cap UTF8 expansion
 ['\ufeff\nX\n','X','\ufeffY'],
 ['a\u00a0e\u0301\n猫🧑‍🎨\u2029Z','猫🧑‍🎨\u2029Z','\t\tnew\n'],
 ['a\r\r\nb\r\n','a\r','c'],
 ['a\nb\r','b\r','end'],
 ['a\r\nb\r\n','a\nb\n',''], // trailing newline boundary
 ['a\nb\n','a\n','X'], // after consumed trailing LF, next byte not LF
 ['a\nb\n','a\nb\n',''],
 ['a\n\nb\n','a\n','X'], // consumed LF followed by LF => accepted
 ['a\n'.repeat(900),'a\n'.repeat(450),'b'], // overlapping multiline target
 ['a'.repeat(250000)+'\n'+('a'.repeat(899)+'b\n'),'a'.repeat(899)+'b','done'],
 ['a'.repeat(250000),'a'.repeat(899)+'b','done'],
 ['a'.repeat(250000)+'\n'+('a'.repeat(899)+'b\n')+'a'.repeat(899)+'b\n','a'.repeat(899)+'b','done'],
 ['あ'.repeat(900)+'\n'+('あ'.repeat(899)+'い'),'あ'.repeat(899)+'い','É'],
 ['a\nb\n','a','\t'.repeat(900)],
 ['a\nb\n','a','\n'.repeat(900)],
 ['\ufeffa','a','\udc00'],
];
let seed=0x4519;function rng(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/2**32;}
const alphabet=['ä','😀','猫','\t','x','é','','e\u0301','\u00a0','\u2028','\u2029','🧑‍🎨','\u2000'];
for(let k=0;k<1024;k++){
 const sep=k%2?'\r\n':'\n';
 const lines=Array.from({length:3+Math.floor(rng()*25)},(_,i)=>'line'+i+' '+alphabet[Math.floor(rng()*alphabet.length)]+' END');
 const from=Math.floor(rng()*lines.length),count=Math.min(1+Math.floor(rng()*5),lines.length-from);
 const before=lines.slice(from,from+count).join('\n'),after='changed '+(k%3?'😀':'\t')+(k%4?'':'\n');
 let text=(k%3===0?'\ufeff':'')+lines.join(sep)+(k%5===0?sep:'');
 if(k%11===0)text+=sep+before.replaceAll('\n',sep);
 if(k%13===0&&sep==='\r\n')text+='\n';
 if(k%17===0)text=text.replace(lines[from],'partial '+lines[from]);
 cases.push([text,before,after]);
}
function result(fn,text,before,after,options){try{return {ok:true,...fn(text,filename,{before,after},options)};}catch(e){return {ok:false,error:e.message};}}

test('bounded pure preview exact native/reference parity, including adversarial line/UTF data',()=>{
 let direct=0,jsFallback=0;
 for(const [text,before,after] of cases){
  const a=result(reference.preview,text,before,after),b=result(preview,text,before,after);
  assert.deepEqual(b,a);
  if([text,before,after].every(s=>s.isWellFormed())){
   assert.deepEqual(result(nativePreview,text,before,after),a);
   direct++;
  }else jsFallback++;
 }
 assert.equal(direct+jsFallback,cases.length);
 console.log('Expected parity cases:',cases.length,'direct native:',direct,'UTF16 fallback:',jsFallback);
 assert.match(nativePreview('x\n'.repeat(100000)+'END',filename,{before:'END',after:'X'}).diff,/@ 100001\n/);
});

test('native unavailable, trap, allocation and corrupt output safely fall back; large input is transient',()=>{
 const text='\ufefflocal source\r\n',spec={before:'local source',after:'replacement'};
 const want=reference.preview(text,filename,spec);
 const e=transientCore();
 for(const getCore of [
  ()=>({}),
  ()=>{throw Error('load');},
  ()=>({...e,blood_alloc:()=>0}),
  ()=>({...e,dotty_patch_preview:()=>{throw new WebAssembly.RuntimeError('trap');}}),
  ()=>({...e,dotty_patch_preview:()=>99}),
  ()=>({...e,dotty_patch_preview:(_src,_len,dst,_cap)=>{const out=Buffer.from(e.memory.buffer,dst,8);out.writeUInt32LE(999999,0);out.writeUInt32LE(1,4);return 1;}}),
  ()=>({...e,dotty_patch_preview:(_src,_len,dst,_cap)=>{const out=Buffer.from(e.memory.buffer,dst,9);out.writeUInt32LE(1,0);out.writeUInt32LE(0,4);out[8]=0xff;return 1;}}),
 ])assert.deepEqual(preview(text,filename,spec,{getCore}),want);
 const large='x\n'.repeat(120000)+'END',largeSpec={before:'END',after:'X'};
 const before=loadCore().memory.buffer.byteLength;
 for(let i=0;i<5;i++)assert.deepEqual(preview(large,filename,largeSpec),reference.preview(large,filename,largeSpec));
 assert.equal(loadCore().memory.buffer.byteLength,before);
});

test('direct ABI rejects truncated/oversized frames and output buffer safely',()=>{
 const e=transientCore(),src=e.blood_alloc(64,16)>>>0,dst=e.blood_alloc(64,16)>>>0;
 try{
  let b=Buffer.from(e.memory.buffer,src,64);b.fill(0);
  assert.equal(e.dotty_patch_preview(src,4,dst,64),0);
  assert.equal(e.dotty_patch_preview(src,16,dst,64),0);
  b.writeUInt32LE(262145,0);b.writeUInt32LE(1,4);b.writeUInt32LE(1,8);b.writeUInt32LE(4,12);
  assert.equal(e.dotty_patch_preview(src,23,dst,64),0);
  b.writeUInt32LE(1,0);b.write('aabx.js',16,'ascii');
  assert.equal(e.dotty_patch_preview(src,23,dst,7),0);
  assert.equal(e.dotty_patch_preview(src,23,dst,8),0);
  assert.equal(e.dotty_patch_preview(src,23,dst,64),1);
 }finally{e.blood_free(src,64);e.blood_free(dst,64);}
});

const raw=(file,before,after)=>'\x60\x60\x60dotty-patch\n'+JSON.stringify({v:1,file,before,after})+'\n\x60\x60\x60';
test('actual host review calls pure preview after target checks; no file changes or code execution',async()=>{
 const base=process.env.DOTTY_PREVIEW_FIXTURE_BASE||os.tmpdir();
 const root=await fs.mkdtemp(path.join(base,'dotty-preview-only-'));
 const folder=path.join(root,'selected'),outsideFolder=path.join(root,'outside');
 const file=path.join(folder,'demo.js'),outside=path.join(outsideFolder,'demo.js'),link=path.join(folder,'link.js'),junction=path.join(folder,'redirect');
 const source='\ufefflet sample=1;\r\n// ä 😀\r\n';
 await fs.mkdir(folder);await fs.mkdir(outsideFolder);
 await fs.writeFile(file,source);await fs.writeFile(outside,'let sample=1;');
 try{
  const plan=await review(folder,file,raw('demo.js','let sample=1;','let sample=2;'));
  const spec={before:'let sample=1;',after:'let sample=2;'};
  assert.deepEqual({next:plan.next,diff:plan.diff},reference.preview(source,'demo.js',spec));
  assert.equal(plan.text,source);assert.equal(plan.folder,folder);assert.equal(plan.file,file);assert.ok(Object.isFrozen(plan));
  assert.equal(await fs.readFile(file,'utf8'),source);
  await assert.rejects(review(folder,file,raw('other.js','let sample=1;','let sample=2;')),/target/);
  await assert.rejects(review(folder,outside,raw('demo.js','let sample=1;','let sample=2;')),/outside/);
  await fs.link(file,link);
  try{await assert.rejects(review(folder,file,raw('demo.js','let sample=1;','let sample=2;')),/file/);}
  finally{await fs.unlink(link);}
  if(process.platform==='win32'){
    await fs.symlink(outsideFolder,junction,'junction');
    try{await assert.rejects(review(folder,path.join(junction,'demo.js'),raw('redirect/demo.js','let sample=1;','let sample=2;')),/outside/);}
    finally{await fs.unlink(junction);}
  }
  assert.equal(await fs.readFile(file,'utf8'),source);
  assert.equal(await fs.readFile(outside,'utf8'),'let sample=1;');
 }finally{
  await fs.unlink(file);await fs.unlink(outside);await fs.rmdir(folder);await fs.rmdir(outsideFolder);await fs.rmdir(root);
 }
});


test('native preview cannot authorize a different diff or file mutation',async()=>{
 const {apply}=require('../project-actions.cjs'),previewModule=require('../patch-preview.cjs');
 const root=await fs.mkdtemp(path.join(os.tmpdir(),'dotty-preview-guard-'));
 const file=path.join(root,'demo.js');
 const source='let sample=1;\n';
 await fs.writeFile(file,source);
 const original=previewModule.preview;
 try{
  const valid=await review(root,file,raw('demo.js','let sample=1;','let sample=2;'));
  await assert.rejects(apply({...valid}),/changed/);
  previewModule.preview=()=>({next:'arbitrary replacement',diff:'- let sample=1;\n+ let sample=2;'});
  const invalid=await review(root,file,raw('demo.js','let sample=1;','let sample=2;'));
  await assert.rejects(apply(invalid),/changed/);
  assert.equal(await fs.readFile(file,'utf8'),source);
 }finally{previewModule.preview=original;await fs.unlink(file);await fs.rmdir(root);}
});
