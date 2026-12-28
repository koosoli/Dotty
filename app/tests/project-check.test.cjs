'use strict';
const {test}=require('node:test'),assert=require('node:assert/strict');
const fs=require('node:fs/promises'),path=require('node:path'),os=require('node:os');
const {check}=require('../project-check.cjs');
test('isolated project check never runs code or crosses folder boundaries',async t=>{
 const dir=await fs.mkdtemp(path.join(os.tmpdir(),'dotty-fixture-'));
 const root=path.join(dir,'demo'),file=path.join(root,'check.js');
 await fs.mkdir(root);
 const outside=path.join(dir,'other.js'),link=path.join(root,'linked.js');
 t.after(async()=>{
   for(const f of [link,file,outside])await fs.unlink(f).catch(()=>{});
   await fs.rmdir(root);await fs.rmdir(dir);
 });
 await fs.writeFile(file,"throw Error('do not execute')");
 assert.equal(await check(root,file),true);
 await fs.writeFile(file,'const =');
 assert.equal(await check(root,file),false);
 await fs.writeFile(outside,'1');
 await assert.rejects(check(root,outside));
 await fs.link(outside,link);
 await assert.rejects(check(root,link));
 await fs.writeFile(file,' '.repeat(262145));
 await assert.rejects(check(root,file));
});
