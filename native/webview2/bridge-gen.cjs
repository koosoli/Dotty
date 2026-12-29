'use strict';
// The entire public DOM implementation comes from production modules at build
// time. No account data, Node runtime or page-supplied arbitrary JS in native app.
const fs=require('node:fs'),path=require('node:path');
const appSource=path.resolve(process.env.DOTTY_NATIVE_APP_DIR||path.join(__dirname,'../../app'));
const b=require(path.join(appSource,'dot-bridge.cjs')),a=require(path.join(appSource,'attachment-bridge.cjs')),h=require(path.join(appSource,'history-bridge.cjs')),d=require(path.join(appSource,'dom.cjs')),im=require(path.join(appSource,'reply-image.cjs'));
const id='DOTTY_NATIVE_ID_0123456789',url='https://chatgpt.com/dots/'+id;
const text='DOTTY_NATIVE_TEXT_0123456789',nonce='DOTTY_NATIVE_NONCE_0123456789';
const row='DOTTY_NATIVE_ROW_0123456789',label='DOTTY_NATIVE_LABEL_0123456789';
const card={id:'DOTTY_NATIVE_CARD_0123456789',labels:['DOTTY_NATIVE_A','DOTTY_NATIVE_B'],selected:null,kind:'choice'};
const files=[{name:'DOTTY_NATIVE_FILE_0123456789.txt',size:123}];
const slot={id:JSON.stringify(id),text:JSON.stringify(text),nonce:JSON.stringify(nonce),row:JSON.stringify(row),label:JSON.stringify(label),card:JSON.stringify(card),files:JSON.stringify(files)};
const ops={
 status:[b.dotStatusScriptFor(url),['id']],
 status_follow:[b.dotStatusScriptFor(url,true),['id']],
 history:[h.historyScript(url),['id']],
 send:[b.sendMessageScript(text,url),['id','text']],
 choice:[b.languageScript(url,card,label),['id','card','label']],
 attach_prepare:[a.prepareAttachmentScript(url,files,nonce),['id','files','nonce']],
 attach_status:[a.attachmentStatusScript(url,files,nonce),['id','files','nonce']],
 attach_clear:[a.clearAttachmentMarkerScript(url,nonce),['id','nonce']],
 send_attached:[b.sendMessageScript(text,url,{attachments:files,marker:nonce}),['id','text','files','nonce']],
 observe:[b.replyObserverScript(url,nonce),['id','nonce']],
 observe_clear:[b.removeReplyObserverScript(nonce),['nonce']],
 read:[d.readAloudScript(url,row),['id','row']],
 image_rect:[im.script(url,row,true),['id','row']],
 image_data:[im.script(url,row,false),['id','row']]
};
function raw(s){
 if(s.includes(')DOTTYGEN"'))throw Error('unsafe delimiter');
 const chars=Array.from(s),parts=[];
 for(let i=0;i<chars.length||i===0;i+=4000)
   parts.push('LR"DOTTYGEN('+chars.slice(i,i+4000).join('')+')DOTTYGEN"');
 return parts.join('\n');
}
let out='#pragma once\n// Generated from current Dotty public DOM modules.\nnamespace templates {\n';
for(const [key,value] of Object.entries(slot))out+='inline constexpr wchar_t slot_'+key+'[]='+raw(value)+';\n';
for(const [key,[code,keys]] of Object.entries(ops)){
  for(const name of keys){
    const hits=code.split(slot[name]).length-1;
    // The attached send has both request.expectedId and attachment.expectedId.
    if(hits!==(key==='send_attached'&&name==='id'?2:1))throw Error(key+': '+name+': '+hits);
  }
  out+='inline constexpr wchar_t js_'+key+'[]='+raw(code)+';\n';
}
out+='}\n';fs.writeFileSync(process.argv[2]||path.join(process.cwd(),'scripts.h'),out,'utf8');
if(require.main===module)console.log('Generated '+Object.keys(ops).length+' current public DOM templates; no account or runtime access.');
module.exports={ops};
