'use strict';
const reference=require('./office-zip-reference.cjs');
const {loadCore,transientCore}=require('./core.cjs');

// Fixed ASCII OOXML names and a maximum 64 KiB stored ZIP. Validate the
// existing byte size and retain the reference for out-of-contract callers.
function archive(parts){
  const entries=Object.entries(parts);
  if(entries.length>128||entries.some(([name,xml])=>!name||name.length>256||/[^ -~]/u.test(name)||typeof xml!=='string'))return reference.archive(parts);
  const items=entries.map(([name,xml])=>({name:Buffer.from(name,'ascii'),data:Buffer.from(xml)}));
  let inputSize=0,outputSize=22;
  for(const {name,data} of items){
    inputSize+=6+name.length+data.length;
    outputSize+=76+2*name.length+data.length;
    if(outputSize>65536)throw Error('office size');
  }
  let e;
  // Do not permanently enlarge resident memory for document exports.
  try{e=(inputSize+outputSize)<=32768?loadCore():transientCore();}
  catch{return reference.archive(parts);}
  if(typeof e.dotty_office_archive!=='function')return reference.archive(parts);
  let src=0,dst=0;
  try{
    src=e.blood_alloc(Math.max(1,inputSize),16)>>>0;
    dst=e.blood_alloc(outputSize,16)>>>0;
    if(!src||!dst)throw Error('allocation');
    const buf=Buffer.from(e.memory.buffer,src,inputSize);
    let at=0;
    for(const {name,data} of items){
      buf.writeUInt16LE(name.length,at);
      buf.writeUInt32LE(data.length,at+2);
      at+=6;name.copy(buf,at);at+=name.length;data.copy(buf,at);at+=data.length;
    }
    const size=Number(e.dotty_office_archive(src,inputSize,dst,outputSize));
    if(size!==outputSize)throw Error('office ABI');
    return Buffer.from(new Uint8Array(e.memory.buffer,dst,size));
  }catch{return reference.archive(parts);}
  finally{
    if(dst)e.blood_free(dst,outputSize);
    if(src)e.blood_free(src,Math.max(1,inputSize));
  }
}

module.exports={archive};
