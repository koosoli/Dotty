'use strict';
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
module.exports={segments,eligible};
