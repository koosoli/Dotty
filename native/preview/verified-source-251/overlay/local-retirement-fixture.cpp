#include "local-retirement.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_retirement;
int main(){unsigned checks=0;auto v=[&](bool ok){assert(ok);++checks;};Facts f{{{1,2,3,4,5,6,7},8,9},true,true,true,true,true};Source s{10,5,6,true};auto after=f;++after.scope.owner;++after.scope.layout;
 for(unsigned mode=0;mode<32;++mode){Lease x;auto q=f;q.exactNativeKey=mode&1;q.noWork=mode&2;q.sourceQuiescent=mode&4;q.noEditableVisit=mode&8;q.exclusiveOwner=mode&16;v(x.begin(q,100)==(mode==31));}
 Lease x;v(x.begin(f,100));v(!x.begin(f,101));v(x.visible(f,s,101));v(!x.visible(f,s,101));v(x.transferred(f,after,s,102));v(!x.probeHidden(after,1601));v(x.probeHidden(after,1602));auto edit=s;++edit.request;v(!x.complete(after,edit,1603));v(x.complete(after,s,1603));v(!x.complete(after,s,1604));
 for(unsigned field=0;field<9;++field){Lease l;v(l.begin(f,100));auto q=f;switch(field){case 0:++q.scope.id.session;break;case 1:++q.scope.id.localGeneration;break;case 2:++q.scope.id.remoteGeneration;break;case 3:++q.scope.id.panelGeneration;break;case 4:++q.scope.id.sequence;break;case 5:++q.scope.id.revision;break;case 6:++q.scope.id.settings;break;case 7:++q.scope.owner;break;case 8:++q.scope.layout;break;}v(!l.visible(q,s,101));}
 Lease l;v(l.begin(f,100));auto bad=s;bad.clean=false;v(!l.visible(f,bad,101));v(!l.visible(f,s,5101));v(l.visible(f,s,101));auto wrong=after;++wrong.scope.layout;v(!l.transferred(f,wrong,s,102));v(l.transferred(f,after,s,102));v(!l.probeHidden(after,5103));l.clear();v(!l.active());std::cout<<"PASS "<<checks<<" exact positive clean two-phase retirement lease checks; no device/process/profile\n";}
