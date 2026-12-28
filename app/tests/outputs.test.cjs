'use strict';
const {test}=require('node:test'),assert=require('node:assert/strict');
const fs=require('node:fs/promises'),os=require('node:os'),path=require('node:path');
const {xlsx,destination,store,documentText,csv,pngCopy}=require('../outputs.cjs');
const table='```dotty-visual\n'+JSON.stringify({v:1,type:'table',title:'Report',columns:['Text','Value'],rows:[['  =SUM(A1)',-8],['a"b','@test']]})+'\n```';
test('CSV quotes, escapes spreadsheet formulas and preserves numeric values',()=>{
 const data=csv(table).toString();
 assert.match(data,/"'  =SUM\(A1\)","-8"/);
 assert.match(data,/"a""b","'@test"/);
 assert.ok(documentText(table).includes('Report'));
 assert.throws(()=>csv('no table'));
});
test('default localized and custom output paths, atomic non-overwriting copies',async t=>{
 const downloads=await fs.mkdtemp(path.join(os.tmpdir(),'Downloads-local-'));
 const custom=path.join(downloads,'chosen');await fs.mkdir(custom);
 const saved=[];
 t.after(async()=>{
   for(const file of saved)await fs.unlink(file);
   for(const dir of [destination(downloads,''),path.join(downloads,'Dotty'),path.join(custom,'outputs'),custom,downloads])await fs.rmdir(dir);
 });
 for(const root of ['',custom,custom]){
   const file=await store(downloads,root,'txt',Buffer.from('demo'));
   saved.push(file);assert.equal(path.dirname(file),destination(downloads,root));
   assert.equal(await fs.readFile(file,'utf8'),'demo');
 }
 assert.equal(new Set(saved).size,3);
 assert.throws(()=>destination(downloads,'../temp'));
 await assert.rejects(store(downloads,custom,'../exe',Buffer.from('demo')));
 const bytes=xlsx(table);
 for(let i=0;i<2;i++)saved.push(await store(downloads,custom,'xlsx',bytes));
 assert.notEqual(saved.at(-1),saved.at(-2));
 assert.deepEqual(await fs.readFile(saved.at(-2)),bytes);
 const deck=makeDeck([{title:'One',points:['A']}]);
 for(let i=0;i<2;i++)saved.push(await store(downloads,custom,'pptx',pptx(deck)));
 assert.notEqual(saved.at(-1),saved.at(-2));
 assert.deepEqual(await fs.readFile(saved.at(-2)),pptx(deck));
 for(let i=0;i<2;i++)saved.push(await store(downloads,custom,'jpg',Buffer.from('fixture')));
 assert.notEqual(saved.at(-1),saved.at(-2));
 const junction=path.join(downloads,'redirect');
 await fs.symlink(custom,junction,'junction');
 try{await assert.rejects(store(downloads,junction,'jpg',bytes));await assert.rejects(store(downloads,junction,'pptx',pptx(deck)));await assert.rejects(store(downloads,junction,'xlsx',bytes));}
 finally{await fs.unlink(junction);}
});
test('reject invalid and oversized PNG before decoding',()=>{
 assert.throws(()=>pngCopy(null,Buffer.from('bad')),/png/);
 const data=Buffer.alloc(33);Buffer.from('89504e470d0a1a0a0000000d49484452','hex').copy(data);
 data.writeUInt32BE(7000,16);data.writeUInt32BE(7000,20);
 assert.throws(()=>pngCopy(null,data),/dimensions/);
});

test('bounded XLSX contains only fixed relationships and literal strings',()=>{
 const bytes=xlsx(table);
 assert.ok(bytes.length<=65536);
 assert.ok(bytes.includes('xml:space="preserve">  =SUM(A1)</t>'));
 assert.ok(bytes.includes('<v>-8</v>'));
 for(const token of ['<f>','External','vbaProject','hyperlink'])assert.ok(!bytes.includes(token));
 assert.ok(xlsx(table.replace('@test','& _x0041_')).includes('&amp; _x005F_x0041_'));
 const data=JSON.parse(table.split('\n')[1]);
 for(const rows of [Array(21).fill(['x',1]),[['x']],[[1,'x'.repeat(101)]]]){
   assert.throws(()=>xlsx(table.replace(JSON.stringify(data),JSON.stringify({...data,rows}))));
 }
 assert.throws(()=>xlsx(table.repeat(200)));
});

const {pptx}=require('../pptx.cjs');
const makeDeck=slides=>'```dotty-slides\n'+JSON.stringify({v:1,slides})+'\n```';
test('PPTX bounds, escaped text and no external relationships',()=>{
 const slide={title:'A & B',points:['Result']};
 const bytes=pptx(makeDeck(Array(8).fill({...slide,points:Array(4).fill('&'.repeat(68))})));
 assert.ok(bytes.length<=65536&&bytes.includes('A &amp; B'));
 for(const key of ['TargetMode','vbaProject','oleObject','<a:hlinkClick'])assert.ok(!bytes.includes(key));
 for(const slides of [[],Array(9).fill(slide),[{...slide,path:'../a'}],[{...slide,points:Array(5).fill('x')}],
   ...['https://example.org','file:///test','<script>','x'.repeat(43),'\u0000'].map(title=>[{...slide,title}])])
   assert.throws(()=>pptx(makeDeck(slides)));
});

test('centered image bounds and invalid headers',async()=>{
 const {bounds,dimensions,readImage}=require('../image-copy.cjs');
 assert.deepEqual(bounds({width:64,height:32},'wide'),{x:8,y:2,width:48,height:27});
 for(const width of [0,-1,1,1.5,8193,NaN])assert.throws(()=>bounds({width,height:32},'wide'));
 assert.throws(()=>bounds({width:32,height:32},'unknown'));
 const b=Buffer.alloc(40);b.write('ffd8ffc0001108ffffffff','hex');
 assert.throws(()=>dimensions(b));
 b.writeUInt16BE(65535,4);assert.throws(()=>dimensions(b));
 await assert.rejects(readImage('//server/share/a.jpg'),/path/);
});
