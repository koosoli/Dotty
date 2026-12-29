#include "lazy-native-owner.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_lazy_native;
int main(){unsigned checks=0;auto v=[&](bool ok){assert(ok);++checks;};Scope s{10,20,30,31,40,50,60,70};Facts f{s,true,true,true,true};
 for(unsigned mode=0;mode<16;++mode){Lease x;v(x.arm(s,true,100));auto q=f;q.pendingOwner=mode&1;q.visualOnly=mode&2;q.exactKey=mode&4;q.unblocked=mode&8;v(x.current(q,101)==(mode==15));v(x.release(q,101,true)==(mode==15));}
 for(unsigned field=0;field<8;++field){Lease x;v(x.arm(s,true,100));auto q=f;switch(field){case 0:++q.scope.owner;break;case 1:++q.scope.session;break;case 2:++q.scope.generation;break;case 3:++q.scope.panelGeneration;break;case 4:++q.scope.sequence;break;case 5:++q.scope.revision;break;case 6:++q.scope.settings;break;case 7:++q.scope.visual;break;}v(!x.current(q,101));v(!x.release(q,101,true));}
 Lease x;v(!x.arm(s,false,100));v(!x.arm(s,true,UINT64_MAX));v(x.arm(s,true,100));v(!x.arm(s,true,101));v(x.current(f,30100));v(!x.current(f,30101));v(!x.release(f,101,false));v(x.release(f,101,true));v(!x.release(f,101,true));v(!x.active());v(x.arm(s,true,102));x.clear();v(!x.current(f,103));std::cout<<"PASS "<<checks<<" exact cold visual-only lease, stale/generation/key/timeout/one-use guards; no real HWND or focus\n";}
