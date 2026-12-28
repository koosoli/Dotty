const {test}=require('node:test'),assert=require('node:assert/strict'),vm=require('node:vm');
const {readAloudScript}=require('../dom.cjs');
const url='https://chatgpt.com/dots?id=personal123',id='assistant-123';
function fixture({location=url,rows=1,buttons=1,self=false,hidden=false,disabled=false,rowId=id}={}){
 let clicks=0;const b=()=>({disabled,getClientRects:()=>hidden?[]:[{}],closest:()=>null,getAttribute:k=>k==='aria-label'?'Read aloud':null,click:()=>clicks++});
 const row={classList:{contains:()=>self},getAttribute:()=>rowId,getClientRects:()=>[{}],closest:()=>null,querySelectorAll:()=>Array.from({length:buttons},b)};
 const main={getClientRects:()=>[{}],closest:()=>null,querySelectorAll:()=>Array(rows).fill(row)};
 const result=vm.runInNewContext(readAloudScript(url,id),{URL,location:{href:location},document:{querySelectorAll:()=>[main]}});
 return{result,clicks};
}
test('official read aloud clicks one exact visible assistant-row control',()=>assert.deepEqual(fixture(),{result:true,clicks:1}));
test('official read aloud fails closed for wrong route, wrong row, duplicate or hidden controls',()=>{for(const opts of [{location:'https://chatgpt.com/dots?id=other1234'},{rowId:'other'},{rows:2},{buttons:2},{self:true},{hidden:true},{disabled:true}])assert.deepEqual(fixture(opts),{result:false,clicks:0});});
test('controlled message menu is scoped to the exact row and owned menu',()=>{const {readAloudMenuScript}=require('../dom.cjs');let opened=false,reads=0,opens=0;const at=k=>({'aria-label':'More actions','aria-haspopup':'menu','aria-controls':'menu-123','aria-expanded':String(opened)})[k]??null;
 const button={getAttribute:at,getClientRects:()=>[{}],closest:()=>null,click:()=>{opened=!opened;opens++;}};
 const read={getAttribute:k=>k==='aria-label'?'Read aloud':null,getClientRects:()=>[{}],closest:()=>null,click:()=>{reads++;}};
 const menu={getAttribute:k=>k==='role'?'menu':null,getClientRects:()=>opened?[{}]:[],closest:()=>null,querySelectorAll:()=>[read]};
 const row={classList:{contains:()=>false},getAttribute:()=>id,getClientRects:()=>[{}],closest:()=>null,querySelectorAll:()=>[button]};
 const root={getClientRects:()=>[{}],closest:()=>null,querySelectorAll:()=>[row]};
 const ctx={URL,location:{href:url},document:{querySelectorAll:()=>[root],getElementById:k=>k==='menu-123'?menu:null}};
 const run=(phase,menuId)=>vm.runInNewContext(readAloudMenuScript(url,id,phase,menuId),ctx);
 assert.equal(run('open'),'menu-123');assert.equal(run('read','wrong'),false);assert.equal(run('read','menu-123'),true);assert.equal(reads,1);assert.equal(opens,1);
});
