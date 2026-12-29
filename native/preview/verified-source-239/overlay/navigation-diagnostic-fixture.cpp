#include "adapter.cpp"
#include "preview-policy.hpp"
#include "navigation-status.hpp"
#include "startup-reconnect.hpp"
#include "heartbeat-publication.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_nav_diagnostic;
using namespace dotty_preview;
int main(){
 assert(blocked(L"")==Destination::uri_missing);assert(blocked(std::wstring(8193,L'a'))==Destination::length);
 assert(blocked(L"http://accounts.youtube.com/accounts/CheckConnection")==Destination::scheme);
 assert(blocked(L"https://accounts.youtube.com.evil.example/accounts/CheckConnection")==Destination::unknown_host);
 assert(blocked(L"https://accounts.youtube.com@evil.example/accounts/CheckConnection")==Destination::authority);
 assert(blocked(L"https://accounts.youtube.com:444/accounts/CheckConnection")==Destination::authority);
 assert(blocked(L"https://accounts.youtube.com./accounts/CheckConnection")==Destination::authority);
 assert(blocked(L"https://accounts.youtube.com/accounts/CheckConnection?synthetic=1")==Destination::google_aux_check);
 assert(blocked(L"https://ACCOUNTS.YOUTUBE.COM:443/accounts/CheckConnection#synthetic")==Destination::google_aux_check);
 assert(blocked(L"https://accounts.youtube.com/accounts/CheckConnection/more")==Destination::google_aux_other);
 assert(blocked(L"https://accounts.youtube.com/other")==Destination::google_aux_other);
 assert(blocked(L"https://accounts.youtube.com/accounts/CheckConnection\\bad")==Destination::invalid_chars);
 assert(blocked(L"https://accounts.google.com/v3/signin/identifier")==Destination::known_official_scope);
 assert(!allowed_official_navigation(L"https://accounts.youtube.com/accounts/CheckConnection?synthetic=1",true));assert(!official_setup_navigation(L"https://chatgpt.com/auth/login?next=synthetic",false));assert(official_setup_navigation(L"https://chatgpt.com/auth/login?next=synthetic",true));assert(official_setup_navigation(L"https://chatgpt.com/dots/0123456789abcdef~abcdef01234567",false));assert(!official_setup_navigation(L"https://accounts.google.com/v3/signin/identifier",false));assert(!official_setup_navigation(L"https://accounts.google.com/v3/signin/identifier",true));
 assert(provider(L"https://accounts.google.com/v3/signin/identifier?synthetic=1")==Provider::google);
 assert(provider(L"https://accounts.google.com.evil.example/")==Provider::none);
 assert(provider(L"https://chatgpt.com/auth/login?next=synthetic")==Provider::chatgpt);
 assert(provider(L"https://CHATGPT.COM:443/auth/login/?next=synthetic")==Provider::chatgpt);
 assert(provider(L"https://chatgpt.com/auth/login.evil")==Provider::none);
 assert(provider(L"https://chatgpt.com/dots")==Provider::none);
 assert(provider(L"https://auth.openai.com/synthetic")==Provider::openai);
 ConnectionDiagnostic d;d.navigation=NavigationFailure::policy;d.webError=14;d.record_blocked(Destination::google_aux_check,Origin::main,Provider::google);dotty_receive::Diagnostics recv;
 auto v=dotty_heartbeat::snapshot(recv,d,dotty_manual_send::Outcome::none,dotty_manual::Failure::none,false,false,0,0,100,true,Provider::google);
 assert(v.navigationReason==1&&v.webError==14&&v.blockedDestination==6&&v.blockedOrigin==1&&v.blockedProvider==3&&v.authProvider==3&&v.knownAuthPage==1);v.pid=1;v.creation=2;v.tick=100;assert(dotty_heartbeat::safe(v,100));auto txt=dotty_heartbeat::public_json(v);assert(txt.find("accounts")==std::string::npos&&txt.find("https")==std::string::npos&&txt.find("synthetic")==std::string::npos);
 auto bad=v;bad.blockedDestination=99;assert(!dotty_heartbeat::safe(bad,100));bad=v;bad.blockedOrigin=0;assert(!dotty_heartbeat::safe(bad,100));bad=v;bad.authProvider=99;assert(!dotty_heartbeat::safe(bad,100));bad=v;bad.knownAuthPage=0;assert(!dotty_heartbeat::safe(bad,100));
 d.verified();auto cleared=dotty_heartbeat::snapshot(recv,d,dotty_manual_send::Outcome::none,dotty_manual::Failure::none,false,false,0,0,100,false);assert(!cleared.blockedDestination&&!cleared.blockedOrigin&&!cleared.blockedProvider&&!cleared.authProvider);
 std::cout<<"PASS bounded top-level URI/authority/Google auxiliary diagnostic, no allowlist expansion, exact visible provider, strict v2 enum/redaction and clear. No account or network.\n";
}