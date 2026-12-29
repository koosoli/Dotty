'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),vm=require('node:vm');
const {script}=require('../reply-image.cjs');
const route='https://chatgpt.com/dots/abcdefghijk';
function image({url=route,self=false,id='a',hidden=false,count=1,blocked=false,width=512,attachment=false,rectOnly=false,covered=false}={}){
 const element={getClientRects:()=>[1],closest:()=>null};
 const button={getAttribute:k=>k==='aria-label'?'Test.png ausklappen':null};
 const img={...element,complete:true,naturalWidth:width,naturalHeight:512,clientWidth:128,clientHeight:128,alt:'Test.png',closest:q=>hidden?true:q==='button'&&attachment?button:null,getBoundingClientRect:()=>({x:10,y:15,right:138,bottom:143})};
 const row={...element,getAttribute:()=>id,classList:{contains:()=>self},querySelectorAll:q=>(attachment?q==='button img':q==='.message-text img')?Array.from({length:count},(_,i)=>i?{...img}:img):[]};
 const root={...element,querySelectorAll:()=>[row]};
 const document={querySelectorAll:()=>[root],elementFromPoint:()=>covered?button:img,createElement:()=>({
   getContext:()=>({drawImage(){}}),toDataURL:()=>{if(blocked)throw Error();return 'fixture';}
 })};
 return vm.runInNewContext(script(route,'a',rectOnly),{URL,location:{href:url},document,innerWidth:500,innerHeight:500,getComputedStyle:()=>({visibility:'visible',opacity:'1'})});
}
test('only exact latest displayed assistant pixels',()=>{
 assert.equal(image(),'fixture');
 for(const opt of [{url:route+'z'},{self:true},{id:'b'},{hidden:true},{count:2},{count:0},{blocked:true},{width:9999}])
   assert.equal(image(opt),null);
});

test('single original image attachment is recognized; explicit capture requires exact non-occluded bounds',()=>{
 assert.equal(image({attachment:true}),'fixture');
 assert.deepEqual(JSON.parse(JSON.stringify(image({attachment:true,rectOnly:true}))),{x:10,y:15,width:128,height:128});
 assert.equal(image({attachment:true,rectOnly:true,covered:true}),null);
});
