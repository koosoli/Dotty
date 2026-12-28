'use strict';
const {crc32}=require('node:zlib');
const {visual}=require('./protocol.js');

// Fixed ASCII part names, stored ZIP entries, DOS date 1980-01-01.
function archive(parts){
  const local=[],central=[];
  let offset=0;
  for(const [name,xml] of Object.entries(parts)){
    const data=Buffer.from(xml);
    const header=Buffer.alloc(30);
    header.writeUInt32LE(0x04034b50);
    header.writeUInt16LE(20,4);
    header.writeUInt16LE(33,12);
    header.writeUInt32LE(crc32(data),14);
    header.writeUInt32LE(data.length,18);
    header.writeUInt32LE(data.length,22);
    header.writeUInt16LE(name.length,26);
    const record=Buffer.alloc(46);
    record.writeUInt32LE(0x02014b50);
    record.writeUInt16LE(20,4);
    header.copy(record,6,4);
    record.writeUInt32LE(offset,42);
    central.push(record,Buffer.from(name));
    local.push(header,Buffer.from(name),data);
    offset+=30+name.length+data.length;
  }
  const directory=Buffer.concat(central);
  const end=Buffer.alloc(22);
  end.writeUInt32LE(0x06054b50);
  end.writeUInt16LE(central.length/2,8);
  end.writeUInt16LE(central.length/2,10);
  end.writeUInt32LE(directory.length,12);
  end.writeUInt32LE(offset,16);
  if(offset+directory.length+22>65536)throw Error('xlsx size');
  return Buffer.concat([...local,directory,end]);
}

function cell(value,ref){
  if(typeof value==='number')return '<c r="'+ref+'"><v>'+value+'</v></c>';
  // Inline text never becomes a formula. Protect literal OOXML escape sequences too.
  if(/[\u0000-\u001f\ufffe\uffff\ud800-\udfff]/u.test(value))throw Error('xlsx text');
  const text=value.replace(/_(?=x[0-9a-f]{4}_)/gi,'_x005F_')
    .replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;');
  return '<c r="'+ref+'" t="inlineStr"><is><t xml:space="preserve">'+text+'</t></is></c>';
}

function xlsx(raw){
  const card=visual(raw)?.item;
  if(card?.type!=='table')throw Error('table');
  const rows=[card.columns,...card.rows].map((row,i)=>
    '<row r="'+(i+1)+'">'+row.map((v,j)=>cell(v,'ABCDE'[j]+(i+1))).join('')+'</row>').join('');
  const base='http://schemas.openxmlformats.org/';
  const rel=base+'officeDocument/2006/relationships';
  const ns=base+'spreadsheetml/2006/main';
  const mime='application/vnd.openxmlformats-officedocument.spreadsheetml.';
  const relationship=(type,target)=>'<Relationships xmlns="'+base+'package/2006/relationships">'+
    '<Relationship Id="rId1" Type="'+rel+'/'+type+'" Target="'+target+'"/></Relationships>';
  return archive({
    '[Content_Types].xml':'<Types xmlns="'+base+'package/2006/content-types">'+
      '<Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>'+
      '<Override PartName="/xl/workbook.xml" ContentType="'+mime+'sheet.main+xml"/>'+
      '<Override PartName="/xl/worksheets/sheet1.xml" ContentType="'+mime+'worksheet+xml"/></Types>',
    '_rels/.rels':relationship('officeDocument','xl/workbook.xml'),
    'xl/workbook.xml':'<workbook xmlns="'+ns+'" xmlns:r="'+rel+'"><sheets><sheet name="Dotty" sheetId="1" r:id="rId1"/></sheets></workbook>',
    'xl/_rels/workbook.xml.rels':relationship('worksheet','worksheets/sheet1.xml'),
    'xl/worksheets/sheet1.xml':'<worksheet xmlns="'+ns+'"><sheetData>'+rows+'</sheetData></worksheet>'
  });
}
module.exports={xlsx};
