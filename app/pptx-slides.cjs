'use strict';
const reference=require('./pptx-slide-reference.cjs');
const {loadCore,transientCore}=require('./core.cjs');

// Called after slides(raw) has validated title/point limits and prohibited
// URLs, bidi/control characters, surrogates and XML markup. Native output is
// an ordered array of complete slide parts; other fixed OOXML parts stay JS.
function slidesXml(pages){
  const frames=[];
  let size=1,boxes=0;
  if(!Array.isArray(pages)||pages.length<1||pages.length>8)return reference.slidesXml(pages);
  for(const page of pages){
    const fields=[page.title,...page.points].map(s=>Buffer.from(s));
    if(page.points.length<1||page.points.length>4||fields.some((b,i)=>!b.length||b.length>(i===0?126:204)))return reference.slidesXml(pages);
    frames.push(fields);
    size+=1+fields.reduce((n,b)=>n+2+b.length,0);
    boxes+=2+page.points.length;
  }
  // The XML uses fixed geometry/font/style and at most five bytes per input
  // byte (ampersand escaping), with an overall 64 KiB output bound.
  const cap=Math.min(65536,600*boxes+500*pages.length+5*size+128);
  if(size>8192)return reference.slidesXml(pages);
  let e;
  try{e=size+cap<=32768?loadCore():transientCore();}
  catch{return reference.slidesXml(pages);}
  if(typeof e.dotty_pptx_slides!=='function')return reference.slidesXml(pages);
  let src=0,dst=0;
  try{
    src=e.blood_alloc(size,16)>>>0;
    dst=e.blood_alloc(cap,16)>>>0;
    if(!src||!dst)throw Error('allocation');
    const buf=Buffer.from(e.memory.buffer,src,size);
    let at=0;
    buf[at++]=pages.length;
    for(const fields of frames){
      buf[at++]=fields.length-1;
      for(const field of fields){
        buf.writeUInt16LE(field.length,at);field.copy(buf,at+2);
        at+=2+field.length;
      }
    }
    const length=Number(e.dotty_pptx_slides(src,size,dst,cap));
    if(length<1||length>cap)throw Error('slides ABI');
    const output=Buffer.from(e.memory.buffer,dst,length),slides=[];
    at=0;
    for(let i=0;i<pages.length;i++){
      if(length-at<4)throw Error('slide header');
      const n=output.readUInt32LE(at);at+=4;
      if(!n||n>length-at)throw Error('slide length');
      slides.push(output.toString('utf8',at,at+n));at+=n;
    }
    if(at!==length)throw Error('slide tail');
    return slides;
  }catch{return reference.slidesXml(pages);}
  finally{
    if(dst)e.blood_free(dst,cap);
    if(src)e.blood_free(src,size);
  }
}
module.exports={slidesXml};
