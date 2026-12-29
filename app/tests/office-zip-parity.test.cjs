'use strict';
const test=require('node:test'),assert=require('node:assert/strict');
const {crc32}=require('node:zlib');
const A=require('../office-zip.cjs'),R=require('../office-zip-reference.cjs');
const {loadCore}=require('../core.cjs');
function direct(parts){
 const chunks=[];
 for(const [name,value] of Object.entries(parts)){
   const n=Buffer.from(name),d=Buffer.from(value),header=Buffer.alloc(6);
   header.writeUInt16LE(n.length);header.writeUInt32LE(d.length,2);
   chunks.push(header,n,d);
 }
 const input=Buffer.concat(chunks),expected=R.archive(parts);
 const e=loadCore(),p=e.blood_alloc(Math.max(1,input.length),16)>>>0,q=e.blood_alloc(expected.length,16)>>>0;
 try{
   new Uint8Array(e.memory.buffer,p,input.length).set(input);
   new Uint8Array(e.memory.buffer,q,expected.length).fill(255);
   assert.equal(Number(e.dotty_office_archive(p,input.length,q,expected.length)),expected.length);
   assert.deepEqual(Buffer.from(new Uint8Array(e.memory.buffer,q,expected.length)),expected);
   assert.deepEqual(A.archive(parts),expected);
 }finally{e.blood_free(q,expected.length);e.blood_free(p,Math.max(1,input.length));}
}
test('native ZIP byte-for-byte identical with old OOXML storage, Unicode and empty files',()=>{
 direct({});
 const texts=['','ASCII','Grüße & café','猫 😀','x'.repeat(100),'\\r\\n','é'.repeat(100),'\u0000'];
 let seed=1103515245;
 for(let i=0;i<200;i++){
  const parts={};
  for(let n=0;n<i%29+1;n++){
   seed=(Math.imul(seed,1664525)+1013904223)>>>0;
   parts['p'+n+'/part'+i+'.xml']=texts[seed%texts.length].repeat(seed%7);
  }
  direct(parts);
 }
 direct({'x.xml':'x'.repeat(65536-22-76-10)});
 assert.throws(()=>A.archive({'x.xml':'x'.repeat(65536-22-76-9)}),/office size/);
});
test('CRC32 direct parity, malformed frame and insufficient output rejected',()=>{
 const e=loadCore(),p=e.blood_alloc(1024,16)>>>0,q=e.blood_alloc(256,16)>>>0;
 try{
  for(let n=0;n<=1024;n+=7){
   const b=Buffer.from(Array.from({length:n},(_,i)=>(i*31+n*13)&255));
   new Uint8Array(e.memory.buffer,p,n).set(b);
   assert.equal(e.dotty_zip_crc32(p,n)>>>0,crc32(b));
  }
  for(const s of [Buffer.from([1]),Buffer.from([1,0,255,255,255,255,65]),Buffer.from([1,0,0,0,0,0,9]),Buffer.from([4,0,0,0,0,0,65])]){
   new Uint8Array(e.memory.buffer,p,s.length).set(s);
   assert.equal(e.dotty_office_archive(p,s.length,q,256),0n);
  }
  assert.equal(e.dotty_office_archive(p,0,q,21),0n);
 }finally{e.blood_free(q,256);e.blood_free(p,1024);}
});
test('large OOXML archive does not increase shared resident memory',()=>{
 const e=loadCore(),before=e.memory.buffer.byteLength;
 const parts={'ppt/slides/s0.xml':'x'.repeat(32000)};
 for(let i=0;i<20;i++)assert.deepEqual(A.archive(parts),R.archive(parts));
 assert.equal(e.memory.buffer.byteLength,before);
});
