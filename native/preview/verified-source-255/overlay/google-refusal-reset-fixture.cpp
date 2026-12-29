#include "google-refusal-reset.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_google_reset;
int main(){unsigned checks=0;auto v=[&](bool p){assert(p);++checks;};Facts f{{4,7},true,true,true,true,true,true};
for(unsigned bits=0;bits<16;++bits){Gate x;auto a=f;a.visibleAuth=bits&1;a.disconnected=bits&2;a.noProtectedWork=bits&4;a.knownLoginSource=bits&8;v(x.arm(a,Origin::main,9,10)==(bits==15));}
Gate m;v(m.arm(f,Origin::main,9,10));v(!m.take(f,11));v(!m.completeMain({4,8},9,true,11));v(!m.completeMain(f.scope,8,true,11));v(m.completeMain(f.scope,9,true,11));auto pending=f;pending.mainNavIdle=false;v(!m.take(pending,12));pending=f;pending.popupRetired=false;v(!m.take(pending,13));v(m.take(f,14));v(!m.take(f,15));v(!m.arm(f,Origin::main,10,16));v(!m.preserveResetStart({4,8},20,true,true,17));v(m.preserveResetStart(f.scope,20,true,true,18));v(m.preserveResetStart(f.scope,20,false,true,19));v(!m.completeReset(f.scope,21,true));v(m.completeReset(f.scope,20,true));v(m.restored(f.scope));v(!m.take(f,20));
Gate p;v(p.arm(f,Origin::popup,0,10));v(!p.take(pending,11));v(p.take(f,12));v(!p.arm(f,Origin::popup,0,13));p.clear();v(p.arm(f,Origin::popup,0,14));
Gate c;v(c.arm(f,Origin::main,9,10));v(!c.completeMain(f.scope,9,false,11));v(!c.take(f,12));v(!c.arm(f,Origin::main,10,13));Gate n;v(n.arm(f,Origin::main,9,10));n.superseded(f.scope,10);v(!n.completeMain(f.scope,9,true,12));v(!n.take(f,13));Gate e;v(e.arm(f,Origin::popup,0,10));e.expire(f,5011);v(!e.take(f,5011));
for(unsigned i=0;i<6;++i){Gate x;v(x.arm(f,Origin::popup,0,10));auto a=f;switch(i){case 0:++a.scope.controller;break;case 1:++a.scope.setup;break;case 2:a.visibleAuth=false;break;case 3:a.disconnected=false;break;case 4:a.noProtectedWork=false;break;case 5:a.knownLoginSource=false;break;}v(!x.take(a,11));v(!x.take(f,12));}
std::cout<<"PASS "<<checks<<" exact one-shot Google refusal recovery lease checks; no network, WebView, credential or login action\n";}