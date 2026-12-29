#pragma once
// Source-only native document/media service adapter. Existing shared Blood
// codec and lifecycle generated ABIs; no filesystem paths/handles, no UI
// picker, no browser/clipboard and no publication call.
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#include "runtime-core.h"
#include <vector>
#include <string>
#include <optional>
#include <span>
#include <array>
#include <cstring>
#include <algorithm>
#include <stdexcept>
namespace dotty_export {
using Bytes=std::vector<uint8_t>;
using Id=serviceprobe_Identity;
using Hash=serviceprobe_Digest;
using Token=serviceprobe_Token;
constexpr size_t MaxOutput=16*1024*1024, MaxFrame=65536;
enum class Kind:uint32_t {txt=1,csv,xlsx,pptx,pdf,png,jpg,recipe};
enum class Kernel:uint32_t {text=1,csv,rows,slides,archive};
enum class Crop:uint32_t {full=0,square=1,wide=2};
struct Size{uint32_t w,h;bool operator==(Size const&)const=default;};
struct Area{uint32_t x,y,w,h;bool operator==(Area const&)const=default;};
struct Recipe{Crop crop;uint32_t edge;Kind format;bool valid()const{return uint32_t(crop)<=2&&(edge==256||edge==640||edge==1280)&&(format==Kind::png||format==Kind::jpg);}};
inline bool same(Id a,Id b){return a.a==b.a&&a.b==b.b&&a.c==b.c;}
inline bool same(Hash a,Hash b){return a.a==b.a&&a.b==b.b&&a.c==b.c&&a.d==b.d;}
inline bool same(Token a,Token b){return a.generation==b.generation&&a.serial==b.serial&&a.nonce_a==b.nonce_a&&a.nonce_b==b.nonce_b&&a.expiry==b.expiry;}
inline Hash sha_chunks(std::span<const std::span<const uint8_t>> chunks){
 BCRYPT_ALG_HANDLE alg=nullptr;BCRYPT_HASH_HANDLE h=nullptr;Hash out{};DWORD len=0,n=0;Bytes object;size_t total=0;
 if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)throw std::runtime_error("hash provider");
 auto close=[&]{if(h)BCryptDestroyHash(h);if(alg)BCryptCloseAlgorithmProvider(alg,0);};
 try{
  if(BCryptGetProperty(alg,BCRYPT_OBJECT_LENGTH,reinterpret_cast<PUCHAR>(&len),sizeof(len),&n,0)<0||!len||len>65536)throw std::runtime_error("hash object");
  object.resize(len);
  if(BCryptCreateHash(alg,&h,object.data(),len,nullptr,0,0)<0)throw std::runtime_error("hash create");
  for(auto bytes:chunks){
   if(bytes.size()>MaxOutput+65536-total)throw std::runtime_error("hash size");total+=bytes.size();
   if(!bytes.empty()&&BCryptHashData(h,const_cast<PUCHAR>(bytes.data()),static_cast<ULONG>(bytes.size()),0)<0)throw std::runtime_error("hash data");
  }
  if(BCryptFinishHash(h,reinterpret_cast<PUCHAR>(&out),sizeof(out),0)<0)throw std::runtime_error("hash finish");
  close();return out;
 }catch(...){close();throw;}
}
inline Hash sha(std::span<const uint8_t> bytes){std::array<std::span<const uint8_t>,1> v{bytes};return sha_chunks(v);}
inline void put64(Bytes& b,uint64_t n){for(int i=0;i<8;i++)b.push_back(uint8_t(n>>(8*i)));}
inline void putstr(Bytes& b,std::string_view s){if(s.size()>1024)throw std::runtime_error("manifest field");put64(b,s.size());b.insert(b.end(),s.begin(),s.end());}
inline void putid(Bytes& b,Id id){put64(b,id.a);put64(b,id.b);put64(b,id.c);}
inline void puthash(Bytes& b,Hash h){put64(b,h.a);put64(b,h.b);put64(b,h.c);put64(b,h.d);}
inline std::optional<Bytes> call(Kernel k,std::span<const uint8_t> input,size_t cap){
 if(input.empty()||input.size()>MaxFrame||cap==0||cap>MaxFrame)return {};
 Bytes out(cap);uint64_t n=0;
 switch(k){
 case Kernel::text:n=dotty_document_text(input.data(),input.size(),out.data(),out.size());break;
 case Kernel::csv:n=dotty_csv_table(input.data(),input.size(),out.data(),out.size());break;
 case Kernel::rows:n=dotty_xlsx_rows(input.data(),input.size(),out.data(),out.size());break;
 case Kernel::slides:n=dotty_pptx_slides(input.data(),input.size(),out.data(),out.size());break;
 case Kernel::archive:n=dotty_office_archive(input.data(),input.size(),out.data(),out.size());break;
 default:return {};
 }
 if(blood_last_trap_code()!=0||n==0||n>out.size())return {};
 out.resize(size_t(n));return out;
}
inline uint16_t le16(std::span<const uint8_t> b,size_t p){return uint16_t(b[p]|uint16_t(b[p+1])<<8);}
inline uint32_t le32(std::span<const uint8_t> b,size_t p){return uint32_t(b[p])|uint32_t(b[p+1])<<8|uint32_t(b[p+2])<<16|uint32_t(b[p+3])<<24;}
inline std::string utf16_to_utf8(std::span<const uint8_t> b){
 // Match JS Buffer UTF8 replacement for unpaired surrogates, including NUL.
 if(b.size()%2)throw std::runtime_error("text framing");
 std::string out;out.reserve(b.size());
 for(size_t p=0;p<b.size();p+=2){
  uint32_t c=le16(b,p);
  if(c>=0xd800&&c<=0xdbff&&p+3<b.size()){
   auto d=le16(b,p+2);if(d>=0xdc00&&d<=0xdfff){c=0x10000+((c-0xd800)<<10)+(d-0xdc00);p+=2;}else c=0xfffd;
  }else if(c>=0xd800&&c<=0xdfff)c=0xfffd;
  if(c<0x80)out.push_back(char(c));
  else if(c<0x800){out.push_back(char(0xc0|(c>>6)));out.push_back(char(0x80|(c&63)));}
  else if(c<0x10000){out.push_back(char(0xe0|(c>>12)));out.push_back(char(0x80|((c>>6)&63)));out.push_back(char(0x80|(c&63)));}
  else{out.push_back(char(0xf0|(c>>18)));out.push_back(char(0x80|((c>>12)&63)));out.push_back(char(0x80|((c>>6)&63)));out.push_back(char(0x80|(c&63)));}
 }return out;
}
struct Part{std::string name;std::span<const uint8_t> data;};
inline std::optional<std::vector<Part>> parts(std::span<const uint8_t> in){
 if(in.empty()||in.size()>MaxFrame)return {};
 std::vector<Part> result;
 for(size_t p=0;p<in.size();){
  if(in.size()-p<6||result.size()>=128)return {};
  auto n=le16(in,p);auto l=le32(in,p+2);p+=6;
  if(!n||n>256||n>in.size()-p||l>in.size()-p-n)return {};
  std::string name(reinterpret_cast<char const*>(in.data()+p),n);
  if(std::any_of(name.begin(),name.end(),[](unsigned char c){return c<32||c>126;}))return {};
  p+=n;result.push_back({std::move(name),in.subspan(p,l)});p+=l;
 }
 return result;
}
// Trusted packer input must use the exact fixed OOXML part ordering and
// native-generated dynamic part bytes. Remaining fixed XML templates come
// from the existing validated app packRows/packSlides host boundary, not IPC.
inline bool office_frame(Kind format,std::span<const uint8_t> archive,std::span<const uint8_t> native){
 const auto parsed=parts(archive);if(!parsed)return false;const auto& ps=*parsed;
 auto expected=[&](size_t i,std::string_view n){return i<ps.size()&&ps[i].name==n;};
 if(format==Kind::xlsx){
  if(ps.size()!=5||!expected(0,"[Content_Types].xml")||!expected(1,"_rels/.rels")||!expected(2,"xl/workbook.xml")||
     !expected(3,"xl/_rels/workbook.xml.rels")||!expected(4,"xl/worksheets/sheet1.xml"))return false;
  const std::string pre="<worksheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\"><sheetData>",post="</sheetData></worksheet>";
  const auto& d=ps[4].data;
  return d.size()==pre.size()+native.size()+post.size()&&std::equal(pre.begin(),pre.end(),d.begin())&&
   std::equal(native.begin(),native.end(),d.begin()+pre.size())&&std::equal(post.begin(),post.end(),d.end()-post.size());
 }
 if(format!=Kind::pptx||ps.size()<10||!expected(0,"_rels/.rels")||!expected(1,"ppt/_rels/presentation.xml.rels")||
    !expected(2,"ppt/presentation.xml")||!expected(3,"ppt/theme/theme.xml")||!expected(4,"ppt/slideMasters/master.xml")||
    !expected(5,"ppt/slideMasters/_rels/master.xml.rels")||!expected(6,"ppt/slideLayouts/blank.xml")||!expected(7,"ppt/slideLayouts/_rels/blank.xml.rels"))return false;
 size_t at=0,slide=0,i=8;
 while(at<native.size()){
  if(native.size()-at<4||slide>=8)return false;auto len=le32(native,at);at+=4;
  if(!len||len>native.size()-at||!expected(i++,"ppt/slides/_rels/s"+std::to_string(slide)+".xml.rels")||
     !expected(i,"ppt/slides/s"+std::to_string(slide)+".xml")||ps[i].data.size()!=len||
     !std::equal(native.begin()+at,native.begin()+at+len,ps[i].data.begin()))return false;
  i++;at+=len;slide++;
 }
 return slide>0&&i+1==ps.size()&&expected(i,"[Content_Types].xml");
}
inline std::optional<Size> image_dims(std::span<const uint8_t> input){
 if(input.size()<33||input.size()>12000000)return {};
 auto n=input[0]==137?33:input.size(),p=dotty_image_dimensions(input.data(),n);
 if(!p||blood_last_trap_code()!=0)return {};
 return Size{uint32_t(p>>32),uint32_t(p)};
}
inline std::optional<Area> crop(std::span<const uint8_t> input,Crop m){
 auto d=image_dims(input);if(!d||uint32_t(m)>2)return {};
 const auto p=dotty_image_crop(d->w,d->h,int32_t(m));
 if(!p||blood_last_trap_code()!=0)return {};
 return Area{uint32_t(p>>48),uint32_t((p>>32)&65535),uint32_t((p>>16)&65535),uint32_t(p&65535)};
}
// Image preparation is read-only and carries no file path. The trusted
// ServiceIntent owner must issue conversion permission before codec adapter
// invokes Skia/verified optional worker. Native geometry does not imply
// new pixel/encoded-byte parity for WIC or another platform codec.
struct SelectedImage{uint64_t id;Kind kind;std::span<const uint8_t> bytes;};
struct ImagePlan{uint64_t source_id;Hash hash;size_t length;Area area;Size expected;};
struct RecipePlan{Recipe recipe;std::vector<ImagePlan> ordered;bool jpeg_warning;};
inline std::optional<RecipePlan> image_recipe_plan(std::span<const SelectedImage> selected,Recipe recipe){
 if(!recipe.valid()||selected.empty()||selected.size()>4)return {};
 RecipePlan p{recipe,{},recipe.format==Kind::jpg};
 for(auto const& s:selected){
  if(!s.id||(s.kind!=Kind::png&&s.kind!=Kind::jpg)||
     std::any_of(p.ordered.begin(),p.ordered.end(),[&](auto const& x){return x.source_id==s.id;}))return {};
  auto a=crop(s.bytes,recipe.crop);if(!a)return {};
  const double scale=std::min(1.0,double(recipe.edge)/std::max(a->w,a->h));
  auto round=[](double n){auto low=uint32_t(n);return low+uint32_t(n-low>=0.5);};
  Size expected{std::max(1u,round(a->w*scale)),std::max(1u,round(a->h*scale))};
  p.ordered.push_back({s.id,sha(s.bytes),s.bytes.size(),*a,expected});
 }
 return p;
}
struct PreviewPlan{uint64_t source_id;Hash hash;size_t length;Size original;uint32_t resize_width;};
inline std::optional<PreviewPlan> attachment_preview_plan(SelectedImage const& image,bool selected,bool chat_or_reply,bool sending){
 if(!selected||!chat_or_reply||sending||!image.id||image.kind!=Kind::png||image.bytes.size()<33||image.bytes.size()>12000000)return {};
 auto v=dotty_media_png_header(image.bytes.data(),33,image.bytes.size());
 if(v<=1||blood_last_trap_code()!=0)return {};
 Size dims{uint32_t(v>>32),uint32_t(v)};
 return PreviewPlan{image.id,sha(image.bytes),image.bytes.size(),dims,dims.w>1280?1280u:0u};
}
// Existing pure Blood lifecycle ABI from the same verified unified runtime.
// No dynamic load/unload or functions from UI.
struct ServiceApi{
 decltype(&dotty_service_init) init;decltype(&dotty_service_prepare) prepare;
 decltype(&dotty_service_approve) approve;decltype(&dotty_service_revise) revise;
 decltype(&dotty_service_tick) tick;decltype(&dotty_service_reset_root) reset;
};
struct Context{uint64_t owner,session,generation,reply_sequence;bool operator==(Context const&)const=default;};
struct DirectoryFacts{Id root;bool workspace_present;Id workspace;bool target_present;Id target;uint32_t kind;};
struct Output{Kind format;std::string filename;Bytes bytes;};
struct Batch{Context context;DirectoryFacts dir;std::vector<Output> outputs;std::vector<Hash> sources;std::string trusted_manifest;};
inline std::string_view extension(Kind k){
 switch(k){case Kind::txt:return "txt";case Kind::csv:return "csv";case Kind::xlsx:return "xlsx";case Kind::pptx:return "pptx";case Kind::pdf:return "pdf";case Kind::png:return "png";case Kind::jpg:return "jpg";case Kind::recipe:return "json";default:return "";}
}
// Legacy recipe.cjs validate() canonical output property order, data only.
inline Bytes canonical_recipe(Recipe const& recipe){if(!recipe.valid())return {};const auto mode=recipe.crop==Crop::full?"full":recipe.crop==Crop::square?"square":"wide";std::string json="{\"v\":1,\"mode\":\""+std::string(mode)+"\",\"edge\":"+std::to_string(recipe.edge)+",\"format\":\""+std::string(extension(recipe.format))+"\"}";return Bytes(json.begin(),json.end());}
inline bool app_filename(std::string_view n,Kind k){
 auto ext=extension(k);if(ext.empty()||!n.starts_with("Dotty-")||n.size()!=26+ext.size()||n[10]!='-'||n[13]!='-'||n[16]!='-'||n[25]!='.'||!n.ends_with(ext))return false;
 for(size_t i=6;i<16;i++)if(i!=10&&i!=13&&(n[i]<'0'||n[i]>'9'))return false;
 for(size_t i=17;i<25;i++)if(!((n[i]>='0'&&n[i]<='9')||(n[i]>='a'&&n[i]<='f')))return false;
 return true;
}
inline std::optional<serviceprobe_Binding> binding(Batch const& b,Context c,DirectoryFacts dir,std::span<const Hash> sources,std::string_view trusted_manifest){
 if(!c.owner||!c.session||!c.generation||b.outputs.empty()||b.outputs.size()>4||sources.size()>4||dir.kind>1)return {};
 Bytes manifest;std::vector<std::span<const uint8_t>> chunks;size_t length=0;
 put64(manifest,c.owner);put64(manifest,c.session);put64(manifest,c.generation);put64(manifest,c.reply_sequence);
 putid(manifest,dir.root);put64(manifest,dir.workspace_present);putid(manifest,dir.workspace);put64(manifest,dir.target_present);putid(manifest,dir.target);put64(manifest,dir.kind);
 putstr(manifest,trusted_manifest);
 put64(manifest,sources.size());for(const auto& source:sources)puthash(manifest,source);
 put64(manifest,b.outputs.size());std::vector<std::string> seen;
 for(const auto& o:b.outputs){
  if(o.bytes.empty()||o.bytes.size()>MaxOutput-length||!app_filename(o.filename,o.format)||
     (dir.kind==1)!=(o.format==Kind::recipe)||std::find(seen.begin(),seen.end(),o.filename)!=seen.end())return {};
  seen.push_back(o.filename);put64(manifest,uint32_t(o.format));putstr(manifest,o.filename);put64(manifest,o.bytes.size());puthash(manifest,sha(o.bytes));
  length+=o.bytes.size();chunks.emplace_back(o.bytes);
 }
 return serviceprobe_Binding{dir.root,dir.workspace_present,dir.workspace,dir.target_present,dir.target,dir.kind,length,sha_chunks(chunks),sha(manifest)};
}
inline std::optional<serviceprobe_Binding> binding(Batch const& b){return binding(b,b.context,b.dir,b.sources,b.trusted_manifest);}
class ApprovalService{
 ServiceApi api_;serviceprobe_ServiceState state_{};Context context_;DWORD thread_;std::optional<Batch> pending_;
 bool owner(Context c)const{return GetCurrentThreadId()==thread_&&c==context_;}
 void reconcile(){if(!state_.output.serial)pending_.reset();}
 public:
 ApprovalService(ServiceApi api,Context context,uint64_t now,uint64_t mode,Id root):api_(api),context_(context),thread_(GetCurrentThreadId()){
  if(!api_.init||!api_.prepare||!api_.approve||!api_.revise||!api_.tick||!api_.reset||
     api_.init(&state_,context.owner,thread_,now,mode,&root)!=1)throw std::runtime_error("service init");
 }
 ApprovalService(ApprovalService const&)=delete;ApprovalService& operator=(ApprovalService const&)=delete;
 bool revise(Context current,Context next,uint64_t now){
  if(!owner(current)||current.owner!=next.owner)return false;
  const auto ok=api_.revise(&state_,current.owner,thread_,now)==1;reconcile();if(ok)context_=next;return ok;
 }
 bool tick(Context c,uint64_t now){
  if(!owner(c))return false;
  auto ok=api_.tick(&state_,c.owner,thread_,now)==1;reconcile();return ok;
 }
 bool reset(Context current,Context next,uint64_t now,uint64_t mode,Id root){
  if(!owner(current)||current.owner!=next.owner)return false;
  auto ok=api_.reset(&state_,current.owner,thread_,now,mode,&root)==1;reconcile();if(ok)context_=next;return ok;
 }
 std::optional<Token> prepare(Batch batch,uint64_t now,uint64_t nonceA,uint64_t nonceB){
  if(!owner(batch.context)||api_.tick(&state_,context_.owner,thread_,now)!=1)return {};
  reconcile();if(pending_)return {};
  auto p=binding(batch);if(!p)return {};
  auto code=api_.prepare(&state_,context_.owner,thread_,now,nonceA,nonceB,&*p);reconcile();
  if(code!=1)return {};
  pending_=std::move(batch);return state_.output;
 }
 // Evidence is rebuilt from current bound host identity/source manifest, not
 // copied from the old modal, and exact frozen output bytes. No publish API.
 std::optional<Batch> approve(Context c,Token token,bool accepted,DirectoryFacts current,std::vector<Hash> sources,
                              std::string manifest,uint64_t now){
  if(!owner(c)||!pending_)return {};
  auto bind=binding(*pending_,c,current,sources,manifest);
  // Invalid typed evidence denies/consumes if token is authentic by presenting
  // a zeroed binding; wrong token stays governed by the Blood ABI.
  serviceprobe_Binding invalid{};
  auto code=api_.approve(&state_,c.owner,thread_,now,&token,accepted?1:0,bind?&*bind:&invalid);
  std::optional<Batch> granted;
  if(code==1)granted=std::move(pending_);
  reconcile();return granted;
 }
};
}
