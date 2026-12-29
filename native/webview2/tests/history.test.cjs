const appSource=require('node:path').resolve(process.env.DOTTY_NATIVE_APP_DIR||require('node:path').join(__dirname,'../../../app'));
const {test}=require('node:test'),assert=require('node:assert/strict'),vm=require('node:vm');
const {historyScript}=require(require('node:path').join(appSource,'history-bridge.cjs'));
const url='https://chatgpt.com/dots?id=personal123';
function fixture(rows,href=url,roots=1){const visible={getClientRects:()=>[{}],closest:()=>null};const row=({self=false,text,hidden=false})=>({...visible,getClientRects:()=>hidden?[]:[{}],classList:{contains:()=>self},querySelector:()=>({...visible,innerText:text})});const main={...visible,querySelectorAll:()=>rows.map(row)};return JSON.parse(JSON.stringify(vm.runInNewContext(historyScript(url),{URL,location:{href},document:{querySelectorAll:()=>Array(roots).fill(main)}})));}
test('history reads the loaded exact personal Dot only, with roles and caps',()=>{let r=fixture([{self:true,text:'Hello'},{text:'Hi'},{hidden:true,text:'not visible'}]);assert.deepEqual(r,{ok:true,messages:[{role:'user',text:'Hello'},{role:'assistant',text:'Hi'}]});assert.equal(fixture(Array.from({length:80},(_,i)=>({text:String(i)}))).messages.length,60);assert.equal(fixture([{text:'x'.repeat(14000)}]).messages[0].text.length,12001);});
test('wrong Dot and ambiguous roots refuse history',()=>{assert.equal(fixture([{text:'secret'}],'https://chatgpt.com/dots?id=other123').ok,false);assert.equal(fixture([{text:'secret'}],url,2).ok,false);});
// Native transport consumes only the exact existing DOM fixture output.
test('native history wire consumes exact loaded official rows; stale routes rejected',()=>{
 const {spawnSync}=require('node:child_process'),path=require('node:path');
 const run=r=>spawnSync(path.join(process.env.DOTTY_NATIVE_FIXTURE_DIR||path.join(__dirname,'..'),'transport-fixture.exe'),['history'],{input:JSON.stringify(r),windowsHide:true,maxBuffer:4*1024*1024});
 const rows=[{self:true,text:'Hello é'},{text:'Hi 🌍'},{hidden:true,text:'wrong'}];
 const r=run(fixture(rows));assert.equal(r.status,0);
 const b=r.stdout;let p=0;const take=()=>{const v=b.readUInt32LE(p);p+=4;return v;};
 assert.equal(take(),1);assert.equal(take(),2);
 const found=[];for(let i=0;i<2;i++){const role=take(),size=take();found.push({role,text:b.toString('utf8',p,p+size)});p+=size;}
 assert.deepEqual(found,[{role:1,text:'Hello é'},{role:2,text:'Hi 🌍'}]);assert.equal(p,b.length);
 assert.notEqual(run(fixture(rows,'https://chatgpt.com/dots?id=other123')).status,0);
});
