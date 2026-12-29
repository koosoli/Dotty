const {test}=require('node:test'),assert=require('node:assert/strict');
const e=require('../core.cjs').loadCore(),native=require('../bubble-size.cjs'),ref=require('../bubble-size-reference.cjs');
test('Blood bubble sizing matches reference for text, Unicode, newline, image and boundaries',()=>{
 for(const k of ['dotty_bubble_width','dotty_bubble_columns','dotty_bubble_lines','dotty_bubble_height','dotty_fitted_bubble'])assert.equal(typeof e[k],'function');
 const messages=[null,undefined,42,'','  ','🌸🐰','one\r\ntwo','A\n\nB','\uD800','こんにちは '+ 'é'.repeat(12000),'x'.repeat(11999)+'😀','x'.repeat(15000),'\n'.repeat(10000)+'end'];
 for(let len=0;len<=550;len++){messages.push('x'.repeat(len),('犬😀 '.repeat(len)).trim());}
 for(const p of ['reply','peek'])for(const image of [false,true])for(const text of messages){
  const expected=ref.bubbleSize(p,text,image);assert.deepEqual(native.bubbleSize(p,text,image),expected);
  const raw=typeof text==='string'?text.trim().slice(0,12000):'',peek=p==='peek'?1:0;const width=e.dotty_bubble_width(peek,Array.from(raw).length);assert.equal(width,expected[0]);
  const columns=e.dotty_bubble_columns(width),lines=raw.split(/\r?\n/).reduce((n,line)=>n+e.dotty_bubble_lines(Array.from(line).length,columns),0);
  assert.equal(e.dotty_bubble_height(peek,lines,image?1:0),expected[1]);
 }
});
test('Blood measured fitting preserves float and invalid input behaviour',()=>{let count=0;for(const panel of ['reply','peek'])for(const current of [215,320,400.5,650,800])for(const viewport of [0,11.9,12,30,125.5,250,900])for(const content of [-1,0,10,22,125.5,450,2000])for(const limit of [100,215,320,620.9,700,1100]){const args=[panel,current,viewport,content,limit];const expected=ref.fittedHeight(...args);assert.equal(native.fittedHeight(...args),expected);assert.equal(e.dotty_fitted_bubble(panel==='peek'?1:0,current,viewport,content,limit),expected);count++;}assert.equal(count,2940);for(const n of [NaN,Infinity,-Infinity,10000000])assert.equal(native.fittedHeight('reply',400,80,n,700),ref.fittedHeight('reply',400,80,n,700));});
