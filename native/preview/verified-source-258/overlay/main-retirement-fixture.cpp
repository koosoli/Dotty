#include "main-retirement.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_main_retirement;
int main(){unsigned checks=0;
 for(uint64_t e=1;e<=32;++e)for(uintptr_t p=1;p<=32;++p){Scope s{e,p},other{e,p+1};Gate g;assert(!g.verified(s)&&g.idle()&&!g.release(s));++checks;assert(g.begin(s)&&g.closing()&&!g.begin(s)&&!g.verified(other));++checks;assert(g.complete(s,true)&&g.verified(s)&&!g.verified(other)&&!g.begin(other)&&!g.release(other));++checks;assert(!g.release(s)&&g.begin_detach(s)&&g.busy()&&!g.begin_detach(s)&&!g.begin(other)&&!g.release(other));++checks;assert(g.release(s)&&g.idle()&&!g.verified(s)&&!g.release(s));++checks;
  Gate f;assert(f.begin(s)&&!f.complete(s,false)&&f.quarantined()&&!f.begin(s)&&!f.verified(s)&&!f.release(s));++checks;assert(!f.complete(s,true)&&f.quarantined());++checks;
  Gate m;assert(m.begin(s)&&!m.complete(other,true)&&m.quarantined()&&!m.release(s));++checks;
  Gate c;assert(c.wait_creation(e)&&c.waiting()&&!c.begin(s)&&!c.release(s)&&!c.creation_settled(e+1));++checks;assert(c.creation_settled(e)&&c.idle()&&c.begin(s)&&c.complete(s,true)&&c.begin_detach(s)&&c.release(s));++checks;
 }
 {Gate g;g.fault();assert(g.quarantined()&&!g.begin({1,1})&&!g.wait_creation(1));++checks;}
 std::cout<<"OK: exact main owner retirement "<<checks<<" synthetic close/receipt/pending-creation/one-shot failure checks, no WebView or UI\n";
}