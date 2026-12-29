#pragma once
// Native host fixed OOXML templates, ported from app/xlsx.cjs and app/pptx.cjs.
// Caller supplies only already validated pure Blood rows/slides output.
#include "native-export-service.hpp"
namespace dotty_office {
using namespace dotty_export;
using S=std::string;
inline const S base="http://schemas.openxmlformats.org/",rel=base+"officeDocument/2006/relationships";
inline const S ns=" xmlns:p=\""+base+"presentationml/2006/main\" xmlns:a=\""+base+"drawingml/2006/main\" xmlns:r=\""+rel+"\"";
inline const S group="<p:nvGrpSpPr><p:cNvPr id=\"1\" name=\"Group\"/><p:cNvGrpSpPr/><p:nvPr/></p:nvGrpSpPr><p:grpSpPr/>";
inline S str(std::span<const uint8_t> v){return S(reinterpret_cast<char const*>(v.data()),v.size());}
struct Writer{Bytes frame;size_t zip_size=22;bool add(S const& name,S const& xml){if(name.empty()||name.size()>256||xml.size()>MaxFrame||76+2*name.size()+xml.size()>MaxFrame-zip_size||6+name.size()+xml.size()>MaxFrame-frame.size())return false;zip_size+=76+2*name.size()+xml.size();auto n=name.size(),l=xml.size();for(int i=0;i<2;i++)frame.push_back(uint8_t(n>>(8*i)));for(int i=0;i<4;i++)frame.push_back(uint8_t(l>>(8*i)));frame.insert(frame.end(),name.begin(),name.end());frame.insert(frame.end(),xml.begin(),xml.end());return true;}};
inline std::optional<Writer> rows(std::span<const uint8_t> native){
 Writer w;const auto sheet=base+"spreadsheetml/2006/main",mime=S("application/vnd.openxmlformats-officedocument.spreadsheetml.");
 auto relationship=[](S type,S target){return "<Relationships xmlns=\""+base+"package/2006/relationships\"><Relationship Id=\"rId1\" Type=\""+rel+"/"+type+"\" Target=\""+target+"\"/></Relationships>";};
 if(!w.add("[Content_Types].xml","<Types xmlns=\""+base+"package/2006/content-types\"><Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/><Override PartName=\"/xl/workbook.xml\" ContentType=\""+mime+"sheet.main+xml\"/><Override PartName=\"/xl/worksheets/sheet1.xml\" ContentType=\""+mime+"worksheet+xml\"/></Types>")||
 !w.add("_rels/.rels",relationship("officeDocument","xl/workbook.xml"))||!w.add("xl/workbook.xml","<workbook xmlns=\""+sheet+"\" xmlns:r=\""+rel+"\"><sheets><sheet name=\"Dotty\" sheetId=\"1\" r:id=\"rId1\"/></sheets></workbook>")||!w.add("xl/_rels/workbook.xml.rels",relationship("worksheet","worksheets/sheet1.xml"))||!w.add("xl/worksheets/sheet1.xml","<worksheet xmlns=\""+sheet+"\"><sheetData>"+str(native)+"</sheetData></worksheet>"))return {};return w;
}
inline S theme(){constexpr const char* names[]={"dk1","lt1","dk2","lt2","accent1","accent2","accent3","accent4","accent5","accent6","hlink","folHlink"};constexpr const char* colors[]={"211B39","FFFFFF","43375B","F7F5FF","6443AB","367478","983D67","356AAD","984C27","53632A","234DA1","74328A"};
 const S font="<a:latin typeface=\"Arial\"/><a:ea typeface=\"\"/><a:cs typeface=\"\"/>",solid="<a:solidFill><a:schemeClr val=\"phClr\"/></a:solidFill>",ln="<a:ln>"+solid+"</a:ln>",eff="<a:effectStyle><a:effectLst/></a:effectStyle>";
 S s="<a:theme"+ns+" name=\"Dotty\"><a:themeElements><a:clrScheme name=\"Dotty\">";for(int i=0;i<12;i++)s+="<a:"+S(names[i])+"><a:srgbClr val=\""+colors[i]+"\"/></a:"+names[i]+">";
 return s+"</a:clrScheme><a:fontScheme name=\"Dotty\"><a:majorFont>"+font+"</a:majorFont><a:minorFont>"+font+"</a:minorFont></a:fontScheme><a:fmtScheme name=\"Dotty\"><a:fillStyleLst>"+solid+solid+solid+"</a:fillStyleLst><a:lnStyleLst>"+ln+ln+ln+"</a:lnStyleLst><a:effectStyleLst>"+eff+eff+eff+"</a:effectStyleLst><a:bgFillStyleLst>"+solid+solid+solid+"</a:bgFillStyleLst></a:fmtScheme></a:themeElements></a:theme>";
}
inline std::optional<Writer> slides(std::span<const uint8_t> native){
 std::vector<std::span<const uint8_t>> pages;size_t at=0;while(at<native.size()){if(native.size()-at<4||pages.size()>=8)return {};auto n=le32(native,at);at+=4;if(!n||n>native.size()-at)return {};pages.push_back(native.subspan(at,n));at+=n;}if(pages.empty())return {};
 Writer w;S types="<Types xmlns=\""+base+"package/2006/content-types\"><Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/>";
 auto part=[&](S file,S type,S xml){types+="<Override PartName=\"/ppt/"+file+".xml\" ContentType=\"application/vnd.openxmlformats-officedocument."+(type=="theme"?type:"presentationml."+type)+"+xml\"/>";return w.add("ppt/"+file+".xml",xml);};
 using Link=std::pair<S,S>;auto links=[&](S file,std::vector<Link> const& targets){S s="<Relationships xmlns=\""+base+"package/2006/relationships\">";for(size_t i=0;i<targets.size();i++)s+="<Relationship Id=\"r"+std::to_string(i)+"\" Type=\""+rel+"/"+targets[i].first+"\" Target=\""+targets[i].second+".xml\"/>";return w.add(file+".rels",s+"</Relationships>");};
 std::vector<Link> targets{{"slideMaster","slideMasters/master"}};S ids;for(size_t i=0;i<pages.size();i++){targets.push_back({"slide","slides/s"+std::to_string(i)});ids+="<p:sldId id=\""+std::to_string(256+i)+"\" r:id=\"r"+std::to_string(i+1)+"\"/>";}
 const S blank="<p:cSld><p:spTree>"+group+"</p:spTree></p:cSld>";
 if(!links("_rels/",{{"officeDocument","ppt/presentation"}})||!links("ppt/_rels/presentation.xml",targets)||
 !part("presentation","presentation.main","<p:presentation"+ns+"><p:sldMasterIdLst><p:sldMasterId id=\"2147483648\" r:id=\"r0\"/></p:sldMasterIdLst><p:sldIdLst>"+ids+"</p:sldIdLst><p:sldSz cx=\"12192000\" cy=\"6858000\"/><p:notesSz cx=\"6858000\" cy=\"9144000\"/></p:presentation>")||!part("theme/theme","theme",theme())||
 !part("slideMasters/master","slideMaster","<p:sldMaster"+ns+">"+blank+"<p:clrMap bg1=\"lt1\" tx1=\"dk1\" bg2=\"lt2\" tx2=\"dk2\" accent1=\"accent1\" accent2=\"accent2\" accent3=\"accent3\" accent4=\"accent4\" accent5=\"accent5\" accent6=\"accent6\" hlink=\"hlink\" folHlink=\"folHlink\"/><p:sldLayoutIdLst><p:sldLayoutId id=\"2147483649\" r:id=\"r0\"/></p:sldLayoutIdLst></p:sldMaster>")||!links("ppt/slideMasters/_rels/master.xml",{{"slideLayout","../slideLayouts/blank"},{"theme","../theme/theme"}})||!part("slideLayouts/blank","slideLayout","<p:sldLayout"+ns+" type=\"blank\">"+blank+"</p:sldLayout>")||!links("ppt/slideLayouts/_rels/blank.xml",{{"slideMaster","../slideMasters/master"}}))return {};
 for(size_t i=0;i<pages.size();i++){auto index=std::to_string(i);if(!links("ppt/slides/_rels/s"+index+".xml",{{"slideLayout","../slideLayouts/blank"}})||!part("slides/s"+index,"slide",str(pages[i])))return {};}
 if(!w.add("[Content_Types].xml",types+"</Types>"))return {};return w;
}
inline std::optional<Bytes> build(Kind kind,std::span<const uint8_t> frame){
 try{auto native=call(kind==Kind::xlsx?Kernel::rows:Kernel::slides,frame,MaxFrame);if(!native||(kind!=Kind::xlsx&&kind!=Kind::pptx))return {};auto w=kind==Kind::xlsx?rows(*native):slides(*native);if(!w||!office_frame(kind,w->frame,*native))return {};auto result=call(Kernel::archive,w->frame,w->zip_size);if(!result||result->size()!=w->zip_size)return {};return result;}catch(...){return {};}
}
}
