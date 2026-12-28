'use strict';
const {spawn}=require('node:child_process');
const {createHash}=require('node:crypto');
const fs=require('node:fs/promises');
const path=require('node:path');
const hashes={
  'player.exe':'135ca19c25f149546b48160a197cf1539eadc0ea2dbaa47c0b2ef1d38a544392',
  'anna.f32':'fa7d88325d88b05aaf940b64b4f0ab2072729c538a89e66024580f0e71e5ad11',
  'ap-apptor-g2p-de.onnx':'d981694e7a03030b2169be46b2094775dde4ec5a3e9406c92a3fc8f1ed8bbec3',
  'DottyNano.dll':'a9cbfd89c116c40c07c8b05316ca63723694283c7cc61ae36a54f2d1f11888b5',
  'kitten_tts_2_nano_de_int4.onnx':'74597d6263a5643563fcedbba72b718935524905926cf265d7763746b4799c87',
  'onnxruntime.dll':'b7d046825412fe3d6c582145f527a197817b2ed717a3a3f21c6e81896f5fce48'
};
function segments(text){
  const spoken=text.replace(/\*\*([^*\n]+)\*\*/g,'$1')
    .replace(/^#{1,6}\s+/gm,'').replace(/^\s*[-*]\s+/gm,'')
    .replace(/(\p{L})-(?=\p{L})/gu,'$1 ')
    .replace(/\s+[–—]\s+/gu,', ').replace(/…/g,'...')
    .replace(/[„“”«»"]/g,'').replace(/\s+/g,' ').trim();
  const parts=[];
  let part='';
  for(const word of spoken.split(' ')){
    if(part&&part.length+word.length+1>205){
      parts.push(part);part='';
    }
    part+=(part?' ':'')+word;
    if(part.length>=100&&/[.!?]$/.test(part)){parts.push(part);part='';}
  }
  if(part)parts.push(part);
  return parts.length?parts:[text];
}
function eligible(text,p){
  return ['auto','nano'].includes(p.speechEngine)&&p.language==='de'&&text.length<=350&&
    /^[A-Za-z\u00e4\u00f6\u00fc\u00c4\u00d6\u00dc\u00df0-9?!.,:;\s-]+$/u.test(text);
}
async function verified(){
  if(process.platform!=='win32'||!process.env.LOCALAPPDATA)return null;
  const dir=path.join(process.env.LOCALAPPDATA,'Dotty','voices','nano-de-v1');
  try{
    if((await fs.readdir(dir)).length!==Object.keys(hashes).length)return null;
    for(const [name,digest] of Object.entries(hashes)){
      const file=path.join(dir,name);
      const stat=await fs.lstat(file);
      if(!stat.isFile()||stat.size>64000000)return null;
      if(createHash('sha256').update(await fs.readFile(file)).digest('hex')!==digest)return null;
    }
    return path.join(dir,'player.exe');
  }catch{return null;}
}
async function play(text,prefs,signal,onVoice){
  if(!eligible(text,prefs))return false;
  const exe=await verified();
  if(!exe||signal.aborted)return false;
  return new Promise((resolve,reject)=>{
    onVoice?.('Nano DE · Anna');
    const p=spawn(exe,[],{windowsHide:true,signal,timeout:90000,stdio:['pipe','ignore','ignore']});
    p.on('error',reject);
    p.stdin.on('error',reject);
    p.on('close',code=>{
      if(code===0)resolve(true);
      else if([1,2,3,4,5].includes(code))resolve(false);
      else reject(Error('Local audio interrupted'));
    });
    p.stdin.end(Buffer.from(text,'utf16le'));
  });
}
module.exports={eligible,verified,play,segments};
