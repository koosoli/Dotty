#include "reply-fit.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_reply;
int main(){
 assert(blood_thread_enter()==0);
 ReplyLifecycle state;Preferences pref;OwnerFacts owner;
 Observation o{1,true,true,false,false,false,L"old",L"Old reply",L"",L"",L"user"};
 auto first=state.observe(o,pref,owner,1);assert(first.change==Change::baseline&&!first.peek&&!state.new_pending()&&state.sequence()==1&&state.text(true)==L"Old reply"&&state.text(false).empty());
 o.text=L"Old streamed";auto stream=state.observe(o,pref,owner,2);assert(stream.change==Change::stream&&state.sequence()==1&&!state.new_pending());
 o.id=L"new";o.text=L"New reply";o.cardId=L"new";auto fresh=state.observe(o,pref,owner,3);assert(fresh.change==Change::arrival&&fresh.peek&&state.sequence()==2&&state.unread()==1&&state.new_pending()&&state.card(true)==L"new"&&state.card(false).empty());
 o.text=L"New reply more";o.imageId=L"new";assert(state.observe(o,pref,owner,4).change==Change::stream&&state.sequence()==2&&state.unread()==1);
 assert(state.image(Panel::peek,true)==L"new"&&state.image(Panel::chat,true).empty()&&state.image(Panel::reply,false).empty());
 o.trusted=false;state.observe(o,pref,owner,5);assert(!state.has_reply()&&state.text(true).empty()&&state.card(true).empty()&&state.image(Panel::peek,true).empty());
 o.trusted=true;assert(state.observe(o,pref,owner,6).change==Change::media&&state.sequence()==2&&state.unread()==1);
 state.read(Panel::peek,false);assert(state.new_pending());state.read(Panel::peek,true);assert(!state.new_pending()&&state.unread()==0);
 // Same ID changed after one confirmed send: once new, then streaming.
 assert(state.request_reply(o));o.text=L"Requested reply";assert(state.observe(o,pref,owner,7).change==Change::arrival&&state.sequence()==3&&!state.waiting());
 o.text=L"Requested reply streamed";assert(state.observe(o,pref,owner,8).change==Change::stream&&state.sequence()==3);
 owner.localDraft=true;o.id=L"third";o.text=L"Third";o.cardId=o.imageId=L"";auto blocked=state.observe(o,pref,owner,9);assert(blocked.change==Change::arrival&&!blocked.peek&&state.unread()==2);
 owner.localDraft=false;o.generation=2;o.id=L"other old";o.text=L"Other route baseline";auto route=state.observe(o,pref,owner,10);assert(route.change==Change::baseline&&!route.peek&&state.unread()==0&&state.sequence()==4);
 o.latest=false;o.id=L"";o.text=L"";assert(state.observe(o,pref,owner,11).change==Change::invalid&&state.text(true).empty());
 o.latest=true;state.observe(o,pref,owner,12);assert(!state.has_reply());
 o.id=L"next";o.text=L"next";owner.officialVisible=true;pref.showWhileOpen=false;assert(!state.observe(o,pref,owner,13).peek&&state.unread()==0&&state.new_pending());
 pref.showWhileOpen=true;owner.officialVisible=false;owner.panel=Panel::chat;
 for(int i=0;i<110;++i){auto id=L"msg"+std::to_wstring(i);o.id=id;state.observe(o,pref,owner,14+i);}
 assert(state.unread()==99);
 pref.badge=false;o.id=L"current";state.observe(o,pref,owner,125);assert(state.unread()==0);
 HistoryScope h;assert(h.transition(1,Panel::chat,true));auto approval=h.approve(1,1,true);assert(approval&&h.accept_open(*approval,true)&&h.visible(1,Panel::history,true));
 auto refresh=h.refresh(2,true);assert(refresh&&h.accept_refresh(*refresh,true));
 auto stale=h.refresh(3,true);assert(stale&&h.transition(1,Panel::reply,true)&&!h.accept_refresh(*stale,true)&&!h.visible(1,Panel::history,true));
 assert(h.transition(2,Panel::chat,true));auto changed=h.approve(2,4,true);assert(changed&&h.transition(3,Panel::chat,true)&&!h.accept_open(*changed,true));
 // Old sizing exact known buckets and CRLF/Unicode UTF16.
 assert((estimate(Panel::peek,u"hello",false)==Size{290,220}));
 assert((estimate(Panel::reply,u"hello",false)==Size{350,330}));
 assert((estimate(Panel::reply,u"hello",true)==Size{350,498}));
 std::u16string many(75,u'A');assert(estimate(Panel::reply,many,false).w==380);
 // Same Unicode rule now asserted through public native whole-text geometry
 // rather than the removed production C++ trim/codepoint helper functions.
 assert(estimate(Panel::reply,std::u16string(73,u'A')+u"\U0001f600",false).w==350);
 assert(estimate(Panel::reply,u"\u00a0"+std::u16string(74,u'A')+u"\ufeff",false).w==350);
 BubbleFit fit;assert(fit.reset(Panel::reply,3,L"reply"));FitStamp stamp{1,3,7,9,10,Panel::reply};
 FitFacts facts{stamp,true,true,true,false,false,false,75,900};
 auto next=fit.apply(stamp,facts,{100,900},650);assert(next&&*next>650&&*next<=800);
 assert(fit.dimensions(Panel::reply,true,u"hello",false,{410,545}).h==*next);
 facts.current.layoutEpoch=10;assert(!fit.apply(stamp,facts,{100,900},650));
 facts.current=stamp;facts.image=true;assert(!fit.apply(stamp,facts,{100,900},650));
 facts.image=false;fit.manual_resize();assert(!fit.apply(stamp,facts,{100,900},650));
 assert((fit.dimensions(Panel::reply,true,u"hello",false,{410,545})==Size{410,545}));
 assert(!fit.reset(Panel::reply,3,L"reply"));assert(fit.reset(Panel::reply,3,L"new")&&!fit.manual());
 facts.current.replyRevision=11;assert(!fit.apply(stamp,facts,{100,900},650));
 PanelTimeout timer;Preferences timeout;timeout.replyTimeout=1;Blockers clear;clear.trusted=true;
 timer.set_panel(Panel::reply,true,0,timeout);assert(timer.tick(999,timeout,clear)==TimeoutAction::none);
 assert(timer.tick(1000,timeout,clear)==TimeoutAction::showFade&&timer.fading());
 assert(timer.tick(1239,timeout,clear)==TimeoutAction::none);assert(timer.tick(1240,timeout,clear)==TimeoutAction::collapse);
 timer.set_panel(Panel::reply,true,2000,timeout);Blockers draft=clear;draft.editing=true;
 assert(timer.tick(3000,timeout,draft)==TimeoutAction::none);assert(timer.tick(4000,timeout,clear)==TimeoutAction::showFade);
 assert(timer.tick(4240,timeout,draft)==TimeoutAction::clearFade);
 timer.set_panel(Panel::reply,true,5000,timeout);timer.blur(5000,clear);assert(timer.tick(5139,timeout,clear)==TimeoutAction::none);
 assert(timer.tick(5140,timeout,clear)==TimeoutAction::collapse);
 timer.set_panel(Panel::reply,false,6000,timeout);timer.blur(6000,clear);assert(timer.tick(6140,timeout,clear)==TimeoutAction::none);
 Blockers unknown;assert(timer.tick(7000,timeout,unknown)==TimeoutAction::none);
 blood_thread_leave();std::cout<<"Reply lifecycle synthetic actual Blood calls pass\n";
}

