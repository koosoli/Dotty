#include "coordinator.cpp"
#include <iostream>
using namespace dotty_controller;
static const wstring id=L"0123456789abcdef~abcdef01234567",url=L"https://chatgpt.com/dots/"+id,other=L"https://chatgpt.com/dots/abcdef01234567~0123456789abcdef";
static const Source src{11,url,true};
static const wchar_t* good=LR"({"connected":true,"ready":true,"busy":false,"draftPresent":false,"attachmentsPresent":false,"atLatest":true,"workingIndicator":false,"pendingUser":false,"callActive":false,"latestAssistant":{"id":"answer-1","text":"Image"},"latestUser":{"id":"user-1"},"languageCard":null,"imageId":"answer-1"})";
static unsigned count=0;
static void req(bool v){++count;if(!v)throw std::runtime_error("lease check "+std::to_string(count));}
static void status(Coordinator& c,wstring_view raw=good){auto b=c.begin({Op::status},src,1);req(bool(b.command));auto s=b.command->stamp;req(c.dispatch(s,src));req(c.poll(s,src));req(c.complete(s,src,raw,2)==Finish::read);}
int main(){winrt::init_apartment();try{
 auto s=status_from(good);req(bool(s));Request r{Op::image_data,id,url};r.status=*s;r.row=L"answer-1";
 req(build(r).disposition==Disposition::reject);r.display_read_authorized=true;req(build(r).disposition==Disposition::execute);
 r.op=Op::image_rect;req(build(r).disposition==Disposition::reject);r.op=Op::send;req(build(r).disposition==Disposition::reject);r.op=Op::status;req(build(r).disposition==Disposition::reject);
 r.op=Op::image_data;r.gesture=true;req(build(r).disposition==Disposition::reject);r.display_read_authorized=false;req(build(r).disposition==Disposition::execute);
 r.gesture=false;r.display_read_authorized=true;r.row=L"old";req(build(r).disposition==Disposition::reject);r.row=L"answer-1";r.current_url=other;req(build(r).disposition==Disposition::reject);r.current_url=url;r.status.attachments=true;req(build(r).disposition==Disposition::reject);
 Coordinator c;req(c.select(id,true));req(c.attach(src.controller,L"controller_command_123456"));req(c.navigation_complete(src));
 Action a{Op::image_data};a.row=L"answer-1";a.display_read_authorized=true;req(!c.begin(a,src,1).command);status(c);
 a.display_read_authorized=false;req(!c.begin(a,src,3).command);a.display_read_authorized=true;
 req(!c.begin(a,{11,other,true},3).command);req(!c.begin(a,{11,url,false},3).command);req(!c.begin(a,{22,url,true},3).command);
 a.row=L"old";req(!c.begin(a,src,3).command);a.row=L"answer-1";a.op=Op::image_rect;req(!c.begin(a,src,3).command);a.op=Op::send;req(!c.begin(a,src,3).command);a.op=Op::image_data;
 auto b=c.begin(a,src,3);req(bool(b.command));req(!c.begin(a,src,3).command);req(c.cancel(b.command->stamp,src)==Finish::refused);
 req(c.navigating(src.controller));req(!c.begin(a,src,4).command);req(c.navigation_complete(src));req(!c.begin(a,src,4).command);status(c);
 vector<FileMeta> files={{L"test.png",10}};req(c.select_files(src,L"selected_file_token_123456",files,true));req(!c.begin(a,src,4).command);
 std::cout<<"PASS direct-only display lease "<<count<<" guards; no browser/device/files\n";return 0;
 }catch(std::exception const&e){std::cerr<<e.what()<<"\n";return 1;}}
