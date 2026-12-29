'use strict';
const reference=require('./xlsx-rows-reference.cjs');
const {loadCore,transientCore}=require('./core.cjs');

// The existing visual/table schema is validated by xlsx.cjs. Keep its Number
// conversion and UTF-16 checks on this boundary: buffering a lone surrogate
// would silently replace it with U+FFFD and change previously rejected output.
function rows(card){
  const cells=[];
  let size=0;
  for(const row of [card.columns,...card.rows]){
    for(let i=0;i<row.length;i++){
      const v=row[i],string=typeof v==='string';
      if(string&&/[\u0000-\u001f\ufffe\uffff\ud800-\udfff]/u.test(v))throw Error('xlsx text');
      const data=Buffer.from(String(v));
      if(!data.length||data.length>400)return reference.rows(card);
      cells.push({flags:(string?1:0)|(i===row.length-1?2:0),data});
      size+=3+data.length;
    }
  }
  // Ampersands expand fivefold; XML tags and row/cell references are bounded.
  // Larger allocations use a temporary WASM instance, not the resident core.
  const cap=Math.min(65536,5*size+96*cells.length+256);
  if(size>32768)return reference.rows(card);
  let e;
  try{e=size+cap<=32768?loadCore():transientCore();}
  catch{return reference.rows(card);}
  if(typeof e.dotty_xlsx_rows!=='function')return reference.rows(card);
  let src=0,dst=0;
  try{
    src=e.blood_alloc(size,16)>>>0;
    dst=e.blood_alloc(cap,16)>>>0;
    if(!src||!dst)throw Error('allocation');
    const buf=Buffer.from(e.memory.buffer,src,size);
    let at=0;
    for(const {flags,data} of cells){
      buf[at]=flags;buf.writeUInt16LE(data.length,at+1);
      data.copy(buf,at+3);at+=3+data.length;
    }
    const length=Number(e.dotty_xlsx_rows(src,size,dst,cap));
    if(length<1||length>cap)throw Error('sheet ABI');
    return Buffer.from(new Uint8Array(e.memory.buffer,dst,length)).toString('utf8');
  }catch{return reference.rows(card);}
  finally{
    if(dst)e.blood_free(dst,cap);
    if(src)e.blood_free(src,size);
  }
}
module.exports={rows};
