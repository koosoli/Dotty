#define DOTTY_HEARTBEAT_FIXTURE
#include "heartbeat-status.hpp"
#include <cassert>
#include <iostream>
#include <string>
int wmain(){using namespace dotty_heartbeat;auto n=std::wstring(L"Local\\DottyHeartbeatFixture-")+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64());
 assert(!fixture_read(n.c_str())); Writer w;assert(w.fixture_start(n.c_str()));assert(!fixture_read(n.c_str()));Writer duplicate;assert(!duplicate.fixture_start(n.c_str()));
 Payload p;p.reason=4;p.observer=6;p.generation=3;p.sequence=17;p.unread=2;p.age=0;p.attempts=9;p.success=8;p.failed=1;p.accepted=3;p.rejected=2;p.flags=15;p.navigationReason=11;p.webError=14;p.httpStatus=403;p.resumeFailure=2;p.manualOutcome=3;p.manualGateFailure=1;assert(w.publish(p));auto v=fixture_read(n.c_str());assert(v&&v->reason==4&&v->observer==6&&v->generation==3&&v->sequence==17&&v->unread==2&&v->flags==15&&v->navigationReason==11&&v->httpStatus==403&&v->manualGateFailure==1&&v->pid==GetCurrentProcessId());auto publicValue=public_json(v);assert(publicValue.find("\"available\":true")!=std::string::npos&&publicValue.find("\"httpStatus\":403")!=std::string::npos&&publicValue.find("pid")==std::string::npos&&publicValue.find("creation")==std::string::npos&&publicValue.find("tick")==std::string::npos&&public_json(std::nullopt)=="{\"available\":false}\n");assert(safe(*v,v->tick+11999));assert(!safe(*v,v->tick+12000));assert(!safe(*v,v->tick-1));
 auto illegal=*v;illegal.flags=8;assert(!safe(illegal,illegal.tick));illegal=*v;illegal.reason=7;assert(!safe(illegal,illegal.tick));illegal=*v;illegal.success=99;assert(!safe(illegal,illegal.tick));assert(!w.publish(illegal));assert(fixture_read(n.c_str())->sequence==17);
 // Reader obtains no writable mapping handle under the exact DACL.
 auto forbidden=OpenFileMappingW(FILE_MAP_WRITE,FALSE,n.c_str());assert(!forbidden);auto h=OpenFileMappingW(FILE_MAP_READ,FALSE,n.c_str());assert(h);w.close();assert(!fixture_read(n.c_str()));CloseHandle(h);assert(!fixture_read(n.c_str()));
 auto wrong=n+L"-wrong";auto rogue=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,sizeof(Wire),wrong.c_str());assert(rogue);assert(!fixture_read(wrong.c_str()));CloseHandle(rogue);
 assert(!w.fixture_start(L"Local\\DottyHeartbeatNotFixture"));assert(!fixture_read(L"Local\\DottyHeartbeatNotFixture"));std::cout<<"PASS synthetic protected read-only section; duplicate writer, invalid enum/count, stale/future, closed mapping and wrong ACL denied; no app/profile access\n";
}