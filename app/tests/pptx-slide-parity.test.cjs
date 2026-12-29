'use strict';
const {test}=require('node:test'),assert=require('node:assert/strict');
const {slidesXml}=require('../pptx-slides.cjs'),reference=require('../pptx-slide-reference.cjs');
const {pptx,packSlides,slides}=require('../pptx.cjs');
const {loadCore}=require('../core.cjs');
const raw=pages=>'\x60\x60\x60dotty-slides\n'+JSON.stringify({v:1,slides:pages})+'\n\x60\x60\x60';
function field(value){const data=Buffer.isBuffer(value)?value:Buffer.from(value),b=Buffer.alloc(2);b.writeUInt16LE(data.length);return Buffer.concat([b,data]);}
function frame(pages){
 const parts=[Buffer.from([pages.length])];
 for(const p of pages)parts.push(Buffer.from([p.points.length]),field(p.title),...p.points.map(field));
 return Buffer.concat(parts);
}
function native(input,cap=65536){
 const e=loadCore(),p=e.blood_alloc(Math.max(1,input.length),16)>>>0,q=e.blood_alloc(cap,16)>>>0;
 try{
  new Uint8Array(e.memory.buffer,p,input.length).set(input);
  const n=Number(e.dotty_pptx_slides(p,input.length,q,cap));
  if(!n)return null;
  const bytes=Buffer.from(new Uint8Array(e.memory.buffer,q,n)),parts=[];
  let at=0;
  while(at<n){assert.ok(n-at>=4);const k=bytes.readUInt32LE(at);at+=4;assert.ok(k>0&&k<=n-at);parts.push(bytes.subarray(at,at+k));at+=k;}
  return parts;
 }finally{e.blood_free(q,cap);e.blood_free(p,Math.max(1,input.length));}
}
function parity(pages,whole=false){
 const expected=reference.slidesXml(pages);
 assert.deepEqual(native(frame(pages)),expected.map(s=>Buffer.from(s)));
 assert.deepEqual(slidesXml(pages),expected);
 if(whole)assert.deepEqual(pptx(raw(pages)),packSlides(pages,expected));
}
test('PPTX native slide XML exact parity for geometry, text escaping, numbering, Unicode and complete archives',()=>{
 const samples=[' & ','a&b','&&&&&','a"\x27b','中文','\u00e9','\u{1f600}','\u{20000}','x\u2028y','\ufeff@a','\uff1d+','_x0041_','\u0000200'.slice(1)];
 for(const s of samples)parity([{title:s,points:[s,'A & B']}],true);
 for(let n=1;n<=8;n++)for(let points=1;points<=4;points++)
  parity(Array.from({length:n},(_,i)=>({title:'Deck '+(i+1),points:Array.from({length:points},(_,j)=>'Item & '+j+' \u{1f600}')})),true);
 const prefixes=['x','_', '\u00a0','\u1680','\u2000','\u202f','\u3000','\u{1f600}','\u4e2d'];
 for(const ws of prefixes)for(let ch=32;ch<=126;ch++){
  if(ch===60||ch===62||ch===92)continue;
  parity([{title:'Title',points:[ws+String.fromCharCode(ch)+'a']}]);
 }
 const max=Array.from({length:8},()=>({title:'&'.repeat(42),points:Array(4).fill('&'.repeat(68))}));
 parity(max,true);
 const utf8max=Array.from({length:8},()=>({title:'\u4e2d'.repeat(42),points:Array(4).fill('\u4e2d'.repeat(68))}));
 parity(utf8max,true);
 const astral=Array.from({length:8},()=>({title:'\u{1f600}'.repeat(21),points:Array(4).fill('\u{20000}'.repeat(34))}));
 parity(astral,true);
 assert.ok(pptx(raw(max)).length<=65536);
 assert.ok(pptx(raw([{title:'A & B',points:['C & D']}])).includes('A &amp; B'));
 for(const marker of ['TargetMode','vbaProject','oleObject','<a:hlinkClick'])
  assert.ok(!pptx(raw(max)).includes(marker));
});
test('PPTX ABI rejects malformed framing and raw XML, controls, invalid UTF-8 and bidi markers',()=>{
 const valid=frame([{title:'A',points:['B']}]);
 assert.equal(native(valid,5),null);
 for(const b of [Buffer.alloc(0),Buffer.from([0]),Buffer.from([9]),Buffer.from([1,0]),Buffer.from([1,5]),Buffer.from([1,1,0,0]),Buffer.from([1,1,7,0,65]),valid.subarray(0,valid.length-1),Buffer.concat([valid,Buffer.from([0])]),frame([{title:'a'.repeat(127),points:['B']}]),frame([{title:'A',points:['b'.repeat(205)]}])])assert.equal(native(b),null);
 for(const bad of ['<tag>','x>y','a\\b','\u0000','\u001f','\ufffe','\uffff','\u202a','\u202e','\u2066','\u2069',Buffer.from([0xff]),Buffer.from([0xed,0xa0,0x80]),Buffer.from([0xf4,0x90,0x80,0x80])])
  assert.equal(native(Buffer.concat([Buffer.from([1,1]),field('A'),field(bad)])),null);
 for(const invalid of ['https://example.net','www.example.net','mailto:a@b','a\\b','<tag>','\u202e','\uffff','\ud800'])
  assert.throws(()=>pptx(raw([{title:invalid,points:['B']}])) ,/slides/);
});
