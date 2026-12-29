'use strict';
const {test}=require('node:test'),assert=require('node:assert/strict');
const {rows}=require('../xlsx-rows.cjs'),reference=require('../xlsx-rows-reference.cjs');
const {xlsx,packRows}=require('../xlsx.cjs');
const {loadCore}=require('../core.cjs');
const card=(columns,rows)=>({v:1,type:'table',title:'Worksheet',columns,rows});
const raw=item=>'\x60\x60\x60dotty-visual\n'+JSON.stringify(item)+'\n\x60\x60\x60';
function record(flags,data){
 const b=Buffer.isBuffer(data)?data:Buffer.from(String(data));
 const h=Buffer.alloc(3);h[0]=flags;h.writeUInt16LE(b.length,1);return Buffer.concat([h,b]);
}
function frame(item){
 const parts=[];
 for(const row of [item.columns,...item.rows])for(let i=0;i<row.length;i++)
  parts.push(record((typeof row[i]==='string'?1:0)|(i===row.length-1?2:0),row[i]));
 return Buffer.concat(parts);
}
function native(input,cap=Math.min(65536,5*input.length+120*(input.length/3)+256)){
 const e=loadCore(),p=e.blood_alloc(Math.max(1,input.length),16)>>>0,q=e.blood_alloc(cap,16)>>>0;
 try{
  new Uint8Array(e.memory.buffer,p,input.length).set(input);
  const n=Number(e.dotty_xlsx_rows(p,input.length,q,cap));
  return n?Buffer.from(new Uint8Array(e.memory.buffer,q,n)):null;
 }finally{e.blood_free(q,cap);e.blood_free(p,Math.max(1,input.length));}
}
function parity(item,whole=false){
 const expected=reference.rows(item);
 const actual=native(frame(item));
 assert.deepEqual(actual,Buffer.from(expected));
 assert.equal(rows(item),expected);
 if(whole)assert.deepEqual(xlsx(raw(item)),packRows(expected));
}
test('Worksheet native and host adapter preserve XML literals, OOXML escape tokens and exact JS numbers',()=>{
 const samples=[' & ','_<>&','_XaaBB_','_x0041_x0042_','_x000A_','a_x000A_&&','_xg000_','__x005F_','_x004_','=formula','+4','@a','-1','a"\x27b','中文','\u00e9','\u{1f600}','\u{20000}','\u2028','\ufeff@a','\uff1d+','\u0000200'.slice(1)];
 for(const s of samples)parity(card(['Text','Number'],[[s,-8]]));
 const prefixes=['x','_', '\u00a0','\u1680','\u2000','\u202f','\u3000','\u{1f600}','\u4e2d'];
 for(const ws of prefixes)for(let ch=32;ch<=126;ch++)
  parity(card(['Text','Number'],[[ws+String.fromCharCode(ch)+'a',Math.sin(ch)]]));
 const numbers=[0,-0,1e9,-1e9,1e-8,-1e-8,5e-324,-5e-324,Number.MIN_VALUE,Number.EPSILON,0.30000000000000004,100.23456789012344,-1.23e-8,1234567.8901234567];
 for(let i=0;i<numbers.length;i++)parity(card(['A','B','C'],[['_x0041_x0042_',numbers[i],1/(i+1)]]),true);
 parity(card(['A','B','C','D','E'],Array.from({length:20},(_,i)=>['\u{1f600}','&'.repeat(20),'_X0041_','\u4e2d\u8001',-i])),true);
 parity(card(['A','B'],[['& _X41af_',-8],['\u{1f600}',5e-324]]),true);
 const max=card(['Text','Value'],Array.from({length:20},(_,i)=>['&'.repeat(100),-i]));
 parity(max,true);
 assert.ok(xlsx(raw(max)).includes('xml:space="preserve">'));
 assert.ok(xlsx(raw(card(['A'],[['=SUM(A1)']]))).includes('=SUM(A1)'));
});
test('Worksheet ABI rejects invalid framing, invalid UTF-8/controls and numeric markup',()=>{
 const valid=frame(card(['A'],[['B']]));
 assert.equal(native(valid,5),null);
 for(const b of [Buffer.alloc(0),Buffer.from([3]),Buffer.from([7,1,0,65]),Buffer.from([3,5,0,65]),frame(card(['A','B'],[['one']])),frame(card(['A'],Array.from({length:21},()=>['B']))),frame(card(['A','B','C','D','E','F'],[['A','B','C','D','E','F']])),frame(card([1],[[2]])),Buffer.concat([record(3,'A'),record(3,Buffer.alloc(401,65))])])
  assert.equal(native(b,65536),null);
 for(const invalid of ['\u0000','\u001f','\ufffe','\uffff'])assert.equal(native(Buffer.concat([record(3,'A'),record(3,invalid)]),65536),null);
 for(const invalid of [[0xc0,0x80],[0xed,0xa0,0x80],[0xf4,0x90,0x80,0x80],[0xc3],[0xf0,0x80,0x80,0x80],[0x80]])
  assert.equal(native(Buffer.concat([record(3,'A'),record(3,Buffer.from(invalid))]),65536),null);
 for(const invalid of ['<v>','1</v>','1e','--2','+2','01','NaN','Infinity','1.','-.2','1e-'])
  assert.equal(native(Buffer.concat([record(3,'A'),record(2,invalid)]),65536),null);
 for(const invalid of ['\ufffe','\uffff','\ud800','\udfff'])
  assert.throws(()=>xlsx(raw(card(['A'],[[invalid]]))),/xlsx text/);
});
