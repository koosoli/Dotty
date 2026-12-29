'use strict';
const {archive}=require('./office-zip.cjs');
const {visual}=require('./protocol.js');
const {rows}=require('./xlsx-rows.cjs');

function xlsx(raw){
  const card=visual(raw)?.item;
  if(card?.type!=='table')throw Error('table');
  return packRows(rows(card));
}
function packRows(rows){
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
module.exports={xlsx,packRows};
