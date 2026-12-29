'use strict';
function cell(value,ref){
  if(typeof value==='number')return '<c r="'+ref+'"><v>'+value+'</v></c>';
  // Inline text never becomes a formula. Protect literal OOXML escape sequences too.
  if(/[\u0000-\u001f\ufffe\uffff\ud800-\udfff]/u.test(value))throw Error('xlsx text');
  const text=value.replace(/_(?=x[0-9a-f]{4}_)/gi,'_x005F_')
    .replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;');
  return '<c r="'+ref+'" t="inlineStr"><is><t xml:space="preserve">'+text+'</t></is></c>';
}

function rows(card){
  return [card.columns,...card.rows].map((row,i)=>
    '<row r="'+(i+1)+'">'+row.map((v,j)=>cell(v,'ABCDE'[j]+(i+1))).join('')+'</row>').join('');
}
module.exports={rows};
