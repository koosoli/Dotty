'use strict';
const {test}=require('node:test'),assert=require('node:assert/strict');
const fs=require('node:fs/promises'),path=require('node:path'),os=require('node:os');
const {patchSpec,review,apply,runCheck}=require('../project-actions.cjs');
const block=over=>'```dotty-patch\n'+JSON.stringify({v:1,file:'demo.js',before:'let a=1;',after:'let a=2;',...over})+'\n```';
async function fixture(t){
 const dir=await fs.mkdtemp(path.join(os.tmpdir(),'dotty-check-'));
 const file=path.join(dir,'demo.js');
 t.after(async()=>{await fs.unlink(file);await fs.rmdir(dir);});
 await fs.writeFile(file,'\ufefflet a=1;\r\n');
 return [dir,file];
}
test('strict one-block schema, no commands or invisible review content',()=>{
 for(const bad of [{v:2},{file:'../demo.js'},{file:'C:/demo.js'},{command:'x'},{after:'\u202e'}])
   assert.throws(()=>patchSpec(block(bad)));
 assert.throws(()=>patchSpec(block()+'\n'+block()));
});
test('review before write, preserve BOM and CRLF, undo and reject conflicting edits',async t=>{
 const [dir,file]=await fixture(t);
 const plan=await review(dir,file,block());
 assert.match(plan.diff,/- let a=1;\n\+ let a=2;/);
 assert.equal(await fs.readFile(file,'utf8'),'\ufefflet a=1;\r\n');
 await apply(plan);
 assert.equal(await fs.readFile(file,'utf8'),'\ufefflet a=2;\r\n');
 await apply(plan,true);
 assert.equal(await fs.readFile(file,'utf8'),'\ufefflet a=1;\r\n');
 await fs.writeFile(file,'unrelated');
 await assert.rejects(apply(plan),/changed/);
 await assert.rejects(apply(plan,true),/changed/);
 assert.equal(await fs.readFile(file,'utf8'),'unrelated');
});
test('decline or abort never starts an operation, check does not evaluate code',async t=>{
 const [dir,file]=await fixture(t);
 const ctrl=new AbortController();
 await fs.writeFile(file,"process.exit(55)");
 assert.equal(await runCheck(dir,file,()=>false,ctrl.signal),null);
 const result=await runCheck(dir,file,info=>{
   assert.equal(info.exe,process.execPath);assert.deepEqual(info.args,['--max-old-space-size=64','--check','-']);
   assert.equal(info.folder,dir);return true;
 },ctrl.signal);
 assert.equal(result.exitCode,0);
 await fs.writeFile(file,'const =');
 const failed=await runCheck(dir,file,()=>true,ctrl.signal);
 assert.ok(failed.stderr.length&&failed.exitCode!==0);
 ctrl.abort();assert.equal(await runCheck(dir,file,()=>true,ctrl.signal),null);
});

test('partial-line replacements and ambiguous targets are rejected',async t=>{
 const [dir,file]=await fixture(t);
 await assert.rejects(review(dir,file,block({before:'a=1'})));
 await fs.writeFile(file,'let a=1;\nlet a=1;\n');
 await assert.rejects(review(dir,file,block()));
});

test('undo retains five changes and checks identity',async t=>{
 const [dir,file]=await fixture(t);
 const stack=require('../project-actions.cjs').undoStack();
 for(let i=1;i<=6;i++){
   const plan=await review(dir,file,block({before:'let a='+i+';',after:'let a='+(i+1)+';'}));
   await apply(plan);stack.record(plan);
 }
 await assert.rejects(stack.revert({...stack.latest()}));
 for(let i=0;i<5;i++)await stack.revert(stack.latest());
 assert.equal(stack.latest(),undefined);
 assert.equal(await fs.readFile(file,'utf8'),'\ufefflet a=2;\r\n');
});
test('approved parsers never run source or resolve imports',async t=>{
 const [dir]=await fixture(t);
 for(const [ext,good,bad] of [
  ['json','{"a":1}','{"a":}'],['ts','const n: number = 4;process.exit(66)','const x: = ;'],
  ['mjs','import "missing";process.exit(77)','export const = 1']
 ]){
   const file=path.join(dir,'example.'+ext);
   try{
     for(const text of [good,bad]){
       await fs.writeFile(file,text);
       const result=await runCheck(dir,file,({args})=>!args.includes(text),new AbortController().signal);
       assert.equal(result.exitCode,text===good?0:1);
     }
   }finally{await fs.unlink(file);}
 }
});
