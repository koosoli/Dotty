'use strict';
const {parse}=require('./protocol.js');
const {archive}=require('./office-zip.cjs');

function slides(raw){
  const deck=parse(raw,'slides')?.item;
  const valid=(s,n)=>typeof s==='string'&&s.trim()&&s.length<=n&&
    !/[<>\x00-\x1f\\\u202a-\u202e\u2066-\u2069\ufffe\uffff\ud800-\udfff]|[a-z][a-z0-9+.-]*:\/\/|www\.|\/\/|(?:data|file|javascript|mailto):/iu.test(s);
  if(!deck||Object.keys(deck).sort().join()!=='slides,v'||!Array.isArray(deck.slides)||
    !deck.slides.length||deck.slides.length>8)return null;
  return deck.slides.every(s=>s&&Object.keys(s).sort().join()==='points,title'&&
    valid(s.title,42)&&Array.isArray(s.points)&&s.points.length>=1&&s.points.length<=4&&
    s.points.every(p=>valid(p,68)))?deck.slides:null;
}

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
function theme(){
  const names='dk1 lt1 dk2 lt2 accent1 accent2 accent3 accent4 accent5 accent6 hlink folHlink'.split(' ');
  const colors='211B39 FFFFFF 43375B F7F5FF 6443AB 367478 983D67 356AAD 984C27 53632A 234DA1 74328A'.split(' ');
  const font='<a:latin typeface="Arial"/><a:ea typeface=""/><a:cs typeface=""/>';
  const solid='<a:solidFill><a:schemeClr val="phClr"/></a:solidFill>';
  return '<a:theme'+ns+' name="Dotty"><a:themeElements><a:clrScheme name="Dotty">'+
    names.map((n,i)=>'<a:'+n+'><a:srgbClr val="'+colors[i]+'"/></a:'+n+'>').join('')+
    '</a:clrScheme><a:fontScheme name="Dotty"><a:majorFont>'+font+'</a:majorFont><a:minorFont>'+font+'</a:minorFont></a:fontScheme>'+
    '<a:fmtScheme name="Dotty"><a:fillStyleLst>'+solid.repeat(3)+'</a:fillStyleLst><a:lnStyleLst>'+
    ('<a:ln>'+solid+'</a:ln>').repeat(3)+'</a:lnStyleLst><a:effectStyleLst>'+
    '<a:effectStyle><a:effectLst/></a:effectStyle>'.repeat(3)+'</a:effectStyleLst><a:bgFillStyleLst>'+
    solid.repeat(3)+'</a:bgFillStyleLst></a:fmtScheme></a:themeElements></a:theme>';
}

function pptx(raw){
  const pages=slides(raw);
  if(!pages)throw Error('slides');
  const parts={};
  let types='<Types xmlns="'+base+'package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>';
  function part(file,type,xml){
    parts['ppt/'+file+'.xml']=xml;
    types+='<Override PartName="/ppt/'+file+'.xml" ContentType="application/vnd.openxmlformats-officedocument.'+
      (type==='theme'?type:'presentationml.'+type)+'+xml"/>';
  }
  function links(file,targets){
    parts[file+'.rels']='<Relationships xmlns="'+base+'package/2006/relationships">'+
      targets.map(([type,name],i)=>'<Relationship Id="r'+i+'" Type="'+rel+'/'+type+'" Target="'+name+'.xml"/>').join('')+'</Relationships>';
  }
  links('_rels/',[['officeDocument','ppt/presentation']]);
  links('ppt/_rels/presentation.xml',[['slideMaster','slideMasters/master'],...pages.map((_,i)=>['slide','slides/s'+i])]);
  part('presentation','presentation.main','<p:presentation'+ns+'><p:sldMasterIdLst><p:sldMasterId id="2147483648" r:id="r0"/></p:sldMasterIdLst><p:sldIdLst>'+
    pages.map((_,i)=>'<p:sldId id="'+(256+i)+'" r:id="r'+(1+i)+'"/>').join('')+
    '</p:sldIdLst><p:sldSz cx="12192000" cy="6858000"/><p:notesSz cx="6858000" cy="9144000"/></p:presentation>');
  part('theme/theme','theme',theme());
  const blank='<p:cSld><p:spTree>'+group+'</p:spTree></p:cSld>';
  part('slideMasters/master','slideMaster','<p:sldMaster'+ns+'>'+blank+
    '<p:clrMap bg1="lt1" tx1="dk1" bg2="lt2" tx2="dk2" accent1="accent1" accent2="accent2" accent3="accent3" accent4="accent4" accent5="accent5" accent6="accent6" hlink="hlink" folHlink="folHlink"/>'+
    '<p:sldLayoutIdLst><p:sldLayoutId id="2147483649" r:id="r0"/></p:sldLayoutIdLst></p:sldMaster>');
  links('ppt/slideMasters/_rels/master.xml',[['slideLayout','../slideLayouts/blank'],['theme','../theme/theme']]);
  part('slideLayouts/blank','slideLayout','<p:sldLayout'+ns+' type="blank">'+blank+'</p:sldLayout>');
  links('ppt/slideLayouts/_rels/blank.xml',[['slideMaster','../slideMasters/master']]);
  pages.forEach(({title,points},i)=>{
    links('ppt/slides/_rels/s'+i+'.xml',[['slideLayout','../slideLayouts/blank']]);
    part('slides/s'+i,'slide','<p:sld'+ns+'><p:cSld><p:bg><p:bgPr>'+fill('F7F5FF')+'</p:bgPr></p:bg><p:spTree>'+group+
      box(2,230000,1400,'6443AB','DOTTY     /     '+(i+1)+' of '+pages.length)+box(3,730000,3000,'211B39',title)+
      points.map((p,j)=>box(j+4,1950000+j*1160000,2100,'43375B','•  '+p)).join('')+'</p:spTree></p:cSld></p:sld>');
  });
  parts['[Content_Types].xml']=types+'</Types>';
  return archive(parts);
}
module.exports={slides,pptx};
