#include "local-panel.cpp"
#include "local-reply-image.hpp"
#include <fstream>
#include <filesystem>
using namespace dotty_local;
const wstring remote_id=L"0123456789abcdef~abcdef01234567",remote_url=L"https://chatgpt.com/dots/"+remote_id;
const Source remote{11,remote_url,true};
const LocalSource local{9,LocalOrigin,LocalOrigin,true};
const wchar_t* png_status=LR"({"connected":true,"ready":true,"busy":false,"draftPresent":false,"attachmentsPresent":false,"atLatest":true,"workingIndicator":false,"pendingUser":false,"callActive":false,"latestAssistant":{"id":"image-1","text":"Synthetic image"},"latestUser":{"id":"user-1"},"languageCard":null,"imageId":"image-1"})";
const wchar_t* png_status2=LR"({"connected":true,"ready":true,"busy":false,"draftPresent":false,"attachmentsPresent":false,"atLatest":true,"workingIndicator":false,"pendingUser":false,"callActive":false,"latestAssistant":{"id":"image-2","text":"Synthetic image"},"latestUser":{"id":"user-1"},"languageCard":null,"imageId":"image-2"})";
wstring read(wchar_t const* name){std::ifstream in(std::filesystem::path(name),std::ios::binary);assert(in);std::string bytes((std::istreambuf_iterator<char>(in)),{});return wstring(to_hstring(bytes));}
Stamp start(Coordinator& c,Action a,uint64_t now){
 auto b=c.begin(a,remote,now);assert(b.decision==Disposition::execute&&b.command);auto stamp=b.command->stamp;
 assert(c.dispatch(stamp,remote)&&c.poll(stamp,remote));return stamp;
}
void status(Coordinator& c,wstring_view raw,uint64_t now){auto t=start(c,{Op::status},now);assert(c.complete(t,remote,raw,now+1)==Finish::read);}
int main(){
 winrt::init_apartment();
 const auto png_url=read(L"synthetic-png-url.txt");
 Coordinator c;assert(c.select(remote_id,true));assert(c.attach(remote.controller,L"controller_command_123456"));assert(c.navigation_complete(remote));status(c,png_status,0);
 LocalBoundary b;const wstring owner=L"immutable_owner_fixture_1234";assert(b.bind(9,owner,1));
 PanelState state(read(L"synthetic-state.json"));state.synchronize(c);state.set_panel(L"reply");assert(state.current_image()==L"image-1");
 LocalImageDelivery delivery;
 auto req=[&](uint32_t id,bool capture){return LocalRequest{id,LocalOp::reply_image,JsonObject::Parse(capture?L"{\"capture\":true}":L"{\"capture\":false}")};};
 auto wire=[&](uint32_t id,wstring_view args){return L"{\"v\":1,\"owner\":"+quote(owner)+L",\"generation\":1,\"id\":"+std::to_wstring(id)+L",\"op\":\"reply_image\",\"args\":"+wstring(args)+L"}";};
 assert(!b.receive(local,wire(1,L"{\"capture\":1}")));assert(!b.receive(local,wire(1,L"{\"capture\":false,\"image\":\"image-1\"}")));
 assert(!b.receive({8,LocalOrigin,LocalOrigin,true},wire(1,L"{\"capture\":false}")));
 assert(b.receive(local,wire(1,L"{\"capture\":false}")));auto parsed=b.pop(local);assert(parsed&&parsed->op==LocalOp::reply_image);
 assert(!delivery.begin(b,local,state,*parsed,2,false));assert(delivery.begin(b,local,state,*parsed,2,true));
 Action data{Op::image_data,true};data.row=L"image-1";auto t=start(c,data,3);assert(delivery.bind_remote(parsed->id,t));
 assert(c.complete(t,remote,quote(png_url),4)==Finish::read);auto preview=c.last_preview();assert(preview&&preview->dims.width==240&&preview->dims.height==160);
 auto result=delivery.complete(b,local,state,*parsed,t,&*preview);assert(result.ValueType()==JsonValueType::String&&wstring(result.GetString())==png_url);
 assert(delivery.complete(b,local,state,*parsed,t,&*preview).ValueType()==JsonValueType::Null);
 auto explicit_req=req(2,true);assert(!delivery.begin(b,local,state,explicit_req,5,true));
 assert(b.arm(local,Permit::reply_capture,5,true));assert(delivery.begin(b,local,state,explicit_req,6,true));
 auto t2=start(c,data,7);assert(delivery.bind_remote(2,t2));assert(c.complete(t2,remote,quote(png_url),8)==Finish::read);
 auto prior=state.reply_sequence();status(c,png_status2,9);state.synchronize(c);assert(state.reply_sequence()>prior&&state.current_image()==L"image-2");
 assert(delivery.complete(b,local,state,explicit_req,t2,&*preview).ValueType()==JsonValueType::Null);
 auto next=req(3,false);assert(delivery.begin(b,local,state,next,11,true));Stamp stamp{state.remote_generation(),99,uint32_t(Op::image_data)};assert(delivery.bind_remote(3,stamp));
 auto wrong=stamp;wrong.ticket++;assert(delivery.complete(b,local,state,next,wrong,&*preview).ValueType()==JsonValueType::Null);
 assert(delivery.begin(b,local,state,next,12,true));assert(delivery.bind_remote(3,stamp));
 auto bad=*preview;bad.png.back()^=1;assert(delivery.complete(b,local,state,next,stamp,&bad).ValueType()==JsonValueType::Null);
 assert(delivery.begin(b,local,state,next,13,true));assert(delivery.bind_remote(3,stamp));state.set_panel(L"none");
 assert(delivery.complete(b,local,state,next,stamp,&*preview).ValueType()==JsonValueType::Null);
 std::cout<<"Native strict PNG local delivery, owner, stale reply/ticket and explicit capture denial passed.\n";
}
