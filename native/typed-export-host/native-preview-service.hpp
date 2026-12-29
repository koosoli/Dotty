#pragma once
// Direct native media/document preparation. All inputs are immutable snapshots
// created by the trusted local host, never remote JSON or page-supplied paths.
#include "native-export-service.hpp"
#include "wic-codec.h"
#include "pdf-stream.hpp"
#include <functional>
namespace dotty_prepare {
using namespace dotty_export;
using Current=std::function<bool(Context const&)>;
struct Selection{Context context;uint64_t id;Kind kind;Hash digest;Bytes bytes;};
inline bool is_current(Context c,Current const& current){return c.owner&&c.session&&c.generation&&current&&current(c);}
inline std::optional<Selection> snapshot(Context c,Current const& current,SelectedImage source,bool trusted_selected,bool chat_or_reply,bool sending){
 if(!trusted_selected||!chat_or_reply||sending||!is_current(c,current)||!source.id||source.bytes.size()<33||source.bytes.size()>12000000||(source.kind!=Kind::png&&source.kind!=Kind::jpg)||
    (source.kind==Kind::png)!=(source.bytes[0]==137)||!image_dims(source.bytes))return {};
 try{Selection s{c,source.id,source.kind,{},Bytes(source.bytes.begin(),source.bytes.end())};s.digest=sha(s.bytes);return is_current(c,current)?std::optional<Selection>(std::move(s)):std::nullopt;}catch(...){return {};}
}
struct Encoded{Size size;uint32_t quality;Bytes bytes;};
inline std::optional<Encoded> convert(Selection const& src,Current const& current,Crop mode,uint32_t edge,Kind format,bool attachment_copy,bool allow_approximate){
 if(!is_current(src.context,current)||!src.id||src.bytes.size()<33||src.bytes.size()>12000000||uint32_t(mode)>2||(format!=Kind::png&&format!=Kind::jpg))return {};
 try{if(!same(src.digest,sha(src.bytes)))return {};Bytes result(MaxOutput);size_t n=0;uint32_t w=0,h=0;auto status=dotty_native_image_convert(src.bytes.data(),src.bytes.size(),uint32_t(mode),edge,format==Kind::jpg,attachment_copy,allow_approximate,result.data(),result.size(),&w,&h,&n);
  if((status!=1&&status!=2)||!w||!h||!n||n>result.size()||!is_current(src.context,current))return {};
  result.resize(n);if(image_dims(result)!=Size{w,h})return {};return Encoded{{w,h},status,std::move(result)};
 }catch(...){return {};}
}
struct Display{Context context;uint64_t source_id;Hash source_digest;Hash display_digest;Size size;uint32_t quality;Bytes png;};
// Display-only thumbnail uses max edge1280 (both dimensions). Upload/copy
// preserves old width-only cap in a separate explicit host operation.
inline std::optional<Display> attachment_display(Selection const& src,Current const& current,bool local_preview_allowed){
 if(!local_preview_allowed||src.kind!=Kind::png)return {};
 auto image=convert(src,current,Crop::full,1280,Kind::png,false,true);if(!image||image->bytes.size()>5999982)return {};
 auto d=dotty_reply_media_structure(image->bytes.data(),image->bytes.size());if(blood_last_trap_code()!=0||d!=(uint64_t(image->size.w)<<32|image->size.h))return {};
 try{return Display{src.context,src.id,src.digest,sha(image->bytes),image->size,image->quality,std::move(image->bytes)};}catch(...){return {};}
}
// Caller supplies its CURRENT selected snapshot, not requested/replayed IDs.
// This is an inert local PNG URL, never a remote URL or upload command.
inline std::optional<std::string> display_url(Display const& d,Selection const& selected,Current const& current){
 if(d.context!=selected.context||d.source_id!=selected.id||!same(d.source_digest,selected.digest)||!is_current(d.context,current)||d.png.size()>5999982)return {};
 auto dims=dotty_reply_media_structure(d.png.data(),d.png.size());if(blood_last_trap_code()!=0||dims!=(uint64_t(d.size.w)<<32|d.size.h))return {};
 try{if(!same(d.display_digest,sha(d.png))||!same(selected.digest,sha(selected.bytes)))return {};Bytes url(22+4*((d.png.size()+2)/3));auto n=dotty_reply_media_url(d.png.data(),d.png.size(),url.data(),url.size());if(n!=url.size()||blood_last_trap_code()!=0||!is_current(d.context,current))return {};return std::string(reinterpret_cast<char const*>(url.data()),url.size());}catch(...){return {};}
}
inline std::optional<Encoded> attachment_copy(Selection const& src,Current const& current,bool explicit_copy_permit){
 if(!explicit_copy_permit||src.kind!=Kind::png)return {};return convert(src,current,Crop::full,0,Kind::png,true,true);
}
// File conversion permission allows only CPU preparation. The later exact
// bound review/approval remains separate and is the only publication gate.
inline std::optional<Batch> image_batch(Context c,Current const& current,std::span<const Selection> selected,Recipe recipe,std::span<const std::string> names,bool local_conversion_permit,bool allow_approximate){
 if(!local_conversion_permit||!is_current(c,current)||!recipe.valid()||selected.empty()||selected.size()>4||names.size()!=selected.size())return {};
 try{std::vector<SelectedImage> srcs;for(auto const& s:selected){if(s.context!=c||!same(s.digest,sha(s.bytes)))return {};srcs.push_back({s.id,s.kind,s.bytes});}
  auto plan=image_recipe_plan(srcs,recipe);if(!plan)return {};Batch b{c,{}, {},{},"native image recipe "+std::to_string(uint32_t(recipe.crop))+":"+std::to_string(recipe.edge)+":"+std::string(extension(recipe.format))+":quality="+std::to_string(allow_approximate)};size_t sum=0;
  for(size_t i=0;i<selected.size();i++){if(!app_filename(names[i],recipe.format))return {};auto image=convert(selected[i],current,recipe.crop,recipe.edge,recipe.format,false,allow_approximate);if(!image||image->size!=plan->ordered[i].expected||image->bytes.size()>MaxOutput-sum)return {};sum+=image->bytes.size();b.sources.push_back(selected[i].digest);b.outputs.push_back({recipe.format,names[i],std::move(image->bytes)});}
  if(!is_current(c,current))return {};return b;
 }catch(...){return {};}
}
// Fixed hidden print WebView only. Source text comes from the same pure Blood
// document text frame as TXT. Bound original frame digest, PDF bytes and
// current owner revision; no file/physical print, page HTML or arbitrary URL.
inline std::optional<Batch> pdf_batch(Context c,Current const& current,std::span<const uint8_t> document_frame,std::string name,bool local_prepare_permit,ICoreWebView2Environment* env,ICoreWebView2* web,std::function<bool(std::function<bool()>,DWORD)> const& pump_wait){
 if(!local_prepare_permit||!is_current(c,current)||!app_filename(name,Kind::pdf))return {};
 try{auto text=call(Kernel::text,document_frame,MaxFrame);if(!text||text->size()%2||text->size()/2>24000)return {};auto frozen=sha(document_frame);std::wstring words;words.reserve(text->size()/2);for(size_t i=0;i<text->size();i+=2)words.push_back(wchar_t(le16(*text,i)));
  auto pdf=dotty_pdf::render(env,web,words,[&]{return is_current(c,current);},pump_wait);if(!pdf||!is_current(c,current))return {};
  return Batch{c,{},{{Kind::pdf,std::move(name),std::move(*pdf)}},{frozen},"native fixed print A4"};
 }catch(...){return {};}
}
}
