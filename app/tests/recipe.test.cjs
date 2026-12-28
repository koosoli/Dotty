'use strict';
const test=require('node:test'),assert=require('node:assert/strict');
const fs=require('node:fs/promises'),path=require('node:path'),os=require('node:os');
const {validate,load,workflow}=require('../recipe.cjs');
const {saveRecipe}=require('../outputs.cjs');
const recipe={v:1,edge:640,format:'png',mode:'full'};
test('recipes accept only fixed operations and dimensions',()=>{
  assert.deepEqual(validate(recipe),recipe);
  for(const patch of [{v:2},{edge:'640'},{edge:-1},{edge:99999},{mode:'script'},
    {format:'../png'},{path:'input.png'},{command:'run'},{url:'https://example.org'}])
    assert.throws(()=>validate({...recipe,...patch}));
});
test('workspace recipes reject links, outside files and malformed data',async t=>{
  const root=await fs.mkdtemp(path.join(os.tmpdir(),'DottyRecipe-'));
  const dir=path.join(root,'workflows'),link=path.join(root,'redirect');
  const file=await saveRecipe(root,root,recipe);
  t.after(async()=>{await fs.unlink(file);await fs.rmdir(dir);await fs.rmdir(root);});
  assert.deepEqual(await load(dir,file),recipe);
  await assert.rejects(load(dir,path.join(root,path.basename(file))));
  await fs.symlink(dir,link,'junction');
  try{
    await assert.rejects(load(link,path.join(link,path.basename(file))));
  }finally{await fs.unlink(link);}
  for(const bad of ['{','null','x'.repeat(257),'{"v":1,"command":"run"}']){
    await fs.writeFile(file,bad);
    await assert.rejects(load(dir,file));
  }
});
test('cancel before recipe creation accesses no images',async()=>{
  await workflow({downloads:os.tmpdir(),root:'',tr:x=>x,ask:async()=>({response:2}),
    pick:()=>assert.fail(),reveal:()=>assert.fail()});
});
