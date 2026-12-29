'use strict';
const test=require('node:test'),assert=require('node:assert/strict');
const {csv}=require('../outputs.cjs'),reference=require('../csv-reference.cjs');
const {loadCore}=require('../core.cjs');
const raw=(columns,rows)=>'\x60\x60\x60dotty-visual\n'+JSON.stringify({v:1,type:'table',title:'CSV',columns,rows})+'\n\x60\x60\x60';
function frame(columns,rows){
 const parts=[];
 for(const row of [columns,...rows])for(let i=0;i<row.length;i++){
   const v=row[i],data=Buffer.from(String(v)),h=Buffer.alloc(3);
   h[0]=(typeof v==='string'?1:0)|(i===row.length-1?2:0);h.writeUInt16LE(data.length,1);parts.push(h,data);
 }
 return Buffer.concat(parts);
}
function native(input,cap=2*input.length+3){
 const e=loadCore(),p=e.blood_alloc(Math.max(1,input.length),16)>>>0,q=e.blood_alloc(cap,16)>>>0;
 try{
  new Uint8Array(e.memory.buffer,p,input.length).set(input);
  const n=Number(e.dotty_csv_table(p,input.length,q,cap));
  return n?Buffer.from(new Uint8Array(e.memory.buffer,q,n)):null;
 }finally{e.blood_free(q,cap);e.blood_free(p,Math.max(1,input.length));}
}
function parity(columns,rows){
 const input=raw(columns,rows),expected=reference.csv(input);
 assert.deepEqual(native(frame(columns,rows)),expected);
 assert.deepEqual(csv(input),expected);
}
test('CSV native exact parity for all printable ASCII, Unicode spaces, and numeric types',()=>{
 const prefixes=['',' ','  ','\u00a0','\u1680',...Array.from({length:11},(_,i)=>String.fromCodePoint(0x2000+i)),'\u2028','\u2029','\u202f','\u205f','\u3000','\ufeff','\u200b','\u0085','猫','😀'];
 for(const ws of prefixes)for(let char=32;char<=126;char++){
  if(char===60||char===62)continue;
  const text=ws+String.fromCharCode(char)+'a';
  parity(['Text','Number'],[[text,-8]]);
 }
 for(const ws of prefixes)for(const c of ['\uff1d','\uff0b','\uff0d','\uff20','\uff0c','\uff12'])parity(['A'],[[ws+c+'a']]);
 parity(['A','B','C','D','E'],[['=formula','a"b',0,-0,1e-8],['-123','Comma, text','é','😀',1e9]]);
 parity(['A','B','C','D','E'],Array.from({length:20},(_,i)=>['"'.repeat(20),'猫'.repeat(40),'a'.repeat(40),'@example',-i]));
});
test('CSV frame rejects malformed, ragged, oversized and insufficient buffers',()=>{
 for(const b of [Buffer.alloc(0),Buffer.from([3]),Buffer.from([7,1,0,65]),Buffer.from([3,5,0,65]),frame(['A','B'],[['one']]),frame(['A'],Array.from({length:21},()=>['B'])),frame(['A','B','C','D','E','F'],[['A','B','C','D','E','F']])])assert.equal(native(b,1024),null);
 assert.equal(native(frame(['A'],[['B']]),3),null);
 for(const input of ['no table',raw(['A'],[]),raw(['A'],[['bad<']]),raw(['A'],[['a'.repeat(101)]])])assert.throws(()=>csv(input),/table/);
});
