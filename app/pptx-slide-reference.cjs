'use strict';
const base='http://schemas.openxmlformats.org/';
const rel=base+'officeDocument/2006/relationships';
const ns=' xmlns:p="'+base+'presentationml/2006/main" xmlns:a="'+base+'drawingml/2006/main" xmlns:r="'+rel+'"';
const group='<p:nvGrpSpPr><p:cNvPr id="1" name="Group"/><p:cNvGrpSpPr/><p:nvPr/></p:nvGrpSpPr><p:grpSpPr/>';
const fill=color=>'<a:solidFill><a:srgbClr val="'+color+'"/></a:solidFill>';
function box(id,y,size,color,text){
  return '<p:sp><p:nvSpPr><p:cNvPr id="'+id+'" name="Text '+id+'"/><p:cNvSpPr txBox="1"/><p:nvPr/></p:nvSpPr>'+
    '<p:spPr><a:xfrm><a:off x="730000" y="'+y+'"/><a:ext cx="10700000" cy="'+(id===2?440000:1160000)+'"/></a:xfrm>'+
    '<a:prstGeom prst="rect"><a:avLst/></a:prstGeom><a:noFill/></p:spPr>'+
    '<p:txBody><a:bodyPr wrap="square"><a:normAutofit/></a:bodyPr><a:p><a:r><a:rPr sz="'+size+'" b="'+(id===3?1:0)+'">'+
    fill(color)+'<a:latin typeface="Arial"/></a:rPr><a:t>'+text.replaceAll('&','&amp;')+'</a:t></a:r></a:p></p:txBody></p:sp>';
}

function slidesXml(pages){return pages.map(({title,points},i)=>'<p:sld'+ns+'><p:cSld><p:bg><p:bgPr>'+fill('F7F5FF')+'</p:bgPr></p:bg><p:spTree>'+group+
      box(2,230000,1400,'6443AB','DOTTY     /     '+(i+1)+' of '+pages.length)+box(3,730000,3000,'211B39',title)+
      points.map((p,j)=>box(j+4,1950000+j*1160000,2100,'43375B','•  '+p)).join('')+'</p:spTree></p:cSld></p:sld>');}
module.exports={slidesXml};
