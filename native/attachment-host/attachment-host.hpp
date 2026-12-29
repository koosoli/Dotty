#pragma once
// Private typed attachment host, no dialog invocation, arbitrary IPC, remote
// file input, clipboard, upload or send. All callbacks trusted native only.
#include "native-export-service.hpp"
#include "wic-codec.h"
#include <functional>
#include <utility>
namespace dotty_attachment {
using namespace dotty_export;
constexpr size_t MaxWire=1310768,MaxPath=480,MaxRead=12000000,MaxPng=5999982;
enum class Panel{none,chat,reply,other};enum class Action{pick_attachments,pick_png,preview,copy,remove,upload_review,upload_accept,upload_cancel};
struct View{uint64_t owner,session,controller,local_generation,remote_generation,reply_sequence,focus_epoch;Panel panel;bool source_exact,top_frame,sending,calling;bool operator==(View const&)const=default;};
struct Gesture{View view;uint64_t serial;Action action;uint64_t source_id;bool native_owner_input;};
struct Identity{uint64_t volume,id_low,id_high;bool operator==(Identity const&)const=default;};
struct Meta{std::wstring path,name;Identity identity;uint64_t size,modified,changed;bool regular,canonical,no_reparse,single_link;bool operator==(Meta const&)const=default;};
struct Entry{uint64_t id;Meta meta;};
struct ReadResult{Meta before,after;Bytes bytes;};
struct PickerTicket{View view;uint64_t serial,nonce_a,nonce_b,expiry;uint32_t purpose;bool operator==(PickerTicket const&)const=default;};
struct Summary{uint64_t id;std::wstring name;uint64_t size;bool operator==(Summary const&)const=default;};
struct UploadReview{View view;uint64_t serial,nonce_a,nonce_b,expiry;std::vector<Summary> files;bool operator==(UploadReview const&)const=default;};
struct Display{View view;Entry source;Size size;Hash png_hash;Bytes png;};
struct Copy{View view;Entry source;Size size;Bytes png;};
enum class Result{denied,cancelled,selected,stale,approved_no_remote_io};
using ReadView=std::function<std::optional<View>()>;
using WireCheck=std::function<bool(uint32_t,std::span<const uint8_t>)>;
using Probe=std::function<std::optional<Meta>(std::wstring const&)>;
using BoundedRead=std::function<std::optional<ReadResult>(Meta const&,size_t)>;
inline bool eligible(View const& c){return c.owner&&c.session&&c.controller&&c.local_generation&&c.remote_generation&&c.source_exact&&c.top_frame&&!c.sending&&!c.calling&&(c.panel==Panel::chat||c.panel==Panel::reply);}
// Same conservative exact local path constraints as native atomic-io; no UNC,
// ADS, device paths, dot navigation, noncanonical case aliases or reparse route.
inline bool path_ok(std::wstring_view s){if(s.size()<4||s.size()>MaxPath||!((s[0]>=L'A'&&s[0]<=L'Z')||(s[0]>=L'a'&&s[0]<=L'z'))||s[1]!=L':'||s[2]!=L'\\')return false;size_t start=3;
 for(size_t i=3;i<=s.size();i++){if(i==s.size()||s[i]==L'\\'){size_t len=i-start;if(!len||len>255||s[i-1]==L'.'||s[i-1]==L' ')return false;start=i+1;continue;}auto c=s[i];if(c<32||c==127||(c>=0x202a&&c<=0x202e)||(c>=0x2066&&c<=0x2069)||c==L'<'||c==L'>'||c==L':'||c==L'"'||c==L'|'||c==L'?'||c==L'*'||c==L'/')return false;if(c>=0xd800&&c<=0xdbff){if(++i>=s.size()||s[i]<0xdc00||s[i]>0xdfff)return false;}else if(c>=0xdc00&&c<=0xdfff)return false;}return true;}
inline std::wstring basename(std::wstring const& s){return s.substr(s.find_last_of(L'\\')+1);}
inline std::optional<std::wstring> normalized(std::wstring const& s){if(s.empty()||s.size()>255)return {};int n=NormalizeString(NormalizationC,s.data(),int(s.size()),nullptr,0);if(n<=0||n>1024)return {};std::wstring v(size_t(n),L'\0');int got=NormalizeString(NormalizationC,s.data(),int(s.size()),v.data(),n);if(got<=0||got>n)return {};v.resize(size_t(got));return v;}
inline bool equal_fold(std::wstring const& a,std::wstring const& b){return CompareStringOrdinal(a.data(),int(a.size()),b.data(),int(b.size()),TRUE)==CSTR_EQUAL;}
inline bool extension_is(std::wstring const& name,std::wstring const& ext){auto p=name.find_last_of(L'.');return p!=std::wstring::npos&&equal_fold(name.substr(p+1),ext);}
inline bool image_extension(std::wstring const& name){for(auto x:{L"png",L"jpg",L"jpeg",L"gif",L"webp",L"bmp",L"tif",L"tiff",L"heic",L"heif",L"avif",L"svg",L"ico"})if(extension_is(name,x))return true;return false;}
inline bool meta_ok(Meta const& m,std::wstring const& exact){if(m.path!=exact||!path_ok(exact)||m.name!=basename(exact)||!m.regular||!m.canonical||!m.no_reparse||!m.single_link||m.identity==Identity{}||m.name.empty()||m.name.size()>255||!normalized(m.name))return false;
 // ASCII files validated against original native full attachment policy; Unicode
 // basename uses the same conservative image/document upper bound. Both modes
 // must accept before an eventual official composer path.
 bool ascii=std::all_of(m.name.begin(),m.name.end(),[](wchar_t c){return c>=32&&c<=126;});if(ascii){Bytes n(m.name.begin(),m.name.end());auto v=dotty_media_attachment(n.data(),n.size(),n.size(),m.size,0);if(blood_last_trap_code()!=0||!v)return false;}
 return m.size<=(image_extension(m.name)?20ULL:512ULL)*1024*1024;}
inline std::optional<std::vector<std::wstring>> paths(uint32_t purpose,std::span<const uint8_t> wire,WireCheck const& check){if(!check||wire.size()<8||wire.size()>MaxWire||!check(purpose,wire))return {};size_t count=le16(wire,4),at=8;if(!count||count>(purpose==2?20u:1u))return {};std::vector<std::wstring> out;
 for(size_t i=0;i<count;i++){if(wire.size()-at<4||wire[at]!=1||wire[at+1]!=0)return {};size_t n=le16(wire,at+2);at+=4;if(!n||n>MaxPath||n>(wire.size()-at)/2)return {};std::wstring p;p.reserve(n);for(size_t k=0;k<n;k++){p.push_back(wchar_t(le16(wire,at)));at+=2;}if(!path_ok(p)||(purpose==4&&!extension_is(basename(p),L"png")))return {};out.push_back(std::move(p));}if(at!=wire.size())return {};return out;}
class Host{
 View view_;DWORD thread_;ReadView read_view_;WireCheck wire_;Probe probe_;BoundedRead read_;uint64_t now_,last_=0,next_id_=1;bool closed_=false,processing_=false;
 std::optional<PickerTicket> picker_;std::optional<UploadReview> upload_;std::vector<Entry> attachments_;std::optional<Entry> local_;
 bool owner()const{return GetCurrentThreadId()==thread_&&!closed_;}
 bool live()const{if(!owner())return false;try{auto c=read_view_();return c&&*c==view_&&eligible(view_);}catch(...){return false;}}
 bool advance(uint64_t ms){if(!owner()||ms<now_)return false;now_=ms;if(picker_&&ms>picker_->expiry)picker_.reset();if(upload_&&ms>upload_->expiry)upload_.reset();return true;}
 bool gesture(Gesture const& g,Action expected,uint64_t ms){if(!live()||g.view!=view_||g.action!=expected||!g.native_owner_input||!g.serial||g.serial<=last_||!advance(ms))return false;last_=g.serial;return true;}
 void revoke(){picker_.reset();upload_.reset();attachments_.clear();local_.reset();}
 Entry const* entry(uint64_t id)const{if(local_&&local_->id==id)return &*local_;auto it=std::find_if(attachments_.begin(),attachments_.end(),[&](auto const& x){return x.id==id;});return it==attachments_.end()?nullptr:&*it;}
 bool same_file(Entry const& e)const{try{auto current=probe_(e.meta.path);return current&&*current==e.meta&&meta_ok(*current,e.meta.path);}catch(...){return false;}}
 bool duplicate(Meta const& meta,std::vector<Entry> const& entries)const{auto name=normalized(meta.name);if(!name)return true;for(auto const& e:entries){auto old=normalized(e.meta.name);if(!old||equal_fold(*name,*old)||equal_fold(meta.path,e.meta.path)||meta.identity==e.meta.identity)return true;}return false;}
 std::optional<Copy> prepare_png(Gesture const& g,Action action,uint64_t ms,bool copy){if(!gesture(g,action,ms)||processing_||picker_||upload_||!g.source_id)return {};auto ptr=entry(g.source_id);if(!ptr||!extension_is(ptr->meta.name,L"png")||ptr->meta.size<33||ptr->meta.size>MaxRead)return {};auto selected=*ptr;auto initial=view_;struct Busy{bool& b;Busy(bool&v):b(v){b=true;}~Busy(){b=false;}} busy(processing_);
  try{if(!same_file(selected))return {};auto data=read_(selected.meta,MaxRead);if(!data||data->before!=selected.meta||data->after!=selected.meta||data->bytes.size()!=selected.meta.size||!live()||view_!=initial||!same_file(selected))return {};
   Bytes png(MaxOutput);size_t n=0;uint32_t w=0,h=0;auto status=dotty_native_image_convert(data->bytes.data(),data->bytes.size(),0,copy?0:1280,0,copy?1:0,1,png.data(),png.size(),&w,&h,&n);if((status!=1&&status!=2)||!n||n>png.size()||!live()||view_!=initial)return {};png.resize(n);if(image_dims(png)!=Size{w,h})return {};auto current=entry(g.source_id);if(!current||current->meta!=selected.meta||!same_file(selected))return {};return Copy{initial,selected,{w,h},std::move(png)};
  }catch(...){return {};}}
 public:
 Host(View view,uint64_t now,ReadView read_view,WireCheck wire,Probe probe,BoundedRead read):view_(view),thread_(GetCurrentThreadId()),read_view_(std::move(read_view)),wire_(std::move(wire)),probe_(std::move(probe)),read_(std::move(read)),now_(now){if(!live()||!wire_||!probe_||!read_)throw std::runtime_error("attachment owner");}
 Host(Host const&)=delete;Host& operator=(Host const&)=delete;
 // Selection is private and discarded on any owner-route/reply/focus change;
 // a fresh host is required on a new owner/session/controller. Protected
 // native modal focus must be represented by the same logical owner view.
 bool update(View next,uint64_t ms){if(!advance(ms)||next.owner!=view_.owner||next.session!=view_.session||next.controller!=view_.controller||next.local_generation<view_.local_generation||next.remote_generation<view_.remote_generation||next.focus_epoch<view_.focus_epoch||(next.remote_generation==view_.remote_generation&&next.reply_sequence<view_.reply_sequence))return false;if(next!=view_){revoke();view_=next;}return true;}
 bool tick(uint64_t ms){return advance(ms);}
 void close(){if(owner()){revoke();closed_=true;}}
 std::vector<Summary> summaries()const{std::vector<Summary> out;if(!live())return out;for(auto const& e:attachments_)out.push_back({e.id,e.meta.name,e.meta.size});return out;}
 std::optional<Summary> local_summary()const{if(!live()||!local_)return {};return Summary{local_->id,local_->meta.name,local_->meta.size};}
 std::optional<PickerTicket> begin(Gesture const& g,uint64_t ms,uint64_t nonceA,uint64_t nonceB){auto action=g.action;if(action!=Action::pick_attachments&&action!=Action::pick_png)return {};if(!gesture(g,action,ms)||processing_||picker_||upload_||(!nonceA&&!nonceB)||ms>UINT64_MAX-120000||(action==Action::pick_attachments&&attachments_.size()>=20))return {};picker_=PickerTicket{view_,g.serial,nonceA,nonceB,ms+120000,action==Action::pick_attachments?2u:4u};return picker_;}
 Result complete(PickerTicket const& ticket,uint32_t status,std::span<const uint8_t> wire,uint64_t ms){if(!advance(ms)||!live()||!picker_||*picker_!=ticket||processing_)return Result::stale;picker_.reset();if(status!=1)return wire.empty()&&status==2?Result::cancelled:Result::denied;auto initial=view_;struct Busy{bool& b;Busy(bool&v):b(v){b=true;}~Busy(){b=false;}} busy(processing_);
  try{auto selected=paths(ticket.purpose,wire,wire_);if(!selected)return Result::denied;std::vector<Entry> result=ticket.purpose==2?attachments_:std::vector<Entry>{};if(result.size()+selected->size()>20||next_id_>UINT64_MAX-selected->size())return Result::denied;auto id=next_id_;for(auto const& p:*selected){auto meta=probe_(p);if(!meta||!meta_ok(*meta,p)||duplicate(*meta,result)||!live()||view_!=initial)return Result::denied;result.push_back({id++,std::move(*meta)});}for(auto const& e:result)if(!same_file(e))return Result::denied;if(!live()||view_!=initial)return Result::stale;if(ticket.purpose==2)attachments_=std::move(result);else local_=std::move(result.front());next_id_=id;return Result::selected;}catch(...){return Result::denied;}}
 bool remove(Gesture const& g,uint64_t ms){if(!gesture(g,Action::remove,ms)||processing_||picker_||upload_)return false;auto it=std::find_if(attachments_.begin(),attachments_.end(),[&](auto const& e){return e.id==g.source_id;});if(it==attachments_.end())return false;attachments_.erase(it);return true;}
 std::optional<Display> preview(Gesture const& g,uint64_t ms){auto c=prepare_png(g,Action::preview,ms,false);if(!c||c->png.size()>MaxPng)return {};auto d=dotty_reply_media_structure(c->png.data(),c->png.size());if(blood_last_trap_code()!=0||d!=(uint64_t(c->size.w)<<32|c->size.h))return {};try{return Display{c->view,c->source,c->size,sha(c->png),std::move(c->png)};}catch(...){return {};}}
 std::optional<std::string> display_url(Display const& d){if(!live()||d.view!=view_||d.png.size()>MaxPng)return {};auto e=entry(d.source.id);if(!e||e->meta!=d.source.meta||!same_file(*e))return {};try{if(!same(d.png_hash,sha(d.png)))return {};auto dims=dotty_reply_media_structure(d.png.data(),d.png.size());if(blood_last_trap_code()!=0||dims!=(uint64_t(d.size.w)<<32|d.size.h))return {};Bytes url(22+4*((d.png.size()+2)/3));auto n=dotty_reply_media_url(d.png.data(),d.png.size(),url.data(),url.size());if(n!=url.size()||blood_last_trap_code()!=0||!live()||d.view!=view_)return {};return std::string(reinterpret_cast<char const*>(url.data()),url.size());}catch(...){return {};}}
 std::optional<Copy> copy(Gesture const& g,uint64_t ms){return prepare_png(g,Action::copy,ms,true);}
 // This only authorizes a future separate official composer flow. No paths,
 // bytes, device/remote access or upload callback returned even on accept.
 std::optional<UploadReview> begin_upload(Gesture const& g,uint64_t ms,uint64_t nonceA,uint64_t nonceB){if(!gesture(g,Action::upload_review,ms)||processing_||picker_||upload_||attachments_.empty()||(!nonceA&&!nonceB)||ms>UINT64_MAX-120000)return {};for(auto const& e:attachments_)if(!same_file(e))return {};upload_=UploadReview{view_,g.serial,nonceA,nonceB,ms+120000,summaries()};return upload_;}
 Result resolve_upload(Gesture const& g,UploadReview const& review,bool accepted,uint64_t ms){if(!gesture(g,accepted?Action::upload_accept:Action::upload_cancel,ms)||!upload_||*upload_!=review||processing_)return Result::stale;upload_.reset();if(!accepted)return Result::cancelled;if(summaries()!=review.files)return Result::denied;for(auto const& e:attachments_)if(!same_file(e))return Result::denied;return live()?Result::approved_no_remote_io:Result::stale;}
};
}
