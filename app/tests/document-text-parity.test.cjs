'use strict';
const {test}=require('node:test'),assert=require('node:assert/strict');
const {visual}=require('../protocol.js'),reference=require('../document-text-reference.cjs');
const {documentText,pdf}=require('../outputs.cjs');
const {loadCore}=require('../core.cjs');
const card=(type,fields)=>({v:1,type,title:'Title',...fields});
const raw=(item,before='',after='',eol='\n')=>[...(before?[before]:[]),'\x60\x60\x60dotty-visual',JSON.stringify(item),'\x60\x60\x60',...(after?[after]:[])].join(eol);
function field(value){const s=String(value),data=Buffer.from(s,'utf16le'),h=Buffer.alloc(2);h.writeUInt16LE(s.length);return Buffer.concat([h,data]);}
function frame({before,after,item}){
 let kind,rows;
 switch(item.type){
  case 'scene3d':kind=1;rows=item.objects.map(o=>[o.label,o.shape,...o.at]);break;
  case 'bar':kind=2;rows=item.bars;break;
  case 'table':kind=3;rows=[item.columns,...item.rows];break;
  case 'calculator':kind=4;rows=[[item.a,item.op,item.b]];break;
  default:kind=5;rows=(item.items||item.options).map(x=>[x]);
 }
 return Buffer.concat([Buffer.from([kind,0]),field(before),field(item.title),field(after),Buffer.from([rows.length,0]),...rows.flatMap(row=>[Buffer.from([row.length,0]),...row.map(field)])]);
}
function native(input,cap=Math.min(65536,input.length+2048)){
 const e=loadCore(),p=e.blood_alloc(Math.max(1,input.length),16)>>>0,q=e.blood_alloc(cap,16)>>>0;
 try{
  new Uint8Array(e.memory.buffer,p,input.length).set(input);
  const n=Number(e.dotty_document_text(p,input.length,q,cap));
  return n?Buffer.from(new Uint8Array(e.memory.buffer,q,n)):null;
 }finally{e.blood_free(q,cap);e.blood_free(p,Math.max(1,input.length));}
}
function parity(input){
 const expected=reference.documentText(input),parsed=visual(input);
 assert.ok(parsed,'fixture must match visual schema');
 assert.deepEqual(native(frame(parsed)),Buffer.from(expected,'utf16le'));
 assert.equal(documentText(input),expected);
}
const fixtures=[
 card('scene3d',{objects:[{label:'Sphere',shape:'sphere',at:[-0,1e-8,-2.5],size:1},{label:'Cube \ud800',shape:'cube',at:[2,-3,3],size:0.5}]}),
 card('bar',{bars:[['a',0],['b',5e-324],['c',1e9]]}),
 card('table',{columns:['A','B','C'],rows:[[1,-0,'\udfff'],[-1e-9,1e9,'\u{1f600}'],['x|y','a & b','\ufeff@']]}),
 card('calculator',{a:-5e-324,b:1e9,op:'/'}),
 card('checklist',{items:['a','\ud800','\u{1f600}']}),
 card('poll',{options:['a','b','\udfff']}),
 card('quiz',{options:['\u4e2d','\udfff','\u{1f600}'],answer:0}),
];
test('Native document text exact parity for every visual type, all line separators and UTF-16 code units',()=>{
 const surrounding=['',' \t ','\n\n','foo\r\nbar','\u4e2d\u{1f600}','\ud800','<untrusted> and &'];
 for(const item of fixtures)for(const before of surrounding)for(const after of surrounding)parity(raw(item,before,after,before==='foo\r\nbar'?'\r\n':'\n'));
 const max=card('table',{columns:['A','B','C','D','E'],rows:Array.from({length:20},(_,i)=>['a'.repeat(30),'\u4e2d'.repeat(25),i,-1/(i+1),'\u{1f600}'.repeat(10)])});
 parity(raw(max));
 parity(raw(fixtures[3],'x'.repeat(11000),'z'));
 const numbers=[0,-0,1e9,-1e9,1e-8,-1e-8,5e-324,-5e-324,Number.MIN_VALUE,Number.EPSILON,0.30000000000000004,100.23456789012344,-1.23e-8];
 for(const a of numbers)for(const op of ['+','-','*','/'])parity(raw(card('calculator',{a,b:-a,op})));
 for(const item of [undefined,null,42,'plain \ud800',{},'x'.repeat(13000),raw(card('unknown',{items:['A']})),raw(card('table',{columns:['A'],rows:[]}))])
  assert.equal(documentText(item),reference.documentText(item));
});
test('Native document frame rejects malformed row shapes, sizes, incomplete lengths and trailing bytes',()=>{
 const valid=frame(visual(raw(fixtures[0])));
 for(const b of [Buffer.alloc(0),Buffer.from([99]),valid.subarray(0,valid.length-1),Buffer.concat([valid,Buffer.from([0])]),Buffer.concat([Buffer.from([5,0]),field(''),field(''),field(''),Buffer.from([1,0,1,0]),field('A')]),Buffer.concat([Buffer.from([3,0]),field(''),field('A'),field(''),Buffer.from([2,0,2,0]),field('A'),field('B'),Buffer.from([1,0]),field('X')]),Buffer.concat([Buffer.from([4,0]),field(''),field('A'),field(''),Buffer.from([1,0,2,0]),field('1'),field('+')]),Buffer.concat([Buffer.from([5,0]),field(''),field('A'),field(''),Buffer.from([1,0,1,0]),field('x'.repeat(101))])])
  assert.equal(native(b,65536),null);
 assert.equal(native(valid,5),null);
});
test('Existing PDF entry point receives identical plain document string; no real browser window',async()=>{
 const input=raw(fixtures[2],'\ud800','& < >');
 const expected=reference.documentText(input);
 let executed='',destroyed=false;
 class FakeWindow {
  constructor(options){assert.equal(options.show,false);this.webContents={setWindowOpenHandler(){},on(){},executeJavaScript:async script=>{executed=script;},printToPDF:async()=>Buffer.from('%PDF-fixture')};}
  loadFile(){return Promise.resolve();}
  isDestroyed(){return false;}
  destroy(){destroyed=true;}
 }
 assert.deepEqual(await pdf(FakeWindow,input),Buffer.from('%PDF-fixture'));
 assert.equal(executed,"document.querySelector('main').textContent="+JSON.stringify(expected)+";void 0");
 assert.equal(destroyed,true);
 assert.deepEqual(Buffer.from(documentText(input)),Buffer.from(expected));
});
