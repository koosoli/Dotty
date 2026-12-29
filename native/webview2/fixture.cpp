#include "adapter.cpp"
using namespace dotty_bridge;
const wstring id=L"0123456789abcdef~abcdef01234567",url=L"https://chatgpt.com/dots/"+id,nonce=L"aabbccddeeff001122334455";
const wchar_t* good=LR"({"connected":true,"ready":true,"busy":false,"draftPresent":false,"attachmentsPresent":false,"atLatest":true,"workingIndicator":false,"pendingUser":false,"callActive":false,"latestAssistant":{"id":"answer-1","text":"Choose an item"},"latestUser":{"id":"user-1"},"languageCard":{"id":"answer-1","labels":["Blue","Red"],"selected":null,"kind":"choice","prompt":"Choose an item"},"imageId":null})";
Request fixture(Op op){
 Request r{op,id,url};r.gesture=true;r.hidden=true;r.nonce=nonce;r.text=L"literal \"quoted\" </script> DOTTY_NATIVE_TEXT_0123456789";
 r.label=L"Blue";r.row=L"answer-1";r.files={{L"hello.txt",123},{L"photo.png",2048}};r.status=*status_from(good);r.attachment_bound=true;r.attachment_ready=true;
 if(op==Op::image_rect||op==Op::image_data)r.status.image_id=r.row;
 return r;
}
int main(int argc,char** argv){
 winrt::init_apartment();
 if(argc==3&&std::string_view(argv[1])=="slot"){auto n=std::stoi(argv[2]);auto r=fixture(Op::status);Stamp st{1,2,1};auto x=n==1?begin_script(r,st,nonce):poll_script(st,nonce,n==3);if(!x)return 2;std::cout<<to_string(hstring(*x));return 0;}
 if(argc==3&&std::string_view(argv[1])=="emit"){
   auto op=Op(std::stoi(argv[2]));auto r=fixture(op);auto result=build(r);
   if(result.disposition!=Disposition::execute)return 2;
   std::cout<<to_string(hstring(result.script));return 0;
 }
 assert(exact_route(url,id));assert(exact_route(L"https://chatgpt.com/dots?id="+id,id));
 assert(!exact_route(L"https://chatgpt.com.evil.example/dots/"+id,id));
 assert(!exact_route(L"https://chatgpt.com/c/"+id,id));assert(!exact_route(L"https://chatgpt.com/dots/"+id+L"?other=1",id));
 assert(!exact_route(L"https://chatgpt.com/dots/overview",L"overview"));
 assert(accept({1,1,1},{1,1,1},true,true));assert(!accept({1,1,1},{2,1,1},true,true));assert(!accept({1,1,1},{1,1,1},false,true));
 auto s=status_from(good);assert(s&&s->connected&&s->card&&s->card->kind==Kind::choice&&s->call==Call::inactive);
 assert(!status_from(L"{}"));assert(!status_from(L"[]"));assert(!status_from(wstring(131073,L'x')));
 assert(status_from(L"{\"connected\":false}")->connected==false);
 const auto raw=to_string(hstring(good));StatusWire wire{};
 assert(dotty_bridge_status_utf8(raw.data(),raw.size(),&wire)==1&&wire.version==1&&wire.card_kind==2&&wire.label_count==2);
 auto c=fixture(Op::choice);assert(build(c).disposition==Disposition::execute);
 c.gesture=false;assert(build(c).disposition==Disposition::reject);c.gesture=true;c.attempted=true;assert(build(c).disposition==Disposition::reject);c.attempted=false;
 c.status.card->kind=Kind::setup;assert(build(c).disposition==Disposition::official);c.status.card->kind=Kind::choice;
 c.status.call=Call::unknown;assert(build(c).disposition==Disposition::official);c.status.call=Call::inactive;
 c.label=L"unavailable";assert(build(c).disposition==Disposition::reject);
 auto a=fixture(Op::prepare);assert(build(a).disposition==Disposition::execute);
 a.gesture=false;assert(build(a).disposition==Disposition::reject);a.gesture=true;a.files={{L"../private",1}};assert(build(a).disposition==Disposition::reject);
 a.files={{L"photo.png",20ull*1024*1024+1}};assert(build(a).disposition==Disposition::reject);
 a.files={{L"x.txt",1},{L"X.TXT",1}};assert(build(a).disposition==Disposition::reject);
 auto send=fixture(Op::send_attached);assert(build(send).disposition==Disposition::execute);
 send.attachment_ready=false;assert(build(send).disposition==Disposition::reject);
 auto at=attachment_from(L"{\"ok\":true,\"ready\":false,\"reason\":\"file-input-prepared\",\"selector\":\"input[type=\\\"file\\\"][data-dotty-attachment-target=\\\"aabbccddeeff001122334455\\\"]\"}",Op::prepare,nonce);
 assert(at&&at->ok&&!at->ready&&!at->selector.empty());
 assert(!attachment_from(L"{\"ok\":true,\"ready\":false,\"reason\":\"file-input-prepared\",\"selector\":\"input\"}",Op::prepare,nonce));
 assert(send_from(L"{\"ok\":false,\"submitted\":true,\"confirmed\":false}")->submitted);
 assert(!send_from(L"{\"ok\":true,\"submitted\":false,\"confirmed\":true}"));
 auto follow=fixture(Op::follow);follow.hidden=false;assert(build(follow).disposition==Disposition::reject);
 auto spoof=fixture(Op::status);spoof.current_url=L"https://example.invalid/";assert(build(spoof).disposition==Disposition::reject);
 for(uint32_t i=1;i<=14;i++)assert(build(fixture(Op(i))).disposition==Disposition::execute);
 assert(execute_checked(nullptr,fixture(Op::status),{1,1,1},nonce,nullptr)==E_INVALIDARG);assert(!begin_script(fixture(Op::status),{1,1,2},nonce));assert(!poll_script({0,1,1},nonce));assert(poll_checked(nullptr,url,id,{1,1,1},nonce,false,nullptr)==E_INVALIDARG);
 std::cout<<"Native route/stamp/status/choice/attachment/send/COM-null fixtures passed; no browser created.\n";
}
