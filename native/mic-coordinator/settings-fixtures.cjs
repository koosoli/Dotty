'use strict';
const fs=require('node:fs'),path=require('node:path');const root=path.resolve(process.argv[2]);const {encode}=require(path.join(root,'native','settings','settings-frame.cjs'));
const {clean}=require(path.join(root,'native','settings','reference','preferences-reference.cjs'));
const frames=[];
for(const rememberMic of [false,true])for(const micApproved of [false,true])for(const language of ['en','de']){
 const p=clean({rememberMic,micApproved,language,showVoice:true,showWrite:true});const b=encode(p);const h=Buffer.alloc(4);h.writeUInt32LE(b.length);frames.push(h,b);
}
fs.writeFileSync(process.argv[3],Buffer.concat(frames));
