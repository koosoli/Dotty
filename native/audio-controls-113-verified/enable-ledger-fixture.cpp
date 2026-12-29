#include "audio-enable-ledger.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_audio_preferences;
int main(){EnableLedger l;ControlScope a{1,2,3,4,10,true,true,true,true,false,false};assert(l.record(a,normal_sound,true,1,100));assert(!l.record(a,auto_read,true,1,101));assert(l.record(a,clippy_sound,true,2,102));assert(l.record(a,clippy_sound,false,3,103));auto s=l.consume_save(a,4,7,104);assert(s&&s->explicit_enable==normal_sound);assert(!l.consume_save(a,4,7,105));s=l.consume_save(a,5,7,106);assert(s&&s->explicit_enable==0);
 assert(l.record(a,auto_read,true,6,107));auto b=a;++b.focus_epoch;s=l.consume_save(b,7,auto_read,108);assert(s&&s->explicit_enable==0);
 assert(l.record(b,auto_read,true,8,109));s=l.consume_save(b,9,auto_read,300110);assert(s&&s->explicit_enable==0);
 assert(l.record(b,auto_read,true,10,300111));l.clear();assert(!l.record(b,auto_read,true,10,300112));s=l.consume_save(b,11,auto_read,300113);assert(s&&s->explicit_enable==0);
 assert(l.record(b,normal_sound,true,12,300114));assert(l.record(b,auto_read,true,13,300115));s=l.consume_save(b,14,7,300116);assert(s&&s->explicit_enable==(normal_sound|auto_read));
 assert(l.record(b,auto_read,true,15,300117));b.modal=true;assert(!l.consume_save(b,16,auto_read,300118));b.modal=false;s=l.consume_save(b,17,auto_read,300119);assert(s&&s->explicit_enable==0);
 assert(l.record(b,auto_read,true,18,300120));s=l.consume_save(b,19,0,300121);assert(s&&s->explicit_enable==0);std::cout<<"OK:audio native per-control enable evidence, independent bits, scope/expiry/revoke/one-use\n";}
