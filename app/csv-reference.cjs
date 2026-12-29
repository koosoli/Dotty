'use strict';
const {visual}=require('./protocol.js');
function csv(raw){
  const card=visual(raw)?.item;
  if(card?.type!=='table')throw Error('table');
  function escape(v){
    let s=String(v);
    if(typeof v==='string'&&/^\s*[=+\-@＝＋－＠]/u.test(s))s="'"+s;
    return '"'+s.replaceAll('"','""')+'"';
  }
  return Buffer.from('\ufeff'+[card.columns,...card.rows].map(r=>r.map(escape).join(',')).join('\r\n')+'\r\n');
}
module.exports={csv};
