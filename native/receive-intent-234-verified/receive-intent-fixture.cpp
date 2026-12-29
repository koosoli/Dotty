#include "receive-intent.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_receive_intent;
int main(){
 Scope scope{1,2,3,4,5,6,Panel::chat}; SourcePlan source{6,3,dotty_manual::Rect{10,10,20,20},{{L"Green",{10,30,20,40}},{L"Blue",{30,30,40,40}}}};
 OrdinaryCard card{L"synthetic-row",{L"Green",L"Blue"},true,false};
 dotty_manual::Admission a{true,true,true,true,true};auto p=build(scope,source,card);assert(p&&p->count==3);Gate g;
 auto activate=[&](Plan const& x,POINT at,uint64_t n){assert(g.pointer_down(x,a,at,n)&&g.pointer_up(x,a,at,n+1));};
 activate(*p,{15,15},100);assert(g.take(*p,a,Kind::history,L"",L"",{15,15},101));assert(!g.take(*p,a,Kind::history,L"",L"",{15,15},101));
 activate(*p,{15,35},100);assert(g.take(*p,a,Kind::choice,L"synthetic-row",L"Green",{15,35},102));
 for(int i=0;i<12;i++){
  activate(*p,{15,35},100);auto q=*p;auto adm=a;auto id=L"synthetic-row",label=L"Green";auto k=Kind::choice;POINT point{15,35};uint64_t now=102;
  switch(i){case 0:q.scope.session++;break;case 1:q.scope.layout++;break;case 2:q.scope.remoteGen++;break;case 3:q.scope.localGen++;break;case 4:q.scope.sequence++;break;case 5:q.scope.revision++;break;case 6:label=L"Blue";break;case 7:id=L"wrong";break;case 8:k=Kind::history;break;case 9:adm.hardware=false;break;case 10:now=902;break;case 11:point={35,35};break;}
  assert(!g.take(q,adm,k,id,label,point,now));assert(!g.take(*p,a,Kind::choice,L"synthetic-row",L"Green",{15,35},102));
 }
 assert(g.pointer_down(*p,a,{15,35},100));assert(!g.pointer_up(*p,a,{35,35},101));
 auto wrong=source;wrong.choices[0].label=L"Red";assert(build(scope,wrong,card)->count==1);
 wrong=source;wrong.revision++;assert(!build(scope,wrong,card));
 wrong=source;wrong.sequence++;assert(!build(scope,wrong,card));
 wrong=source;wrong.choices.push_back({L"Third",{50,30,60,40}});assert(build(scope,wrong,card)->count==1);
 wrong=source;wrong.choices[0].rect=wrong.choices[1].rect;auto overlap=build(scope,wrong,card);assert(overlap&&overlap->count==3&&!g.pointer_down(*overlap,a,{35,35},100));
 auto denied=card;denied.ordinary=false;assert(build(scope,source,denied)->count==1);denied=card;denied.selected=true;assert(build(scope,source,denied)->count==1);
 auto peek=scope;peek.panel=Panel::peek;auto peekPlan=build(peek,source,card);assert(peekPlan&&peekPlan->count==2);
 auto synthetic=a;synthetic.notFixture=false;assert(!g.pointer_down(*p,synthetic,{15,35},100));
 std::cout<<"PASS bounded exact choice/history plan; stale scope/revision, wrong label/row/point, cross-target/replay/expired, selected/nonordinary cards, overlap and injection denied\n";
}
