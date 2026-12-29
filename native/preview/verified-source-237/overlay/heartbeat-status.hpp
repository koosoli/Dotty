#pragma once
#include "redacted-heartbeat.hpp"
#include <string>
namespace dotty_heartbeat {
// Fixed typed projection: internal PID/creation/monotonic write time never
// appear in the output, nor any URL, filename, message, row ID or token.
inline std::string public_json(std::optional<Payload> const& p){
 if(!p)return "{\"available\":false}\n";
 std::string out="{\"available\":true,\"schemaVersion\":2";auto n=[&](char const* k,uint32_t v){out+=",\"";out+=k;out+="\":";out+=std::to_string(v);};auto b=[&](char const* k,bool v){out+=",\"";out+=k;out+="\":";out+=v?"true":"false";};
 n("reason",p->reason);n("observer",p->observer);n("generation",p->generation);n("sequence",p->sequence);n("unread",p->unread);n("statusAgeMs",p->age);n("statusAttempts",p->attempts);n("statusSuccess",p->success);n("statusFailed",p->failed);n("observerAccepted",p->accepted);n("observerRejected",p->rejected);b("connected",p->flags&1);b("ready",p->flags&2);b("atLatestKnown",p->flags&4);b("atLatest",p->flags&8);n("navigationReason",p->navigationReason);n("webError",p->webError);n("httpStatus",p->httpStatus);n("resumeFailure",p->resumeFailure);n("manualOutcome",p->manualOutcome);n("manualGateFailure",p->manualGateFailure);b("signInRequired",p->signInRequired!=0);b("knownAuthPage",p->knownAuthPage!=0);n("blockedDestination",p->blockedDestination);n("blockedOrigin",p->blockedOrigin);n("blockedProvider",p->blockedProvider);n("authProvider",p->authProvider);out+="}\n";return out;
}
inline int run_status(){auto p=read();auto out=public_json(p);auto h=GetStdHandle(STD_OUTPUT_HANDLE);if(!h||h==INVALID_HANDLE_VALUE)return p?0:3;DWORD n=0;if(!WriteFile(h,out.data(),DWORD(out.size()),&n,nullptr)||n!=out.size())return 2;return p?0:3;}
}