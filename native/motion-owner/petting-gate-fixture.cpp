#include "petting-gate.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_preview::motion;
int main(){
 PettingGate g;
 assert(!g.enter(1,{5,6},96,135,false,false,false,true));
 assert(!g.enter(1,{5,6},96,135,true,true,false,true));
 auto t=g.enter(2,{8,9},96,135,true,false,false,true);assert(t&&g.pending());
 g.move(2,{10,11});assert(!g.take(t->epoch,2,96,135,false,true,true));assert(!g.take(t->epoch,3,96,135,true,true,true));
 assert(!g.take(t->epoch,2,144,135,true,true,true));assert(!g.take(t->epoch,2,96,135,true,false,true));
 auto ready=g.take(t->epoch,2,96,135,true,true,true);assert(ready&&ready->point.x==10&&ready->point.y==11&&!g.pending());assert(!g.take(t->epoch,2,96,135,true,true,true));
 t=g.enter(3,{20,21},144,135,true,false,false,true);assert(t);g.leave(3);assert(!g.take(t->epoch,3,144,135,true,true,true));
 t=g.enter(4,{22,23},144,135,true,false,false,true);assert(t);g.clickOrOwnerChange();assert(!g.take(t->epoch,4,144,135,true,true,true));
 std::cout<<"PASS typed actual-owned-hover epoch, geometry, cancel, no click/duplicate relay; no UI or pointer input.\n";
}
