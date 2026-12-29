#include "transport.cpp"
#include <iterator>
#include <io.h>
#include <fcntl.h>
using namespace dotty_transport;
const wstring id=L"0123456789abcdef~abcdef01234567",url=L"https://chatgpt.com/dots/"+id,marker=L"abcdef0123456789abcdef0123456789",selection=L"synthetic_selection_12345";
GateWire g(Op op,uint32_t ticket=1){Stamp s{2,ticket,uint32_t(op)};return {s,s,1,1};}
vector<FileMeta> chosen={{L"document.txt",1024},{L"nice photo.png",2048}};
wstring read_input(){std::string bytes((std::istreambuf_iterator<char>(std::cin)),{});return wstring(to_hstring(bytes));}
int main(int argc,char** argv){
 winrt::init_apartment();
 if(argc==2){
  // Synthetic DOM fixture results supplied on stdin, never live account data.
  std::string mode(argv[1]);auto raw=read_input();
  if(mode=="history"){
   auto h=history_from(raw);if(!h)return 2;auto wire=history_wire(*h);
   // Binary stdout test wire only (console fixture is never a GUI).
   _setmode(_fileno(stdout),_O_BINARY);
   std::cout.write(reinterpret_cast<const char*>(wire.data()),wire.size());return 0;
  }
  if(mode=="rect"){
   auto r=rect_from(raw,{500,500});if(!r)return 2;
   std::cout<<"["<<r->x<<","<<r->y<<","<<r->width<<","<<r->height<<"]";return 0;
  }
  if(mode=="png"){
   auto input=to_string(hstring(raw));auto pg=g(Op::image_data);Viewport dims{};size_t needed=0;
   if(dotty_image_png_utf8(&pg,input.data(),input.size(),&dims,nullptr,0,&needed)!=need_buffer||!needed||needed>PreviewBytesLimit)return 2;
   vector<uint8_t> png(needed,0xcc);if(dotty_image_png_utf8(&pg,input.data(),input.size(),&dims,png.data(),png.size()-1,&needed)!=need_buffer)return 3;
   if(!std::all_of(png.begin(),png.end(),[](auto n){return n==0xcc;}))return 4;
   if(dotty_image_png_utf8(&pg,input.data(),input.size(),&dims,png.data(),png.size(),&needed)!=success)return 5;
   std::cout<<"["<<dims.width<<","<<dims.height<<","<<png.size()<<"]";return 0;
  }
  if(mode=="transfer"){
    try{
     auto o=JsonObject::Parse(hstring(raw));auto p=attachment_from(o.GetNamedObject(L"prepared").Stringify(),Op::prepare,marker);
     Transfer f;if(!p||!f.prepare(g(Op::prepare),url,id,marker,selection,chosen,*p,true))return 2;
     if(!f.issue(2,url,true,selection,chosen,true)||f.issue(2,url,true,selection,chosen,true))return 3;
     if(!f.observe(g(Op::attachment_status,2),url,marker,o.GetNamedObject(L"ready").Stringify()))return 4;
     if(!f.consume(2,url,true,marker,chosen)||f.consume(2,url,true,marker,chosen))return 5;
     std::cout<<"accepted-once";return 0;
    }catch(...){return 6;}
  }
  if(mode=="observer"){
   Observation o{2,42,id,L"aabbccddeeff001122334455",true};
   auto v=JsonValue::Parse(hstring(raw));if(v.ValueType()!=JsonValueType::String)return 2;
   if(!o.signal(2,42,url,true,v.GetString()))return 2;
   std::cout<<"reread-only";return 0;
  }
  return 7;
 }
 auto hg=g(Op::history);const std::string raw="{\"ok\":true,\"messages\":[{\"role\":\"user\",\"text\":\"Hello\"},{\"role\":\"assistant\",\"text\":\"Hi\"}]}";
 size_t need=0;assert(dotty_history_decode_utf8(&hg,raw.data(),raw.size(),nullptr,0,&need)==need_buffer&&need==31);
 vector<uint8_t> buf(need,0xcc);assert(dotty_history_decode_utf8(&hg,raw.data(),raw.size(),buf.data(),need-1,&need)==need_buffer);
 assert(std::all_of(buf.begin(),buf.end(),[](auto n){return n==0xcc;}));
 assert(dotty_history_decode_utf8(&hg,raw.data(),raw.size(),buf.data(),buf.size(),&need)==success);
 assert(buf[0]==1&&buf[4]==2&&buf[8]==1&&buf[12]==5&&buf[21]==2&&buf[25]==2);
 hg.arrived.generation=3;assert(dotty_history_decode_utf8(&hg,raw.data(),raw.size(),buf.data(),buf.size(),&need)==invalid&&need==0);
 assert(!history_from(L"{\"ok\":true,\"messages\":[{\"role\":\"system\",\"text\":\"secret\"}]}"));
 assert(!history_from(L"{\"ok\":true,\"messages\":[{\"role\":\"user\",\"text\":\"ok\",\"meta\":\"secret\"}]}"));
 assert(!history_from(L"{\"ok\":false,\"reason\":\"wrong-dot\"}"));
 assert(!history_from(L"{\"ok\":true,\"messages\":[{\"role\":\"user\",\"text\":\""+wstring(12002,L'x')+L"\"}]}"));
 auto rg=g(Op::image_rect);const std::string rectraw="{\"x\":10,\"y\":15,\"width\":128,\"height\":128}";Rect r{};
 assert(dotty_image_rect_utf8(&rg,rectraw.data(),rectraw.size(),{500,500},&r)==success);
 assert((r==Rect{10,15,128,128}));
 auto crop=crop_plan(r,{500,500},{750,750},{500,500},r,true,true,true);assert((crop&&*crop==Rect{15,23,192,191}));
 assert(!crop_plan(r,{500,500},{750,740},{500,500},r,true,true,true));
 assert(!crop_plan(r,{500,500},{750,750},{499,500},r,true,true,true));
 assert(!crop_plan(r,{500,500},{750,750},{500,500},{11,15,128,128},true,true,true));
 assert(!crop_plan(r,{500,500},{750,750},{500,500},r,false,true,true));
 CaptureWire cap{r,r,{500,500},{750,750},{500,500},1,1,1};Rect pixel{};
 assert(dotty_image_crop_plan(&rg,&cap,&pixel)==success&&pixel==*crop);
 cap.same_image_id=0;assert(dotty_image_crop_plan(&rg,&cap,&pixel)==invalid);
 cap.same_image_id=1;auto stale_rect=rg;stale_rect.arrived.ticket++;assert(dotty_image_crop_plan(&stale_rect,&cap,&pixel)==invalid);
 assert(!rect_from(L"{\"x\":10.5,\"y\":0,\"width\":128,\"height\":128}",{500,500}));
 assert(!rect_from(L"{\"x\":450,\"y\":0,\"width\":128,\"height\":128}",{500,500}));
 assert(!rect_from(L"{\"x\":0,\"y\":0,\"width\":2000,\"height\":2000}",{3000,3000}));
 assert(!preview_from(L"\"https://example.invalid/a.png\""));assert(!preview_from(L"\"data:image/svg+xml;base64,AAAA\""));
 assert(!preview_from(L"\"data:image/png;base64,AB==\""));assert(!preview_from(L"null"));
 const auto prep_result=AttachmentStatus{true,false,L"input[type=\"file\"][data-dotty-attachment-target=\""+marker+L"\"]",L"file-input-prepared"};
 Transfer f;assert(!f.prepare(g(Op::prepare),url,id,marker,selection,chosen,prep_result,false));
 assert(f.prepare(g(Op::prepare),url,id,marker,selection,chosen,prep_result,true));
 auto changed=chosen;changed[0].size++;assert(!f.issue(2,url,true,selection,changed,true));assert(!f.issue(3,url,true,selection,chosen,true));assert(!f.issue(2,url,true,selection,chosen,false));
 assert(f.issue(2,url,true,selection,chosen,true));assert(!f.issue(2,url,true,selection,chosen,true));
 auto status=g(Op::attachment_status,2);const wchar_t* ready=L"{\"ok\":true,\"ready\":true,\"reason\":\"attachments-observed-and-send-enabled\",\"found\":[\"document.txt\",\"nice photo.png\"]}";
 auto stale=status;stale.arrived.ticket++;assert(!f.observe(stale,url,marker,ready));
 assert(!f.consume(2,url,true,marker,chosen));assert(f.observe(status,url,marker,ready));assert(f.consume(2,url,true,marker,chosen));assert(!f.consume(2,url,true,marker,chosen));
 Transfer bad;assert(bad.prepare(g(Op::prepare),url,id,marker,selection,chosen,prep_result,true));assert(bad.issue(2,url,true,selection,chosen,true));
 assert(!bad.observe(status,url,marker,L"{\"ok\":true,\"ready\":true,\"reason\":\"fake\",\"found\":[\"document.txt\",\"document.txt\"]}"));assert(!bad.consume(2,url,true,marker,chosen));assert(bad.phase==TransferPhase::blocked);
 Observation ob{2,42,id,L"aabbccddeeff001122334455",true};auto signal=L"[DOTTY_EVENT:"+ob.nonce+L"]";
 assert(ob.signal(2,42,url,true,signal));assert(!ob.signal(2,0,url,true,signal));assert(!ob.signal(2,42,url,false,signal));assert(!ob.signal(3,42,url,true,signal));assert(!ob.signal(2,42,url,true,signal+L" extra"));
 std::cout<<"Native bounded transport, crop metadata, transfer once and observer context guards passed.\n";
}
