'use strict';
const {test}=require('node:test'),assert=require('node:assert/strict');
const fs=require('node:fs/promises'),os=require('node:os'),path=require('node:path');
const {destination,store,documentText,csv,pngCopy}=require('../outputs.cjs');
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
 const junction=path.join(downloads,'redirect');
 await fs.symlink(custom,junction,'junction');
 try{await assert.rejects(store(downloads,junction,'txt',Buffer.from('blocked')));}
 finally{await fs.unlink(junction);}
});
test('reject invalid and oversized PNG before decoding',()=>{
 assert.throws(()=>pngCopy(null,Buffer.from('bad')),/png/);
 const data=Buffer.alloc(33);Buffer.from('89504e470d0a1a0a0000000d49484452','hex').copy(data);
 data.writeUInt32BE(7000,16);data.writeUInt32BE(7000,20);
 assert.throws(()=>pngCopy(null,data),/dimensions/);
});
