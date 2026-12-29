'use strict';
const {visual}=require('./protocol.js');
const reference=require('./csv-reference.cjs');
const {loadCore,transientCore}=require('./core.cjs');

function csv(raw){
  const card=visual(raw)?.item;
  if(card?.type!=='table')throw Error('table');
  // Number formatting remains the JS contract. The native encoder receives
  // validated values and the original string-vs-numeric type bit, and protects
  // string spreadsheet formulas before writing quoted UTF-8 cells.
  const cells=[];
  let size=0;
  for(const row of [card.columns,...card.rows]){
    for(let i=0;i<row.length;i++){
      const data=Buffer.from(String(row[i]));
      if(!data.length||data.length>400)return reference.csv(raw);
      cells.push({flags:(typeof row[i]==='string'?1:0)|(i===row.length-1?2:0),data});
      size+=3+data.length;
    }
  }
  const cap=2*size+3;
  if(size>32768||cap>65536)return reference.csv(raw);
  let e;
  try{e=size+cap<=32768?loadCore():transientCore();}
  catch{return reference.csv(raw);}
  if(typeof e.dotty_csv_table!=='function')return reference.csv(raw);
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
    const length=Number(e.dotty_csv_table(src,size,dst,cap));
    if(length<3||length>cap)throw Error('CSV ABI');
    return Buffer.from(new Uint8Array(e.memory.buffer,dst,length));
  }catch{return reference.csv(raw);}
  finally{
    if(dst)e.blood_free(dst,cap);
    if(src)e.blood_free(src,size);
  }
}
module.exports={csv};
