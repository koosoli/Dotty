#define DOTTY_LAYOUT_DIAG_FIXTURE 1
#include "local-layout-diagnostic.hpp"
#include "local-panel-selftest-policy.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_layout_diag;
int main(){
 Payload p;p.surface=3;p.panel=0;p.flags=localReady|localClaim|assetsReady;p.windows[0]={exists|visible|hasBounds,-1920,30,194,261,144};
 p.pid=1;p.creation=2;p.tick=100;assert(safe(p,100));assert(!safe(p,12100));
 auto json=public_json(p);assert(json.find("\"surface\":\"local\"")!=std::string::npos&&json.find("\"visible\":true")!=std::string::npos&&json.find("\"x\":-1920")!=std::string::npos);
 for(auto key:{"pid","creation","tick","hwnd","title","URL","replyText","account"})assert(json.find(key)==std::string::npos);
 auto bad=p;bad.windows[0].flags=visible;assert(!safe(bad,100));bad=p;bad.windows[0].w=0;assert(!safe(bad,100));bad=p;bad.windows[0].dpi=0;assert(!safe(bad,100));bad=p;bad.flags=1024;assert(!safe(bad,100));
 assert(own_window(nullptr).flags==0);
 auto name=std::wstring(L"Local\\DottyLayoutFixture-")+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64());
 Writer w;assert(w.fixture_start(name.c_str())&&w.publish(p));auto r=fixture_read(name.c_str());assert(r&&r->windows[0].x==-1920&&r->windows[0].w==194&&r->panel==0);
 auto write=OpenFileMappingW(FILE_MAP_WRITE,FALSE,name.c_str());assert(!write);w.close();assert(!fixture_read(name.c_str()));
 using namespace dotty_local_selftest;
 Facts f;f.owner=1;f.localSession=2;f.layout=3;f.panel=Panel::none;f.exactOwner=f.readyExistingLocal=f.visibleOwnedWindow=f.settled=f.foregroundUnchanged=true;
 Gate g;assert(!g.arm(false,9,100,f));assert(g.arm(true,9,100,f));assert(g.begin(8,10,101,f)==Action::none);assert(g.begin(9,10,101,f)==Action::openExistingSettingsNoActivate);
 f.panel=Panel::settings;f.operation=10;f.layout=4;assert(g.opened(102,f)==Action::closeSameSettingsNoActivate);assert(!g.closed(103,f));assert(g.claim_close(103,f));assert(!g.claim_close(103,f));f.panel=Panel::none;f.layout=5;assert(g.closed(104,f));assert(g.stage()==Stage::completed&&!g.arm(true,9,105,f));
 Gate denied;assert(denied.arm(true,11,100,f));auto dirty=f;dirty.localDraft=true;assert(denied.begin(11,12,101,dirty)==Action::none&&denied.stage()==Stage::aborted);
 Gate stale;assert(stale.arm(true,13,100,f));assert(stale.begin(13,14,101,f)==Action::openExistingSettingsNoActivate);auto moved=f;moved.panel=Panel::settings;moved.operation=14;moved.localSession++;assert(stale.opened(102,moved)==Action::none&&stale.stage()==Stage::aborted);
 Gate interrupted;assert(interrupted.arm(true,15,100,f));assert(interrupted.begin(15,16,101,f)==Action::openExistingSettingsNoActivate);auto opened=f;opened.panel=Panel::settings;opened.operation=16;opened.layout++;assert(interrupted.opened(102,opened)==Action::closeSameSettingsNoActivate);opened.userIntervened=true;assert(!interrupted.claim_close(103,opened));
 std::cout<<"PASS redacted own-layout synthetic mapping ACL/bounds, fixed one-use owner local-panel self-test gate; no actual window/account/hook\n";
}
