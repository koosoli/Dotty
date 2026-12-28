'use strict';
const test=require('node:test'),assert=require('node:assert/strict');
const {createBoard}=require('../pins.cjs');
const fs=require('node:fs/promises'),os=require('node:os'),path=require('node:path');
test('no plaintext fallback, bounded pins, conflict handling and explicit delete',async t=>{
 const dir=await fs.mkdtemp(path.join(os.tmpdir(),'dotty-pins-'));
 const file=path.join(dir,'dotty-pins-v1.bin');
 t.after(async()=>{await fs.unlink(file).catch(()=>{});await fs.rmdir(dir);});
 await assert.rejects(createBoard(dir,{isAsyncEncryptionAvailable:()=>false}).add('fixture'),/locked/);
 assert.deepEqual(await fs.readdir(dir),[]);
 // Serialization double only. The Electron smoke test exercises OS encryption.
 const mock={isAsyncEncryptionAvailable:()=>true,encryptStringAsync:async s=>Buffer.from(s),decryptStringAsync:async b=>({result:b.toString()})};
 const board=createBoard(dir,mock);
 for(let i=0;i<12;i++)await board.add('Pin '+i);
 await board.add('Pin 0');
 await assert.rejects(board.add('extra'),/full/);
 await assert.rejects(board.remove(0,'Pin 0'),/changed/);
 const reopened=createBoard(dir,mock);
 assert.equal((await reopened.list()).length,12);
 for(let i=11;i>=0;i--)await reopened.remove(0,'Pin '+i);
 assert.deepEqual(await fs.readdir(dir),[]);
 await fs.writeFile(file,'bad');
 await assert.rejects(board.add('new'));
 assert.equal(await fs.readFile(file,'utf8'),'bad');
});
