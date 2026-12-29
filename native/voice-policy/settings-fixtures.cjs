'use strict';
const fs=require('node:fs'),path=require('node:path');
const root=path.resolve(process.argv[2]);const {encode}=require(path.join(root,'native','settings','settings-frame.cjs'));
const {clean}=require(path.join(root,'native','settings','reference','preferences-reference.cjs'));
const frames=[];
for(const speechEngine of ['auto','nano','windows','official'])for(const language of ['en','de'])for(const autoReadAloud of [false,true])for(const readAloudButton of [false,true]){
  const p=clean({speechEngine,language,autoReadAloud,readAloudButton,localVoice:'A\ud800 HD'});const b=encode(p);const h=Buffer.alloc(4);h.writeUInt32LE(b.length);frames.push(h,b);
}
fs.writeFileSync(process.argv[3],Buffer.concat(frames));
