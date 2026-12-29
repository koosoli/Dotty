#include "adapter.cpp"
#include "preview-policy.hpp"
#include "navigation-status.hpp"
#include "startup-reconnect.hpp"
#include "connection-guidance.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_preview;
int main(){const std::wstring dot=L"https://chatgpt.com/dots/0123456789abcdef~abcdef01234567";
 assert(!known_signin_source(dot));assert(!known_signin_source(L"https://chatgpt.com/dots"));assert(!known_signin_source(L"https://chatgpt.com/"));assert(!known_signin_source(L"https://chatgpt.com/auth/login.evil"));assert(!known_signin_source(L"https://chatgpt.com.evil.example/auth/login"));assert(!known_signin_source(L"https://auth.openai.com.evil.example/"));assert(known_signin_source(L"https://chatgpt.com/auth/login"));assert(known_signin_source(L"https://chatgpt.com/auth/login?synthetic=true"));assert(known_signin_source(L"https://auth.openai.com/synthetic"));assert(known_signin_source(L"https://accounts.google.com/synthetic"));
 for(auto u:{L"https://CHATGPT.COM:443/auth/login?synthetic=1",L"https://chatgpt.com/auth/login/",L"https://chatgpt.com/auth/login#synthetic"}){assert(known_signin_source(u));assert(!official_setup_navigation(u,false));assert(official_setup_navigation(u,true));assert(StartupReconnect::redirect(u)==ResumeFailure::sign_in_required);}
 assert(!known_signin_source(L"https://chatgpt.com/auth/login/other"));assert(!known_signin_source(L"https://chatgpt.com:444/auth/login"));assert(!known_signin_source(L"https://chatgpt.com@evil.example/auth/login"));
 assert(connect_label(false,false,false,false)==ConnectLabel::connect);assert(connect_label(true,false,false,false)==ConnectLabel::connect);assert(connect_label(true,true,false,false)==ConnectLabel::bind);assert(connect_label(true,true,true,true)==ConnectLabel::retry);assert(connect_label(false,false,true,true)==ConnectLabel::retry);
 NavigationTracker nav;ConnectionDiagnostic d;assert(nav.begin(1));assert(nav.complete(1,false,COREWEBVIEW2_WEB_ERROR_STATUS_HOST_NAME_NOT_RESOLVED,0));d.failed_resume(ResumeFailure::unavailable,nav);assert(d.navigation==NavigationFailure::dns&&d.resume==ResumeFailure::unavailable&&!d.signInRequired);nav.reset();assert(d.navigation==NavigationFailure::dns&&d.webError==13);d.verified();assert(d.navigation==NavigationFailure::none&&d.resume==ResumeFailure::none&&!d.signInRequired);
 assert(nav.begin(2));nav.block(2,NavigationFailure::sign_in_scope);assert(nav.complete(2,false,COREWEBVIEW2_WEB_ERROR_STATUS_OPERATION_CANCELED,0));d.failed_resume(ResumeFailure::sign_in_required,nav);assert(d.signInRequired&&d.navigation==NavigationFailure::sign_in_scope&&d.webError==14);nav.reset();assert(d.signInRequired);d.verified();assert(!d.signInRequired);
 d.failed_resume(ResumeFailure::timeout,nav);assert(d.navigation==NavigationFailure::timeout&&!d.signInRequired);d.failed_resume(ResumeFailure::route_mismatch,nav);assert(d.navigation==NavigationFailure::route_mismatch&&!d.signInRequired);d.verified();
 StartupReconnect x;assert(x.arm(dot,true,100));x.fail(ResumeFailure::sign_in_required);assert(x.failure()==ResumeFailure::sign_in_required&&!x.active());x.acknowledge_connected();assert(x.failure()==ResumeFailure::none&&!x.arm(dot,true,200));
 std::cout<<"PASS disconnected vs actual official sign-in request; bounded navigation reason retained across shutdown and cleared only fresh verified connection; startup lease remains one attempt. Synthetic only.\n";
}