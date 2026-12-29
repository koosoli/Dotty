#include "coordinator.cpp"
#include <iostream>
using namespace dotty_controller;
const wstring id=L"0123456789abcdef~abcdef01234567",url=L"https://chatgpt.com/dots/"+id,other=L"https://chatgpt.com/dots/abcdef01234567~0123456789abcdef";
const Source src{11,url,true};
const wstring nonce=L"controller_command_123456",marker=L"attachment_marker_123456",pick=L"selected_file_token_123456";
const wchar_t* good=LR"({"connected":true,"ready":true,"busy":false,"draftPresent":false,"attachmentsPresent":false,"atLatest":true,"workingIndicator":false,"pendingUser":false,"callActive":false,"latestAssistant":{"id":"answer-1","text":"Choose an item"},"latestUser":{"id":"user-1"},"languageCard":{"id":"answer-1","labels":["Blue","Red"],"selected":null,"kind":"choice","prompt":"Choose an item"},"imageId":null})";
const wchar_t* setup=LR"({"connected":true,"ready":true,"busy":false,"draftPresent":false,"attachmentsPresent":false,"atLatest":true,"workingIndicator":false,"pendingUser":false,"callActive":false,"latestAssistant":{"id":"answer-1","text":"Connect computer"},"latestUser":null,"languageCard":{"id":"answer-1","labels":["Connect computer"],"selected":null,"kind":"setup"},"imageId":null})";
const wchar_t* confirmed=L"{\"ok\":true,\"submitted\":true,\"confirmed\":true}";
const wchar_t* ambiguous=L"{\"ok\":false,\"submitted\":true,\"confirmed\":false}";
void attach(Coordinator& c){assert(c.select(id,true));assert(c.attach(src.controller,nonce));assert(c.navigation_complete(src));}
Stamp start(Coordinator& c,Action a,uint64_t now=0){
 auto b=c.begin(a,src,now);assert(b.decision==Disposition::execute&&b.command);
 auto s=b.command->stamp;assert(c.dispatch(s,src));assert(!c.dispatch(s,src));assert(c.poll(s,src));return s;
}
void status(Coordinator& c,wstring_view raw=good,uint64_t now=0){
 auto s=start(c,{Op::status},now);assert(c.complete(s,src,raw,now+1)==Finish::read);assert(c.last_status());
}
Action send(){Action a{Op::send,true};a.text=L"fixture only";return a;}
Action choice(wstring label=L"Blue"){Action a{Op::choice,true};a.label=label;return a;}
int main(){
 winrt::init_apartment();
 // Binding is app-owned, never inferred from arbitrary browser navigation.
 Coordinator c;assert(!c.select(id,false));assert(!c.select(L"overview",true));attach(c);
 assert(c.snapshot().link==Link::bound&&!c.snapshot().connected);
 assert(c.begin(send(),src,0).decision==Disposition::reject);
 assert(c.begin({Op::status},{11,other,true},0).decision==Disposition::reject);
 assert(c.begin({Op::status},{11,url,false},0).decision==Disposition::reject);
 auto s=start(c,{Op::status});assert(!c.begin({Op::status},src,0).command);
 auto wrong=s;wrong.ticket++;assert(c.complete(wrong,src,good,1)==Finish::ignored);
 assert(c.complete(s,{22,url,true},good,1)==Finish::ignored);
 assert(c.complete(s,src,good,1)==Finish::read);assert(c.complete(s,src,good,1)==Finish::ignored);
 assert(c.snapshot().connected&&c.snapshot().link==Link::verified);
 // Planned cancellation is safe; dispatched unknown send requires sticky review.
 auto planned=c.begin(send(),src,2);assert(planned.command);assert(c.cancel(planned.command->stamp,src)==Finish::refused&&!c.snapshot().review_required);
 auto actual=start(c,send(),3);assert(c.complete(actual,src,ambiguous,4)==Finish::review);
 assert(c.snapshot().review==Review::send);assert(c.begin(send(),src,5).decision==Disposition::official);
 assert(!c.acknowledge_review(src,false,true));assert(!c.acknowledge_review({11,other,true},true,true));
 assert(c.acknowledge_review(src,true,true));assert(c.begin(send(),src,5).decision==Disposition::reject);
 status(c,good,5);auto sent=start(c,send(),7);assert(c.complete(sent,src,confirmed,8)==Finish::confirmed);
 assert(!c.snapshot().review_required&&!c.snapshot().has_status);assert(c.complete(sent,src,confirmed,9)==Finish::ignored);
 // Choice attempted once across fresh status. Known setup handoff, no mutation.
 status(c,good,10);auto ch=start(c,choice(),12);assert(c.complete(ch,src,L"true",13)==Finish::confirmed);
 status(c,good,14);assert(c.begin(choice(),src,16).decision==Disposition::reject);
 status(c,setup,17);assert(c.begin(choice(L"Connect computer"),src,19).decision==Disposition::official);
 // Stale route/reload and controller crashes invalidate old send and require review.
 status(c,good,20);auto stale=start(c,send(),22);auto old_generation=c.snapshot().generation;
 assert(c.navigating(src.controller));assert(c.snapshot().generation>old_generation&&c.snapshot().review_required);
 assert(c.navigation_complete(src));assert(c.complete(stale,src,confirmed,23)==Finish::ignored);
 assert(c.lost(src.controller,true)&&c.snapshot().link==Link::crashed);
 assert(c.attach(22,L"new_controller_nonce_1234"));Source src2{22,url,true};assert(c.navigation_complete(src2));
 assert(c.begin(send(),src2,25).decision==Disposition::official);assert(!c.acknowledge_review(src,true,true));assert(c.acknowledge_review(src2,true,true));
 // Wrong route never changes selection; explicit trusted rebind is required.
 assert(c.navigating(22));assert(!c.navigation_complete({22,other,true}));assert(c.snapshot().link==Link::wrong_route);
 assert(c.begin({Op::status},{22,other,true},26).decision==Disposition::reject);
 assert(c.select(L"abcdef01234567~0123456789abcdef",true));assert(c.navigation_complete({22,other,true}));
 // Attachment transfer selected, marked, issued once and preview verified.
 Coordinator f;attach(f);status(f);
 vector<FileMeta> files={{L"one.txt",4},{L"two.png",8}};
 assert(!f.select_files(src,pick,files,false));assert(f.select_files(src,pick,files,true));
 assert(f.begin(send(),src,3).decision==Disposition::reject);
 Action prep{Op::prepare,true};prep.nonce=marker;
 auto ps=start(f,prep,4);
 wstring prepared=L"{\"ok\":true,\"ready\":false,\"reason\":\"file-input-prepared\",\"selector\":"+quote(L"input[type=\"file\"][data-dotty-attachment-target=\""+marker+L"\"]")+L"}";
 assert(f.complete(ps,src,prepared,5)==Finish::waiting);
 auto wrong_files=files;wrong_files[0].size++;assert(!f.issue_transfer(src,pick,wrong_files,true,6));
 assert(!f.issue_transfer(src,pick,files,false,6));assert(f.issue_transfer(src,pick,files,true,6));assert(!f.issue_transfer(src,pick,files,true,6));
 Action attached{Op::send_attached,true};attached.text=L"two fixture files";
 assert(f.begin(attached,src,7).decision==Disposition::reject);
 auto preview=start(f,{Op::attachment_status},7);
 assert(f.complete(preview,src,L"{\"ok\":false,\"ready\":false,\"reason\":\"attachment-upload-in-progress\"}",8)==Finish::waiting);
 auto preview2=start(f,{Op::attachment_status},9);
 assert(f.complete(preview2,src,L"{\"ok\":true,\"ready\":true,\"reason\":\"attachments-observed-and-send-enabled\",\"found\":[\"one.txt\",\"two.png\"]}",10)==Finish::read);
 auto as=start(f,attached,11);assert(f.complete(as,src,confirmed,12)==Finish::confirmed&&f.snapshot().marker_cleanup);
 assert(f.begin(send(),src,13).decision==Disposition::reject);status(f,good,13);
 auto clear=start(f,{Op::attachment_clear},15);assert(f.complete(clear,src,L"true",16)==Finish::confirmed&&!f.snapshot().marker_cleanup);
 // Interrupted transfer never reissues or auto-sends; timeout is sticky.
 Coordinator timeout;attach(timeout);status(timeout);assert(timeout.select_files(src,pick,files,true));
 auto p2=start(timeout,prep,4);assert(timeout.complete(p2,src,prepared,5)==Finish::waiting);
 assert(timeout.issue_transfer(src,pick,files,true,6));assert(timeout.tick(30006)==Finish::review&&timeout.snapshot().review_required);
 assert(!timeout.issue_transfer(src,pick,files,true,30007));assert(timeout.begin(attached,src,30008).decision==Disposition::official);
 // Observe actual current context only, invalidated on navigation; read-only
 // timeout can be retried explicitly but no automatic operation is emitted.
 Coordinator ob;attach(ob);status(ob);Action o{Op::observe};o.nonce=L"observer_nonce_123456";
 auto os=start(ob,o,5);assert(ob.complete(os,src,L"{\"ok\":true}",6)==Finish::read);
 assert(!ob.bind_observer_context(src,42,false));assert(ob.bind_observer_context(src,42,true));
 assert(ob.signal(src,42,L"[DOTTY_EVENT:observer_nonce_123456]"));
 assert(!ob.signal({11,url,false},42,L"[DOTTY_EVENT:observer_nonce_123456]"));
 assert(!ob.signal(src,43,L"[DOTTY_EVENT:observer_nonce_123456]"));
 assert(ob.navigating(11));assert(!ob.signal(src,42,L"[DOTTY_EVENT:observer_nonce_123456]"));assert(ob.navigation_complete(src));
 auto ro=start(ob,{Op::status},100);assert(ob.tick(20100)==Finish::refused);assert(!ob.snapshot().pending&&!ob.snapshot().review_required);assert(ob.complete(ro,src,good,20101)==Finish::ignored);
 // Dispatched cancellation/timeout is review-required, not auto retry.
 Coordinator t;attach(t);status(t);auto t1=start(t,send(),1);assert(t.cancel(t1,src)==Finish::review);assert(t.begin(send(),src,2).decision==Disposition::official);
 std::cout<<"Coordinator lifecycle, trust, single pending, stale callbacks, sticky review, file transfer, choice and observer fixtures passed.\n";
}
