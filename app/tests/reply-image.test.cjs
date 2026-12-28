'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),vm=require('node:vm');
const {script}=require('../reply-image.cjs');
const route='https://chatgpt.com/dots/abcdefghijk';
function image({url=route,self=false,id='a',hidden=false,count=1,blocked=false,width=512}={}){
 const element={getClientRects:()=>[1],closest:()=>null};
 const img={...element,complete:true,naturalWidth:width,naturalHeight:512,clientWidth:128,clientHeight:128,closest:()=>hidden};
 const row={...element,getAttribute:()=>id,classList:{contains:()=>self},querySelectorAll:()=>Array(count).fill(img)};
 const root={...element,querySelectorAll:()=>[row]};
 const document={querySelectorAll:()=>[root],createElement:()=>({
   getContext:()=>({drawImage(){}}),toDataURL:()=>{if(blocked)throw Error();return 'fixture';}
 })};
 return vm.runInNewContext(script(route,'a'),{URL,location:{href:url},document,getComputedStyle:()=>({visibility:'visible',opacity:'1'})});
}
test('only exact latest displayed assistant pixels',()=>{
 assert.equal(image(),'fixture');
 for(const opt of [{url:route+'z'},{self:true},{id:'b'},{hidden:true},{count:2},{count:0},{blocked:true},{width:9999}])
   assert.equal(image(opt),null);
});
