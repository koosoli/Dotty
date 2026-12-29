#include "adapter.cpp"
#include "preview-policy.hpp"
#include "navigation-status.hpp"
#include "startup-reconnect.hpp"
#include "connection-guidance.hpp"
#include "visible-auth-return.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_preview;
int main(){
 auto selected=selected_route(L"https://chatgpt.com/dots/0123456789abcdef~abcdef01234567");
 auto other=selected_route(L"https://chatgpt.com/dots/0123456789abcdef~abcdef76543210");assert(selected&&other);
 VisibleAuthScope s{1,2,900,true,true};constexpr uint64_t now=100;constexpr auto auth=L"https://chatgpt.com/auth/login?next=synthetic";
 auto rearm=[&](VisibleAuthReturn& g){g.observe(s,selected,auth,now);g.observe(s,selected,L"https://chatgpt.com/dots",now+1);};
 VisibleAuthReturn g;g.observe(s,selected,L"https://chatgpt.com/dots",now);assert(!g.queued());rearm(g);assert(g.queued());auto next=g.take(s,selected,L"https://chatgpt.com/dots",now+2);assert(next&&next->url==selected->url&&!g.queued());rearm(g);assert(!g.queued()&&!g.take(s,selected,L"https://chatgpt.com/dots",now+2));
 g.clear();g.observe(s,selected,auth,now);g.observe(s,selected,selected->url,now+1);assert(!g.queued());rearm(g);assert(!g.queued());
 g.clear();g.observe(s,selected,auth,now);g.observe(s,other,other->url,now+1);assert(!g.queued());rearm(g);assert(!g.queued());
 g.clear();rearm(g);assert(!g.take(s,selected,L"https://chatgpt.com/dots?unknown=1",now+2));rearm(g);assert(!g.queued());
 g.clear();rearm(g);auto bad=s;bad.visibleAuthorized=false;assert(!g.take(bad,selected,L"https://chatgpt.com/dots",now+2));rearm(g);assert(!g.queued());
 g.clear();rearm(g);assert(!g.take(s,selected,L"https://chatgpt.com/dots",900));rearm(g);assert(!g.queued());
 g.clear();rearm(g);bad=s;bad.controller++;assert(!g.take(bad,selected,L"https://chatgpt.com/dots",now+2));rearm(g);assert(!g.queued());
 g.clear();g.observe(s,std::nullopt,auth,now);g.observe(s,selected,L"https://chatgpt.com/dots",now+1);assert(!g.queued());
 for(auto url:{L"https://chatgpt.com.evil.example/auth/login",L"https://chatgpt.com/auth/login.evil",L"https://unknown.example/"}){g.clear();g.observe(s,selected,url,now);g.observe(s,selected,L"https://chatgpt.com/dots",now+1);assert(!g.queued());}
 g.clear();g.observe(s,selected,auth,now);bad=s;bad.noReviewOrMutation=false;g.observe(bad,selected,L"https://chatgpt.com/dots",now+1);rearm(g);assert(!g.queued());
 g.clear();g.observe(s,selected,auth,now);g.observe(s,selected,L"https://chatgpt.com/",now+1);assert(g.take(s,selected,L"https://chatgpt.com/",now+2));
 NavigationTracker n;assert(n.begin(1)&&n.complete(1,true,COREWEBVIEW2_WEB_ERROR_STATUS_UNKNOWN,200));n.visible_auth_page(true);ConnectionDiagnostic d;d.observed(n,true);assert(d.navigation==NavigationFailure::sign_in_scope&&d.signInRequired&&d.http==200);n.visible_auth_page(false);d.observed(n,false);assert(!d.signInRequired&&d.navigation==NavigationFailure::none);
 assert(n.begin(2)&&n.complete(2,false,COREWEBVIEW2_WEB_ERROR_STATUS_HOST_NAME_NOT_RESOLVED,0));n.visible_auth_page(true);n.visible_auth_page(false);assert(n.failure()==NavigationFailure::dns);
 std::cout<<"PASS explicit visible same-profile auth source -> exact known Dot one-use fallback; direct exact return/no navigation, arbitrary/other route, no scope/expired/review/replay refused; known auth guidance only, no actual account.\n";
}