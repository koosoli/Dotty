'use strict';
const test=require('node:test');
const assert=require('node:assert/strict');
const reference=require('../speech-text-reference.cjs');
const native=require('../speech-text.cjs');
const {loadCore}=require('../core.cjs');
const prefs={language:'de',speechEngine:'auto'};

test('speech eligibility matches exact existing Unicode regex for every UTF16 code unit',()=>{
 const e=loadCore(),p=e.blood_alloc(2,16)>>>0;assert.ok(p);
 try{
  const v=new DataView(e.memory.buffer,p,2);
  for(let i=0;i<65536;i++){
   v.setUint16(0,i,true);
   const text=String.fromCharCode(i);
   assert.equal(e.dotty_speech_text_eligible(p,1)===1,reference.eligible(text,prefs),'code unit '+i);
  }
 }finally{e.blood_free(p,2);}
 const samples=['','Hallo','A+B',' \u00a0\u1680\u2000\u200a\u2028\u2029\u202f\u205f\u3000\ufeff ', 'äöüÄÖÜß', 'é', 'a'.repeat(349),'a'.repeat(350),'a'.repeat(351),'👋','\ud800', '\udfff', 'abc\u0000def', '#', 'A-B','https://example.org','\u0085','\u180e','\u200b'];
 for(const text of samples)for(const language of ['de','en','fr'])for(const speechEngine of ['auto','nano','windows','official',undefined]){
   const p={language,speechEngine};
   assert.equal(native.eligible(text,p),reference.eligible(text,p));
 }
});
function expectedParts(text){return reference.segments(text)}
function directSegments(text){
 const spoken=native.normalized(text);
 if(!spoken.length)return [text];
 const e=loadCore(),bytes=Buffer.from(spoken,'utf16le');
 const cap=Math.min(1024,Math.floor((spoken.length+1)/2)),p=e.blood_alloc(bytes.length,16)>>>0,q=e.blood_alloc(cap*4,16)>>>0;
 try{
  new Uint8Array(e.memory.buffer,p,bytes.length).set(bytes);
  const count=e.dotty_speech_segments(p,spoken.length,q,cap);
  assert.ok(count>0&&count<=cap,'direct native segmentation must succeed');
  const v=new DataView(e.memory.buffer,q,count*4);let at=0;
  const list=[];
  for(let i=0;i<count;i++){const end=v.getUint32(i*4,true);assert.ok(end>at);list.push(spoken.slice(at,end));at=end+1;}
  assert.equal(at,spoken.length+1);return list;
 }finally{e.blood_free(q,cap*4);e.blood_free(p,bytes.length);}
}
test('segment boundaries match old JS text including surrogate and markdown edge cases',()=>{
 let seed=12787;const rnd=()=>((seed=(Math.imul(seed,1664525)+1013904223)>>>0)/4294967296);
 const words=['a','b','Hallo','**Moin**','**','## Aufgabe','\u00a0','Straße.','e-mail','–','—','...','…','„Hallo“','\ud800','\udfff','🎥','中文','\u0085','\u200b','?','a'.repeat(99),'b'.repeat(100)+'!','c'.repeat(204),'d'.repeat(205),'e'.repeat(206), 'w'.repeat(350)];
 const fixtures=['',' ','\r\n','\uFEFF ',' **x** \n## check\n- Test','\u0085', ' **' , '👋'.repeat(120), 'x'.repeat(12000), '…'.repeat(12000), ('a'.repeat(205)+' ' + 'b. ').repeat(50), 'a'.repeat(99)+'! x', 'a'.repeat(98)+'! x', 'a'.repeat(204)+' x', 'a'.repeat(203)+' x'];
 for(let i=0;i<1200;i++){
  const n=1+Math.floor(rnd()*30);
  const s=Array.from({length:n},()=>words[Math.floor(rnd()*words.length)]).join([' ','\n','\r\n','\u2028','   ','\u3000'][Math.floor(rnd()*6)]);
  fixtures.push(s);
 }
 for(const s of fixtures){
  const exp=expectedParts(s);
  assert.deepEqual(native.segments(s),exp);
  assert.deepEqual(directSegments(s),exp);
 }
});
test('native segment API rejects malformed and insufficient destination',()=>{
 const e=loadCore(),q=e.blood_alloc(16,16)>>>0;
 for(const [text,cap] of [['',1],[' a',2],['a  b',3],['a ',2],['a'.repeat(205)+' b',1],['a'.repeat(36001),2]]){
   const b=Buffer.from(text,'utf16le'),p=e.blood_alloc(Math.max(1,b.length),16)>>>0;
   try{new Uint8Array(e.memory.buffer,p,b.length).set(b);assert.equal(e.dotty_speech_segments(p,text.length,q,cap),0);}finally{e.blood_free(p,Math.max(1,b.length));}
 }
 e.blood_free(q,16);
});
