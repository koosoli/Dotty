// Independent native transport continuation. This translation unit is included
// by the offline fixture; promotion should split declarations into a header.
#include "adapter.cpp"
#include <cmath>
#include <cstring>
#include <limits>
#include <span>
namespace dotty_transport {
using namespace dotty_bridge;
enum class Role:uint32_t{user=1,assistant=2};
struct Message {Role role; std::string text;};
struct History {vector<Message> messages;size_t bytes=0;};
constexpr size_t HistoryJsonLimit=4*1024*1024, HistoryTextLimit=3*1024*1024;
constexpr size_t PreviewUrlLimit=8000000,PreviewBytesLimit=6000000;
std::optional<History> history_from(wstring_view raw){
 try{
  if(raw.empty()||raw.size()>1000000)return {};
  auto o=JsonObject::Parse(hstring(raw));if(!dotty_bridge::boolean(o,L"ok")||o.Size()!=2)return {};
  auto rows=o.GetNamedArray(L"messages");if(rows.Size()>60)return {};
  History out;
  for(auto value:rows){
   if(value.ValueType()!=JsonValueType::Object)return {};
   auto row=value.GetObject();if(row.Size()!=2)return {};
   auto role=field(row,L"role",12),text=field(row,L"text",12001);
   if(role!=L"user"&&role!=L"assistant")return {};
   if(text.size()==12001&&text.back()!=L'\u2026')return {};
   auto utf8=to_string(hstring(text));
   if(utf8.empty()||utf8.size()>48004||out.bytes+utf8.size()>HistoryTextLimit)return {};
   out.bytes+=utf8.size();out.messages.push_back({role==L"user"?Role::user:Role::assistant,std::move(utf8)});
  }
  return out;
 }catch(...){return {};}
}
void put32(vector<uint8_t>& out,uint32_t v){for(int i=0;i<4;i++)out.push_back(uint8_t(v>>(i*8)));}
vector<uint8_t> history_wire(History const& h){
 vector<uint8_t> out;out.reserve(h.bytes+8+h.messages.size()*8);
 put32(out,1);put32(out,uint32_t(h.messages.size()));
 for(auto const& m:h.messages){put32(out,uint32_t(m.role));put32(out,uint32_t(m.text.size()));out.insert(out.end(),m.text.begin(),m.text.end());}
 return out;
}
struct GateWire{Stamp pending,arrived;uint32_t top_frame,exact;};
bool gate(GateWire const* g,Op op){return g&&g->top_frame==1&&g->exact==1&&g->pending.operation==uint32_t(op)&&accept(g->pending,g->arrived,true,true);}
enum ResultCode:uint32_t{invalid=0,success=1,need_buffer=2};
uint32_t copy_bytes(vector<uint8_t> const& bytes,uint8_t* out,size_t cap,size_t* needed){
 if(!needed)return invalid;*needed=bytes.size();
 if(!out||cap<bytes.size())return need_buffer;
 if(!bytes.empty())std::memcpy(out,bytes.data(),bytes.size());return success;
}
extern "C" __declspec(dllexport) uint32_t dotty_history_decode_utf8(const GateWire* g,const char* raw,size_t n,uint8_t* out,size_t cap,size_t* needed) noexcept{
 if(needed)*needed=0;
 try{
  if(!gate(g,Op::history)||!raw||!n||n>HistoryJsonLimit||!needed)return invalid;
  auto h=history_from(to_hstring(std::string_view(raw,n)));if(!h)return invalid;
  return copy_bytes(history_wire(*h),out,cap,needed);
 }catch(...){return invalid;}
}
struct Viewport{uint32_t width,height;};
struct Rect{uint32_t x,y,width,height;bool operator==(const Rect&)const=default;};
bool viewport_ok(Viewport v){return v.width>=32&&v.height>=32&&v.width<=16384&&v.height<=16384;}
uint32_t bounded_integer(JsonObject const& o,const wchar_t* name,uint32_t max){
 auto v=o.GetNamedValue(name);if(v.ValueType()!=JsonValueType::Number)throw 1;
 double d=v.GetNumber();if(!std::isfinite(d)||d<0||d>max||std::floor(d)!=d)throw 1;return uint32_t(d);
}
bool rect_ok(Rect r,Viewport v){
 return viewport_ok(v)&&r.width>=32&&r.height>=32&&r.x<=v.width&&r.y<=v.height&&r.width<=v.width-r.x&&r.height<=v.height-r.y&&uint64_t(r.width)*r.height<=2000000;
}
std::optional<Rect> rect_from(wstring_view raw,Viewport v){
 try{
  if(raw.empty()||raw.size()>512||!viewport_ok(v))return {};
  auto o=JsonObject::Parse(hstring(raw));if(o.Size()!=4)return {};
  Rect r{bounded_integer(o,L"x",v.width),bounded_integer(o,L"y",v.height),bounded_integer(o,L"width",v.width),bounded_integer(o,L"height",v.height)};
  if(!rect_ok(r,v))return {};return r;
 }catch(...){return {};}
}
extern "C" __declspec(dllexport) uint32_t dotty_image_rect_utf8(const GateWire* g,const char* raw,size_t n,Viewport v,Rect* out) noexcept{
 try{
  if(!out||!gate(g,Op::image_rect)||!raw||!n||n>2048)return invalid;
  auto r=rect_from(to_hstring(std::string_view(raw,n)),v);if(!r)return invalid;*out=*r;return success;
 }catch(...){return invalid;}
}
// CapturePreview frame belongs to the same controller. Native host must verify
// unchanged viewport/rect/route immediately before AND after capture. Crop only
// inward rounded pixel bounds, never reveal adjacent content on fractional DPI.
std::optional<Rect> crop_plan(Rect css,Viewport observed,Viewport frame,Viewport now,Rect after,
                              bool explicit_capture,bool own_controller,bool stamp_current){
 if(!explicit_capture||!own_controller||!stamp_current||observed.width!=now.width||observed.height!=now.height||css!=after||
    !rect_ok(css,observed)||!viewport_ok(frame)||uint64_t(frame.width)*frame.height>32000000)return {};
 // Uniform scaling within one-pixel rounding in either axis. Reject letterbox/
 // mismatched dimensions/scroll changes instead of guessing how to map pixels.
 const auto lhs=int64_t(frame.width)*observed.height,rhs=int64_t(frame.height)*observed.width;
 if(std::abs(lhs-rhs)>int64_t(std::max(observed.width,observed.height)))return {};
 auto ceil_scale=[](uint32_t edge,uint32_t out,uint32_t in){return uint32_t((uint64_t(edge)*out+in-1)/in);};
 auto floor_scale=[](uint32_t edge,uint32_t out,uint32_t in){return uint32_t(uint64_t(edge)*out/in);};
 auto x=ceil_scale(css.x,frame.width,observed.width),y=ceil_scale(css.y,frame.height,observed.height);
 auto right=floor_scale(css.x+css.width,frame.width,observed.width),bottom=floor_scale(css.y+css.height,frame.height,observed.height);
 if(right<=x||bottom<=y||right>frame.width||bottom>frame.height||uint64_t(right-x)*(bottom-y)>8000000)return {};
 return Rect{x,y,right-x,bottom-y};
}
// Fixed C-ABI capture facts supplied by the owning controller, not page text.
// after is independently re-read from original DOM; same_image_id is verified
// from latest assistant/image ID plus route and generation before extraction.
struct CaptureWire{
 Rect before,after;Viewport observed,frame,now;
 uint32_t explicit_capture,own_controller,same_image_id;
};
extern "C" __declspec(dllexport) uint32_t dotty_image_crop_plan(const GateWire* g,const CaptureWire* facts,Rect* out) noexcept{
 if(!facts||!out||!gate(g,Op::image_rect)||facts->same_image_id!=1)return invalid;
 auto r=crop_plan(facts->before,facts->observed,facts->frame,facts->now,facts->after,facts->explicit_capture==1,facts->own_controller==1,true);
 if(!r)return invalid;*out=*r;return success;
}
uint32_t read_be(vector<uint8_t> const& b,size_t p){return uint32_t(b[p])<<24|uint32_t(b[p+1])<<16|uint32_t(b[p+2])<<8|uint32_t(b[p+3]);}
uint32_t crc32(std::span<const uint8_t> bytes){
 uint32_t crc=0xffffffff;
 for(auto v:bytes){crc^=v;for(int i=0;i<8;i++)crc=(crc>>1)^(0xedb88320u&(0u-(crc&1u)));}
 return crc^0xffffffff;
}
struct Preview{Viewport dims;vector<uint8_t> png;};
std::optional<Viewport> png_structure(vector<uint8_t> const& bytes){
 static constexpr uint8_t magic[]={137,80,78,71,13,10,26,10};
 if(bytes.size()<45||bytes.size()>PreviewBytesLimit||!std::equal(std::begin(magic),std::end(magic),bytes.begin()))return {};
 size_t pos=8;unsigned chunks=0;Viewport dims{};bool idat=false;
 while(pos+12<=bytes.size()&&++chunks<=4096){
  const uint32_t n=read_be(bytes,pos);if(n>bytes.size()-pos-12)return {};
  const auto type=read_be(bytes,pos+4);const auto crc=read_be(bytes,pos+8+n);
  if(crc32(std::span<const uint8_t>(bytes).subspan(pos+4,n+4))!=crc)return {};
  if(chunks==1){
   if(type!=0x49484452||n!=13)return {};dims={read_be(bytes,pos+8),read_be(bytes,pos+12)};
   if(!dims.width||!dims.height||dims.width>1280||dims.height>1280)return {};
  }else if(type==0x49484452)return {};
  if(type==0x49444154)idat=true;
  pos+=12+n;
  if(type==0x49454e44)return n==0&&idat&&pos==bytes.size()?std::optional<Viewport>(dims):std::nullopt;
 }
 return {};
}
int base64_char(wchar_t c){
 if(c>=L'A'&&c<=L'Z')return c-L'A';if(c>=L'a'&&c<=L'z')return c-L'a'+26;
 if(c>=L'0'&&c<=L'9')return c-L'0'+52;if(c==L'+')return 62;if(c==L'/')return 63;return -1;
}
std::optional<vector<uint8_t>> base64_bytes(wstring_view s){
 if(s.empty()||s.size()%4||s.size()>PreviewUrlLimit)return {};
 const size_t padding=(s.back()==L'=')+(s[s.size()-2]==L'=');
 const size_t size=s.size()/4*3-padding;if(size>PreviewBytesLimit)return {};
 vector<uint8_t> out;out.reserve(size);
 for(size_t p=0;p<s.size();p+=4){
  const int a=base64_char(s[p]),b=base64_char(s[p+1]);if(a<0||b<0)return {};
  const int c=base64_char(s[p+2]),d=base64_char(s[p+3]);
  const bool last=p+4==s.size();
  if(c<0){if(!last||s[p+2]!=L'='||s[p+3]!=L'='||(b&15))return {};out.push_back(uint8_t(a<<2|b>>4));}
  else if(d<0){if(!last||s[p+3]!=L'='||(c&3))return {};out.push_back(uint8_t(a<<2|b>>4));out.push_back(uint8_t(b<<4|c>>2));}
  else{out.push_back(uint8_t(a<<2|b>>4));out.push_back(uint8_t(b<<4|c>>2));out.push_back(uint8_t(c<<6|d));}
 }
 if(out.size()!=size)return {};return out;
}
std::optional<Preview> preview_from(wstring_view raw){
 try{
  if(raw.empty()||raw.size()>PreviewUrlLimit+16)return {};
  auto v=JsonValue::Parse(hstring(raw));if(v.ValueType()!=JsonValueType::String)return {};
  wstring s(v.GetString());constexpr wstring_view prefix=L"data:image/png;base64,";
  if(s.size()>PreviewUrlLimit||!s.starts_with(prefix))return {};
  auto bytes=base64_bytes(wstring_view(s).substr(prefix.size()));if(!bytes)return {};
  auto dims=png_structure(*bytes);if(!dims)return {};
  // Structure/CRC and dimensions only. Final decode stays system WIC and
  // enforces same bounded dimensions; do not claim decoded pixels here.
  return Preview{*dims,std::move(*bytes)};
 }catch(...){return {};}
}
extern "C" __declspec(dllexport) uint32_t dotty_image_png_utf8(const GateWire* g,const char* raw,size_t n,Viewport* dims,uint8_t* out,size_t cap,size_t* needed) noexcept{
 if(needed)*needed=0;
 try{
  if(!dims||!needed||!gate(g,Op::image_data)||!raw||!n||n>PreviewUrlLimit+16)return invalid;
  auto image=preview_from(to_hstring(std::string_view(raw,n)));if(!image)return invalid;
  auto code=copy_bytes(image->png,out,cap,needed);if(code==success)*dims=image->dims;return code;
 }catch(...){return invalid;}
}
// Offline selected-file transfer state. Only the native user's picker supplies
// selection_token + immutable metadata. Native file paths/handles never enter JS.
enum class TransferPhase{empty,prepared,issued,verified,blocked,consumed};
struct Transfer {
 TransferPhase phase=TransferPhase::empty;
 uint32_t generation=0;wstring target,marker,selection_token,selector;
 vector<FileMeta> chosen;
 bool same_files(vector<FileMeta> const& f)const{
  if(f.size()!=chosen.size())return false;
  for(size_t i=0;i<f.size();i++)if(f[i].name!=chosen[i].name||f[i].size!=chosen[i].size)return false;
  return true;
 }
 bool context(uint32_t gen,wstring_view url,bool top_frame)const{
  return top_frame&&gen==generation&&exact_route(url,target);
 }
 bool prepare(GateWire const& g,wstring_view url,wstring const& id,wstring const& op_marker,
              wstring const& picked_token,vector<FileMeta> const& files,AttachmentStatus const& result,bool explicit_send){
  if(phase!=TransferPhase::empty||!explicit_send||!gate(&g,Op::prepare)||!exact_route(url,id)||!nonce_ok(op_marker)||
     !nonce_ok(picked_token)||!files_json(files)||!result.ok||result.ready||
     result.selector!=L"input[type=\"file\"][data-dotty-attachment-target=\""+op_marker+L"\"]")return false;
  generation=g.pending.generation;target=id;marker=op_marker;selection_token=picked_token;selector=result.selector;chosen=files;phase=TransferPhase::prepared;return true;
 }
 bool issue(uint32_t gen,wstring_view url,bool top_frame,wstring_view token,vector<FileMeta> const& current,bool files_revalidated){
  if(phase!=TransferPhase::prepared||!context(gen,url,top_frame)||token!=selection_token||!same_files(current)||!files_revalidated)return false;
  phase=TransferPhase::issued;return true; // set before CDP; no repeated transfer even if timeout
 }
 bool observe(GateWire const& g,wstring_view url,wstring_view nonce,wstring_view raw){
  if(phase!=TransferPhase::issued||!gate(&g,Op::attachment_status)||!context(g.pending.generation,url,true)||nonce!=marker||raw.size()>32768)return false;
  try{
   auto result=attachment_from(raw,Op::attachment_status,nonce);if(!result){phase=TransferPhase::blocked;return false;}
   if(!result->ready)return false; // still pending/unknown; official fallback at timeout
   auto o=JsonObject::Parse(hstring(raw));auto found=o.GetNamedArray(L"found");if(found.Size()!=chosen.size()){phase=TransferPhase::blocked;return false;}
   vector<wstring> names;
   for(auto item:found){if(item.ValueType()!=JsonValueType::String){phase=TransferPhase::blocked;return false;}wstring name(item.GetString());
    if(std::find(names.begin(),names.end(),name)!=names.end()||std::none_of(chosen.begin(),chosen.end(),[&](auto const& f){return f.name==name;})){phase=TransferPhase::blocked;return false;}names.push_back(name);}
   phase=TransferPhase::verified;return true;
  }catch(...){phase=TransferPhase::blocked;return false;}
 }
 bool consume(uint32_t gen,wstring_view url,bool top_frame,wstring_view nonce,vector<FileMeta> const& current){
  if(phase!=TransferPhase::verified||!context(gen,url,top_frame)||nonce!=marker||!same_files(current))return false;
  phase=TransferPhase::consumed;return true; // explicit send attempt once, even if unconfirmed
 }
 void invalidate(){phase=TransferPhase::blocked;}
};
struct Observation {
 uint32_t generation=0;uint64_t execution_context=0;wstring expected_id,nonce;bool installed=false;
 bool signal(uint32_t gen,uint64_t ctx,wstring_view url,bool known_top_frame,wstring_view message)const{
  return installed&&generation!=0&&generation==gen&&execution_context!=0&&execution_context==ctx&&known_top_frame&&
         exact_route(url,expected_id)&&nonce_ok(nonce)&&message==L"[DOTTY_EVENT:"+nonce+L"]";
 }
};
}
