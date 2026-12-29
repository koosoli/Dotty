#include "local-panel.cpp"
#include "local-reply-image.hpp"
#include <cassert>
#include <fstream>
#include <filesystem>
#include <iostream>
using namespace dotty_local;
const wstring remote_id=L"0123456789abcdef~abcdef01234567",remote_url=L"https://chatgpt.com/dots/"+remote_id;
const Source remote{11,remote_url,true};const LocalSource local{9,LocalOrigin,LocalOrigin,true};
const wchar_t* png_status=LR"({"connected":true,"ready":true,"busy":false,"draftPresent":false,"attachmentsPresent":false,"atLatest":true,"workingIndicator":false,"pendingUser":false,"callActive":false,"latestAssistant":{"id":"image-1","text":"Synthetic image"},"latestUser":{"id":"user-1"},"languageCard":null,"imageId":"image-1"})";
const wchar_t* png_same_row=LR"({"connected":true,"ready":true,"busy":false,"draftPresent":false,"attachmentsPresent":false,"atLatest":true,"workingIndicator":false,"pendingUser":false,"callActive":false,"latestAssistant":{"id":"image-1","text":"Synthetic same row updated"},"latestUser":{"id":"user-1"},"languageCard":null,"imageId":"image-1"})";
const wchar_t* png_status2=LR"({"connected":true,"ready":true,"busy":false,"draftPresent":false,"attachmentsPresent":false,"atLatest":true,"workingIndicator":false,"pendingUser":false,"callActive":false,"latestAssistant":{"id":"image-2","text":"New synthetic image"},"latestUser":{"id":"user-1"},"languageCard":null,"imageId":"image-2"})";
static unsigned count=0;void t(bool ok){assert(ok);assert(blood_last_trap_code()==0);count++;}
wstring read(wchar_t const* name){std::ifstream in(std::filesystem::path(name),std::ios::binary);assert(in);std::string bytes((std::istreambuf_iterator<char>(in)),{});return wstring(to_hstring(bytes));}
Stamp start(Coordinator& c,Action a,uint64_t now){auto b=c.begin(a,remote,now);t(b.decision==Disposition::execute&&b.command.has_value());auto stamp=b.command->stamp;t(c.dispatch(stamp,remote)&&c.poll(stamp,remote));return stamp;}
void status(Coordinator& c,wstring_view raw,uint64_t now){auto stamp=start(c,{Op::status},now);t(c.complete(stamp,remote,raw,now+1)==Finish::read);}
int main(){winrt::init_apartment();t(blood_thread_enter()==0);struct Exit{~Exit(){blood_thread_leave();}}exit;const auto png_url=read(L"synthetic-png-url.txt");
 Coordinator c;t(c.select(remote_id,true));t(c.attach(remote.controller,L"controller_command_123456"));t(c.navigation_complete(remote));status(c,png_status,0);LocalBoundary b;const wstring owner=L"immutable_owner_fixture_1234";t(b.bind(9,owner,1));PanelState state(read(L"synthetic-state.json"));state.synchronize(c);state.set_panel(L"reply");t(state.current_image()==L"image-1");LocalImageDelivery delivery;
 auto req=[](uint32_t id,bool manual){return LocalRequest{id,LocalOp::reply_image,JsonObject::Parse(manual?L"{\"capture\":true}":L"{\"capture\":false}")};};
 auto wire=[&](uint32_t id,wstring_view args){return L"{\"v\":1,\"owner\":"+quote(owner)+L",\"generation\":1,\"id\":"+std::to_wstring(id)+L",\"op\":\"reply_image\",\"args\":"+wstring(args)+L"}";};
 t(!b.receive(local,wire(1,L"{\"capture\":1}")));t(!b.receive(local,wire(1,L"{\"capture\":false,\"image\":\"image-1\"}")));t(!b.receive({8,LocalOrigin,LocalOrigin,true},wire(1,L"{\"capture\":false}")));t(b.receive(local,wire(1,L"{\"capture\":false}")));auto parsed=b.pop(local);t(parsed&&parsed->op==LocalOp::reply_image);
 t(!delivery.begin_display(b,local,state,*parsed,false));t(delivery.begin_display(b,local,state,*parsed,true));t(!delivery.begin_display(b,local,state,req(2,false),true));
 Action data{Op::image_data,false};data.display_read_authorized=true;data.row=L"image-1";auto stamp=start(c,data,3);t(!delivery.bind_remote(2,stamp));t(delivery.bind_remote(parsed->id,stamp));t(!delivery.bind_remote(parsed->id,stamp));t(c.complete(stamp,remote,quote(png_url),4)==Finish::read);auto preview=c.last_preview();t(preview&&preview->dims.width==240&&preview->dims.height==160);
 // Wrong request must not consume current read. Correct request returns exact PNG.
 t(delivery.complete(b,local,state,req(2,false),stamp,&*preview).ValueType()==JsonValueType::Null);auto result=delivery.complete(b,local,state,*parsed,stamp,&*preview);t(result.ValueType()==JsonValueType::String&&wstring(result.GetString())==png_url);t(delivery.complete(b,local,state,*parsed,stamp,&*preview).ValueType()==JsonValueType::Null);
 // Direct-only old manual image retry works without a capture permit and never
 // calls any screenshot/rectangle/device operation. A separate capture-capable
 // compatibility begin still requires explicit native permit.
 auto manual=req(3,true);t(delivery.begin_display(b,local,state,manual,true));t(delivery.bind_remote(3,{state.remote_generation(),99,uint32_t(Op::image_data)}));t(b.arm(local,Permit::reply_capture,5,true));t(!delivery.begin(b,local,state,req(4,true),6,true));t(b.take(local,Permit::reply_capture,6));delivery.invalidate();t(delivery.complete(b,local,state,manual,{state.remote_generation(),99,uint32_t(Op::image_data)},&*preview).ValueType()==JsonValueType::Null);
 t(!delivery.begin(b,local,state,manual,7,true));t(b.arm(local,Permit::reply_capture,7,true));t(delivery.begin(b,local,state,manual,8,true));delivery.invalidate();
 // Same assistant row/text updated: only revision changes, not reply sequence.
 auto sameRow=req(5,false);auto sameStamp=Stamp{state.remote_generation(),100,uint32_t(Op::image_data)};t(delivery.begin_display(b,local,state,sameRow,true));t(delivery.bind_remote(5,sameStamp));auto seq=state.reply_sequence();auto revision=state.reply_revision();status(c,png_same_row,9);state.synchronize(c);t(state.current_image()==L"image-1"&&state.reply_sequence()==seq&&state.reply_revision()>revision);t(delivery.complete(b,local,state,sameRow,sameStamp,&*preview).ValueType()==JsonValueType::Null);
 // Fresh same-row reply may still return exact current validated PNG in later
 // scoped direct read; renderer cancels stale ID/revision independently.
 auto fresh=req(6,false);t(delivery.begin_display(b,local,state,fresh,true));t(delivery.bind_remote(6,sameStamp));result=delivery.complete(b,local,state,fresh,sameStamp,&*preview);t(result.ValueType()==JsonValueType::String&&wstring(result.GetString())==png_url);
 auto next=req(7,false);t(delivery.begin_display(b,local,state,next,true));t(delivery.bind_remote(7,sameStamp));status(c,png_status2,11);state.synchronize(c);t(state.reply_sequence()>seq&&state.current_image()==L"image-2");t(delivery.complete(b,local,state,next,sameStamp,&*preview).ValueType()==JsonValueType::Null);
 auto wrong=sameStamp;wrong.ticket++;t(delivery.begin_display(b,local,state,next,true));t(delivery.bind_remote(7,sameStamp));t(delivery.complete(b,local,state,next,wrong,&*preview).ValueType()==JsonValueType::Null);
 t(delivery.begin_display(b,local,state,next,true));t(delivery.bind_remote(7,sameStamp));auto bad=*preview;bad.png.back()^=1;t(delivery.complete(b,local,state,next,sameStamp,&bad).ValueType()==JsonValueType::Null);
 t(delivery.begin_display(b,local,state,next,true));t(delivery.bind_remote(7,sameStamp));auto cosmetics=JsonObject::Parse(state.snapshot().GetNamedObject(L"preferences").Stringify());cosmetics.Insert(L"showText",JsonValue::CreateBooleanValue(false));state.set_preview_cosmetics(cosmetics);t(!state.text_visible()&&state.current_image().empty());t(delivery.complete(b,local,state,next,sameStamp,&*preview).ValueType()==JsonValueType::Null);t(!delivery.begin_display(b,local,state,next,true));
 cosmetics.Insert(L"showText",JsonValue::CreateBooleanValue(true));state.set_preview_cosmetics(cosmetics);t(delivery.begin_display(b,local,state,next,true));t(delivery.bind_remote(7,sameStamp));state.set_panel(L"none");t(delivery.complete(b,local,state,next,sameStamp,&*preview).ValueType()==JsonValueType::Null);
 std::cout<<"PASS "<<count<<" exact integrated image lifecycle/PNG wrapper checks; direct/manual lease, capture permit ordering, same-row revision, wrong request/stamp, hide/showText and CRC; synthetic only\n";return 0;}
