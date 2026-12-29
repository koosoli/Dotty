#include "adapter.cpp"
#include "preview-policy.hpp"
#include "navigation-status.hpp"
#include "startup-reconnect.hpp"
#include "heartbeat-publication.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_preview;
int main(){using dotty_heartbeat::snapshot;dotty_receive::Diagnostics d;ConnectionDiagnostic n;
 auto project=[&](bool exact,bool verified,bool visibleAuth){return snapshot(d,n,dotty_manual_send::Outcome::none,dotty_manual::Failure{},exact,verified,9,3,2000,visibleAuth);};
 n.navigation=NavigationFailure::route_mismatch;n.http=200;n.signInRequired=true;
 auto p=project(false,false,true);assert(p.navigationReason==15&&p.httpStatus==200&&p.signInRequired==1&&p.knownAuthPage==1&&p.flags==0);
 p=project(false,false,false);assert(p.navigationReason==15&&p.signInRequired==0&&p.knownAuthPage==0); // stale auth-page bool ignored
 n.navigation=NavigationFailure::sign_in_scope;p=project(false,false,false);assert(p.signInRequired==1&&p.knownAuthPage==0);
 n.navigation=NavigationFailure::authentication;p=project(false,false,false);assert(p.signInRequired==1&&p.knownAuthPage==0);
 n.navigation=NavigationFailure::none;n.resume=ResumeFailure::sign_in_required;p=project(false,false,false);assert(p.signInRequired==1&&p.knownAuthPage==0);
 n.navigation=NavigationFailure::proxy_auth;n.resume=ResumeFailure::none;p=project(false,false,false);assert(p.signInRequired==0&&p.knownAuthPage==0);
 n.navigation=NavigationFailure::authentication;d.observed(2000,true,true,true,9,3);p=project(true,true,true);assert(p.flags==15&&p.sequence==9&&p.unread==3&&p.signInRequired==0&&p.knownAuthPage==0);
 p=project(false,true,true);assert(p.flags==0&&p.sequence==0&&p.unread==0&&p.signInRequired==1&&p.knownAuthPage==1);
 auto text=dotty_heartbeat::public_json(p);assert(text.find("\"knownAuthPage\":true")!=std::string::npos&&text.find("\"signInRequired\":true")!=std::string::npos&&text.find("https://")==std::string::npos&&text.find("token")==std::string::npos);
 std::cout<<"PASS v2 auth-page vs indicated-login vs route mismatch; trusted stale auth suppressed; no URL or text projection\n";
}
