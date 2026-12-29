'use strict';
const {visual}=require('./protocol.js');
function documentText(raw){
  const card=visual(raw);
  if(!card)return raw;
  const {before,after,item}=card;
  let rows;
  switch(item.type){
    case 'scene3d':rows=item.objects.map(o=>o.label+' ('+o.shape+') '+o.at.join(', '));break;
    case 'bar':rows=item.bars.map(([k,v])=>k+'   '+v);break;
    case 'table':rows=[item.columns,...item.rows].map(row=>row.join('   |   '));break;
    case 'calculator':rows=[item.a+' '+item.op+' '+item.b];break;
    default:rows=(item.items||item.options).map(x=>'[ ] '+x);
  }
  return [before,item.title,...rows,after].filter(Boolean).join('\n');
}
module.exports={documentText};
