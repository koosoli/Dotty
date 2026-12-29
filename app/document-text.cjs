'use strict';
const {visual}=require('./protocol.js');
const reference=require('./document-text-reference.cjs');
const {loadCore,transientCore}=require('./core.cjs');

// The existing visual-card validation and JS Number conversion stay at the
// host boundary. UTF-16LE framing is deliberate: supplementary characters,
// unpaired surrogates and CRLF-normalised surrounding text must stay exact.
function documentText(raw){
  const card=visual(raw);
  if(!card)return raw;
  const {before,after,item}=card;
  let kind,rows;
  switch(item.type){
    case 'scene3d':kind=1;rows=item.objects.map(o=>[o.label,o.shape,...o.at]);break;
    case 'bar':kind=2;rows=item.bars;break;
    case 'table':kind=3;rows=[item.columns,...item.rows];break;
    case 'calculator':kind=4;rows=[[item.a,item.op,item.b]];break;
    default:kind=5;rows=(item.items||item.options).map(x=>[x]);
  }
  // The frame itself is UTF-16LE aligned: each tag/count occupies a code
  // unit. Build it as a rope and encode once, instead of per-field writes.
  let frame=String.fromCharCode(kind);
  for(const s of [before,item.title,after])frame+=String.fromCharCode(s.length)+s;
  frame+=String.fromCharCode(rows.length);
  for(const row of rows){
    frame+=String.fromCharCode(row.length);
    for(const v of row){
      const s=String(v);
      if(!s.length||s.length>100)return reference.documentText(raw);
      frame+=String.fromCharCode(s.length)+s;
    }
  }
  const size=2*frame.length,cap=Math.min(65536,size+2048);
  if(size>32768)return reference.documentText(raw);
  let e;
  try{e=size+cap<=32768?loadCore():transientCore();}
  catch{return reference.documentText(raw);}
  if(typeof e.dotty_document_text!=='function')return reference.documentText(raw);
  let src=0,dst=0;
  try{
    src=e.blood_alloc(size,16)>>>0;
    dst=e.blood_alloc(cap,16)>>>0;
    if(!src||!dst)throw Error('allocation');
    new Uint8Array(e.memory.buffer,src,size).set(Buffer.from(frame,'utf16le'));
    const length=Number(e.dotty_document_text(src,size,dst,cap));
    if(length<2||length>cap||length%2)throw Error('document ABI');
    return Buffer.from(e.memory.buffer,dst,length).toString('utf16le');
  }catch{return reference.documentText(raw);}
  finally{
    if(dst)e.blood_free(dst,cap);
    if(src)e.blood_free(src,size);
  }
}
module.exports={documentText};
