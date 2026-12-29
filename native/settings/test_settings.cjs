'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const {clean,defaults}=require('./reference/preferences-reference.cjs');
const {encode,decode,readLegacy,saveBytes,formUpdate}=require('./settings-frame.cjs');
const folder=path.join(__dirname,'fixtures');fs.mkdirSync(folder,{recursive:true});
const snapshots=[];
function fixture(raw){const p=clean(raw),{frame,bytes}=saveBytes(p);assert.deepEqual(decode(frame),p);assert.equal(bytes.toString(),JSON.stringify(p,null,2));snapshots.push(frame.toString('hex'));}
fixture({});
const vals=[undefined,null,NaN,Infinity,-Infinity,'75',true,false,{},[],0.49999999999999994,-0,1e99,-1e99];
for(let i=-5;i<1200;i++)vals.push(i+.49,i+.5,i+.51);
for(const value of vals)fixture({size:value,timeout:value,peekTimeout:value,chatTimeout:value,replyVolume:value,pollSeconds:value,x:value,y:value,panelSizes:{chat:[value,value],coding:[value,value]},rememberMic:true,micApproved:true});
const unicode=['🐱','é','\uD800','\uDC00','x'.repeat(19)+'🐱','a'.repeat(7999)+'🐱','\uFEFF abc  ','\u0000','x'.repeat(1024)];
for(const s of unicode)fixture({name:s,brainText:s,localVoice:s,outputRoot:s,url:'https://chatgpt.com/dots?id='+encodeURIComponent('synthetic')});
for(const url of ['https://example.invalid','https://CHATGPT.com/dots/a?foo=1&id=sample#discard','https://chatgpt.com/dots?foo=1','https://user@chatgpt.com/dots','https://chatgpt.com:443/dots','https://chatgpt.com/dots/á?x=1&id=synthetic','http://chatgpt.com/dots','https://chatgpt.com/dots/./sample'])fixture({url});
for(const shortcut of ['','ctrl+alt+shift','strg+umschalt+d','Alt+Shift+D','Win+Shift+F24','Control+Control+D','Control+Alt+V'])fixture({shortcutChat:shortcut,shortcutVoice:shortcut});
for(const raw of [{}, {size:100,top:false}, {size:100,language:'en'}, {language:null,chatTop:null,top:false}, {micApproved:true,rememberMic:false}, {autoReadAloud:true}]){
 const bytes=Buffer.from('\uFEFF'+JSON.stringify(raw));const p=readLegacy(bytes);
 const old=JSON.parse(bytes.toString('utf8').replace(/^\uFEFF/,''));
 assert.deepEqual(p,clean({...old,language:old.language??'de',size:old.size===100&&old.language===undefined?75:old.size,chatTop:old.chatTop??old.top}));
 snapshots.push(encode(p).toString('hex'));
}
assert.deepEqual(readLegacy(Buffer.from('invalid')),clean({}));assert.deepEqual(readLegacy(Buffer.from('null')),clean({}));
assert.throws(()=>readLegacy(Buffer.alloc(262145)));
const protectedPrefs=clean({url:'https://chatgpt.com/dots/synthetic?id=synthetic',x:10,y:-20,brainText:'fixture',outputRoot:'C:\\synthetic',panelSizes:{chat:[500,500]},rememberMic:false,micApproved:false});
const next=formUpdate(protectedPrefs,{url:'https://chatgpt.com/dots/other',x:200,y:300,brainText:'injected',outputRoot:'C:\\other',panelSizes:{},rememberMic:true,micApproved:true,name:'Changed'});
for(const key of ['url','x','y','brainText','outputRoot','panelSizes','micApproved'])assert.deepEqual(next[key],protectedPrefs[key]);
assert.equal(next.rememberMic,true);assert.equal(next.name,'Changed');
assert.equal(formUpdate(clean({rememberMic:true,micApproved:true}),{rememberMic:false}).micApproved,false);
assert.throws(()=>formUpdate(clean({}),{shortcutChat:'A'}));
assert.throws(()=>formUpdate(clean({}),{shortcutChat:defaults.shortcutVoice}));
const sample=saveBytes(clean({name:'Synthetic 🐱',brainText:'only synthetic note',size:101,rememberMic:false}));
fs.writeFileSync(path.join(folder,'settings.json'),sample.bytes);
fs.writeFileSync(path.join(folder,'frames.json'),JSON.stringify(snapshots));
console.log('PASS:',snapshots.length,'exact roundtrip settings frames, migration, protected fields, shortcut checks');
