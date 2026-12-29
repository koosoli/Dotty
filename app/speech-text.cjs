'use strict';
const reference=require('./speech-text-reference.cjs');
const {loadCore,transientCore}=require('./core.cjs');
function normalized(text){
  return text.replace(/\*\*([^*\n]+)\*\*/g,'$1')
    .replace(/^#{1,6}\s+/gm,'').replace(/^\s*[-*]\s+/gm,'')
    .replace(/(\p{L})-(?=\p{L})/gu,'$1 ')
    .replace(/\s+[–—]\s+/gu,', ').replace(/…/g,'...')
    .replace(/[„“”«»"]/g,'').replace(/\s+/g,' ').trim();
}
function segments(text){
  if(typeof text!=='string')return reference.segments(text);
  const spoken=normalized(text);
  if(!spoken.length)return [text];
  if(spoken.length>36000)return reference.segments(text);
  const data=Buffer.from(spoken,'utf16le');
  const cap=Math.min(1024,Math.floor((spoken.length+1)/2)),capBytes=cap*4;
  let e;
  try{e=data.length+capBytes<=32768?loadCore():transientCore();}
  catch{return reference.segments(text);}
  if(typeof e.dotty_speech_segments!=='function')return reference.segments(text);
  let src=0,dst=0;
  try{
    src=e.blood_alloc(data.length,16)>>>0;
    dst=e.blood_alloc(capBytes,16)>>>0;
    if(!src||!dst)throw Error('allocation');
    new Uint8Array(e.memory.buffer,src,data.length).set(data);
    const count=e.dotty_speech_segments(src,spoken.length,dst,cap)>>>0;
    if(!count||count>cap)throw Error('speech ABI');
    const ends=new DataView(e.memory.buffer,dst,count*4);
    let at=0;const parts=[];
    for(let i=0;i<count;i++){
      const end=ends.getUint32(i*4,true);
      if(end<=at||end>spoken.length||(i+1<count&&spoken[end]!==' '))throw Error('speech segment');
      parts.push(spoken.slice(at,end));at=end+1;
    }
    if(at!==spoken.length+1)throw Error('incomplete speech');
    return parts;
  }catch{return reference.segments(text);}
  finally{
    if(dst)e.blood_free(dst,capBytes);
    if(src)e.blood_free(src,data.length);
  }
}
function eligible(text,p){
  if(typeof text!=='string')return reference.eligible(text,p);
  if(!['auto','nano'].includes(p.speechEngine)||p.language!=='de'||text.length>350||!text.length)return false;
  let e;
  try{e=loadCore();}catch{return reference.eligible(text,p);}
  if(typeof e.dotty_speech_text_eligible!=='function')return reference.eligible(text,p);
  const data=Buffer.from(text,'utf16le');
  let ptr=0;
  try{
    ptr=e.blood_alloc(data.length,16)>>>0;
    if(!ptr)throw Error('allocation');
    new Uint8Array(e.memory.buffer,ptr,data.length).set(data);
    const result=e.dotty_speech_text_eligible(ptr,text.length);
    if(result!==0&&result!==1)throw Error('speech eligibility ABI');
    return result===1;
  }catch{return reference.eligible(text,p);}
  finally{if(ptr)e.blood_free(ptr,data.length);}
}
module.exports={normalized,segments,eligible};
