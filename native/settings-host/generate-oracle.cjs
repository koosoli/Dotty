'use strict';
// Offline oracle only, never included in the native preview runtime.
const fs=require('node:fs'),path=require('node:path');
const src=path.resolve(process.argv[2]);
const {clean}=require(path.join(src,'reference','preferences-reference.cjs'));
const {encode}=require(path.join(src,'settings-frame.cjs'));
const out=[];
function normalize(raw,legacy){
 try{const x=JSON.parse(raw.replace(/^\uFEFF/,''));return legacy?clean({...x,language:x.language??'de',size:x.size===100&&x.language===undefined?75:x.size,chatTop:x.chatTop??x.top}):clean(x);}
 catch{return clean({});}
}
function add(raw,legacy=true){
 const p=normalize(raw,legacy);
 out.push({raw,legacy,route:p.url,frame:encode(p).toString('hex'),json:Buffer.from(JSON.stringify(p,null,2)).toString('hex')});
}
const vals=[undefined,null,NaN,Infinity,-Infinity,'75',true,false,{},[],0.49999999999999994,-0,1e99,-1e99];
for(let i=-5;i<1200;i++)vals.push(i+.49,i+.5,i+.51);
for(const value of vals)add(JSON.stringify({size:value,timeout:value,peekTimeout:value,chatTimeout:value,replyVolume:value,pollSeconds:value,x:value,y:value,panelSizes:{chat:[value,value],coding:[value,value]},rememberMic:true,micApproved:true}));
for(const s of ['🐱','é','\uD800','\uDC00','x'.repeat(19)+'🐱','a'.repeat(7999)+'🐱','\uFEFF abc  ','\u0000','x'.repeat(1024),'\u0085','\u2028','\u2000  hi \u3000']){
 add(JSON.stringify({name:s,brainText:s,localVoice:s,outputRoot:s,url:'https://chatgpt.com/dots?id=synthetic'}));
}
for(const shortcut of ['','ctrl+alt+shift','strg+umschalt+d','Alt+Shift+D','Win+Shift+F24','Control+Control+D','Control+Alt+V','Ctrl+Alt+K','Ctrl+Alt+İ'])add(JSON.stringify({shortcutChat:shortcut,shortcutVoice:shortcut}));
for(const raw of ['{}','null','[]','"hello"','invalid','{"size":100,"top":false}','{"size":100,"language":null,"chatTop":null,"top":false}','{"size":1e309,"name":"keep","language":1e309,"animations":1e309,"x":1e309}','{"size":-1e-9999,"x":-1e-9999,"y":1e-9999}','{"x":-0,"y":-0.2}','{"x":1e21,"y":-1000000000000000100}','{"name":"first","name":"second"}','{"name":1e309true}','{"name":"1e309"}','\uFEFF{"size":100}','{"uiStyle":"terminal","avatarStyle":"hal","theme":"mint","chatSize":"large","bubbleTone":"light","soundStyle":"tap","selectionHelp":"Q","speechEngine":"nano","captureMax":2160,"rememberMic":true,"micApproved":true,"autoReadAloud":true,"panelSizes":{"chat":[333,444],"reply":[555,666],"peek":[777,888],"brain":[999,1100],"coding":[350,430],"history":[350,400],"settings":[360,470]}}'])add(raw);
let seed=0x5abced17;function rand(){seed^=seed<<13;seed^=seed>>>17;seed^=seed<<5;return seed>>>0;}
const bits=new DataView(new ArrayBuffer(8));for(let i=0;i<512;i++){bits.setUint32(0,rand());bits.setUint32(4,rand());const x=bits.getFloat64(0);bits.setUint32(0,rand());bits.setUint32(4,rand());const y=bits.getFloat64(0);if(Number.isFinite(x)&&Number.isFinite(y))add(JSON.stringify({x,y}));}
add('{}',false);add('{"url":"https://evil.invalid","micApproved":true,"rememberMic":true}',false);
fs.writeFileSync(path.join(__dirname,'oracle.json'),JSON.stringify(out));
console.log(out.length+' synthetic offline JS settings oracle cases');
