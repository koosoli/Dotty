#include "blood-reply-lifecycle.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
using namespace dotty_reply;
template<class A,class B> void same(A const&a,B const&b){
 assert(a.generation()==b.generation()&&a.sequence()==b.sequence()&&a.revision()==b.revision()&&a.fresh()==b.fresh()&&a.has_reply()==b.has_reply()&&
 a.waiting()==b.waiting()&&a.working()==b.working()&&a.new_pending()==b.new_pending()&&a.unread()==b.unread()&&a.id()==b.id()&&a.text(true)==b.text(true)&&a.text(false)==b.text(false)&&
 a.image(Panel::peek,true)==b.image(Panel::peek,true)&&a.image(Panel::reply,true)==b.image(Panel::reply,true)&&a.image(Panel::chat,true)==b.image(Panel::chat,true)&&a.card(true)==b.card(true)&&a.card(false)==b.card(false));
}
static uint32_t rng=0x9d3716e9u;
uint32_t rnd(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
bool coin(){return (rnd()&1)!=0;}
int main(){ if(blood_thread_enter()!=0)return 2; struct ThreadExit{~ThreadExit(){blood_thread_leave();}}threadExit;
 ReplyLifecycle old;BloodReplyLifecycle blood;
 std::wstring ids[]={L"",L"row-A",L"row-B",L"row-C",L"row-\u00df",L"row-\u65e5\u672c"};
 std::wstring texts[]={L"",L"A",L"longer stream",L"\uFEFF\u00e4\r\n\U0001F680",std::wstring(12000,L'x'),std::wstring(12001,L'y')};
 std::wstring users[]={L"",L"user-A",L"user-B"};
 uint32_t gen=1;uint64_t now=0;
 for(unsigned i=0;i<100000;i++){
  uint32_t n=rnd()%100;if(n<2)++gen;
  auto id=std::wstring_view(ids[rnd()%std::size(ids)]);
  auto txt=id.empty()?std::wstring_view{}:std::wstring_view(texts[rnd()%std::size(texts)]);
  Observation o{gen,n>10,n>20,coin(),coin(),coin(),id,txt,coin()?id:std::wstring_view{},coin()?id:std::wstring_view{},users[rnd()%3]};
  if(n==3)o.imageId=L"wrong-synthetic-row";
  if(n==4)o.generation=0;
  Preferences p;p.badge=coin();p.replyBubbles=coin();p.autoPopup=coin();p.showWhileOpen=coin();p.animations=coin();p.showText=coin();
  OwnerFacts f;f.panel=Panel(rnd()%7);f.officialVisible=coin();f.localDraft=coin();f.modal=coin();f.dictating=coin();f.localVisible=coin();
  f.sending=coin();f.calling=coin();f.review=coin();f.attachments=coin();
  now+=rnd()%20000;if(n==5&&now>500000)now-=500000;
  if(n==0){assert(old.reset_scope(gen)==blood.reset_scope(gen));}
  else if(n<15){bool read=coin();old.read(f.panel,read);blood.read(f.panel,read);}
  else if(n<30){assert(old.request_reply(o)==blood.request_reply(o));}
  else{
   auto a=old.observe(o,p,f,now),b=blood.observe(o,p,f,now);
   if(a.change!=b.change||a.peek!=b.peek||a.joy!=b.joy||a.requested!=b.requested||a.invalidateMedia!=b.invalidateMedia){std::cerr<<"outcome difference at "<<i<<"\n";return 1;}
  }
  same(old,blood);
 }
 std::cout<<"100,000 differential synthetic state transitions exact\n";
 // Comparable hot sequence: same host strings, same input facts, no UI.
 auto bench=[](auto& state){
  auto start=std::chrono::steady_clock::now();uint64_t sum=0;
  Preferences p;OwnerFacts f;f.panel=Panel::none;f.localVisible=true;
  for(unsigned i=0;i<200000;i++){
   Observation o{42,true,true,false,bool(i%3==0),false,(i%31<15?L"row-A":L"row-B"),(i%7==0?L"text A":L"text B"),L"",L"",L""};
   auto v=state.observe(o,p,f,i*20ull);sum+=uint32_t(v.change)+state.sequence()+state.revision();
  }
  return std::pair{std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count(),sum};
 };
 ReplyLifecycle a;BloodReplyLifecycle b;
 auto x=bench(a),y=bench(b);assert(x.second==y.second);
 std::cout<<"exact 200k bench C++ "<<x.first<<"ms Blood "<<y.first<<"ms checksum "<<x.second<<"\n";
}
