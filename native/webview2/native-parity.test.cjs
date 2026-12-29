'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),vm=require('node:vm');
const {spawnSync}=require('node:child_process'),path=require('node:path');
const appSource=path.resolve(process.env.DOTTY_NATIVE_APP_DIR||path.join(__dirname,'../../app'));
const b=require(path.join(appSource,'dot-bridge.cjs')),a=require(path.join(appSource,'attachment-bridge.cjs')),h=require(path.join(appSource,'history-bridge.cjs')),d=require(path.join(appSource,'dom.cjs')),im=require(path.join(appSource,'reply-image.cjs'));
const id='0123456789abcdef~abcdef01234567',url='https://chatgpt.com/dots/'+id,nonce='aabbccddeeff001122334455';
const text='literal "quoted" </script> DOTTY_NATIVE_TEXT_0123456789',row='answer-1',label='Blue';
const files=[{name:'hello.txt',size:123},{name:'photo.png',size:2048}];
const card={id:row,labels:['Blue','Red'],selected:null,kind:'choice',prompt:'Choose an item'};
function native(mode,op){
 const r=spawnSync(path.join(process.env.DOTTY_NATIVE_FIXTURE_DIR||__dirname,'fixture.exe'),[mode,String(op)],{encoding:'utf8',windowsHide:true,maxBuffer:2*1024*1024});
 if(r.status!==0)throw Error('offline native fixture failed: '+r.status);return r.stdout.replace(/\r\n/g,'\n');
}
test('all 14 generated native operation scripts exactly equal current JS (normalised newlines)',()=>{
 const expected=[b.dotStatusScriptFor(url),b.dotStatusScriptFor(url,true),h.historyScript(url),b.sendMessageScript(text,url),b.languageScript(url,card,label),a.prepareAttachmentScript(url,files,nonce),a.attachmentStatusScript(url,files,nonce),a.clearAttachmentMarkerScript(url,nonce),b.sendMessageScript(text,url,{attachments:files,marker:nonce}),b.replyObserverScript(url,nonce),b.removeReplyObserverScript(nonce),d.readAloudScript(url,row),im.script(url,row,true),im.script(url,row,false)];
 expected.forEach((s,i)=>{const actual=native('emit',i+1);assert.equal(actual,s.replace(/\r\n/g,'\n'),'operation '+(i+1));new vm.Script(actual);});
});
test('native Promise slot completes once, cannot begin twice, returns no pending values, and cancels own slot',async()=>{
 const begin=native('slot',1),poll=native('slot',2),cancel=native('slot',3);
 // Ordinary chat test drives real generated guard, not a simplified replacement.
 const ctx=vm.createContext({location:{href:'https://chatgpt.com/c/ordinary'},URL,document:{querySelectorAll:()=>[]}});ctx.window=ctx;
 assert.equal(vm.runInContext(begin,ctx),true);
 assert.equal(vm.runInContext(begin,ctx),false);
 const before=vm.runInContext(poll,ctx);assert.equal(before.done,false);
 await new Promise(resolve=>setImmediate(resolve));
 const result=vm.runInContext(poll,ctx);assert.equal(result.done,true);
 assert.equal(result.value.connected,false);
 assert.equal(vm.runInContext(poll,ctx).done,false);
 assert.equal(vm.runInContext(begin,ctx),true);
 assert.equal(vm.runInContext(cancel,ctx),true);
 await new Promise(resolve=>setImmediate(resolve));
 assert.equal(vm.runInContext(poll,ctx).done,false);
});
