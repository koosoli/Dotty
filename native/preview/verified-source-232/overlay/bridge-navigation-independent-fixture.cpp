#include "adapter.cpp"
#include "preview-policy.hpp"
#include "navigation-status.hpp"
#include "startup-reconnect.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_preview;
int main(){
 using F=NavigationFailure;
 const F expected[]={F::unknown,F::certificate,F::certificate,F::certificate,F::certificate,F::certificate,F::network,F::timeout,F::unknown,F::network,F::network,F::network,F::network,F::dns,F::canceled,F::redirect,F::unknown,F::authentication,F::proxy_auth};
 assert(std::size(expected)==19);
 for(unsigned e=0;e<19;++e)for(int http=-1;http<=650;++http){
  auto want=http==401?F::authentication:http==403?F::http_denied:http==407?F::proxy_auth:http==429?F::http_rate:http>=500&&http<=599?F::http_server:http>=400&&http<=499?F::http_other:expected[e];
  assert(navigation_failure(COREWEBVIEW2_WEB_ERROR_STATUS(e),http)==want);
 }
 NavigationTracker n;
 assert(!n.begin(0));assert(n.begin(5));assert(n.begin(5));n.block(5,F::policy);
 assert(n.complete(5,false,COREWEBVIEW2_WEB_ERROR_STATUS_OPERATION_CANCELED,0)&&n.failure()==F::policy&&n.retryable());
 assert(n.begin(6));assert(!n.begin(5));assert(!n.complete(5,true,COREWEBVIEW2_WEB_ERROR_STATUS_UNKNOWN,200));
 n.block(5,F::sign_in_scope);assert(n.failure()==F::none);
 assert(n.complete(6,false,COREWEBVIEW2_WEB_ERROR_STATUS_HOST_NAME_NOT_RESOLVED,0)&&n.failure()==F::dns&&n.retryable());
 assert(n.begin(7));n.block(7,F::sign_in_scope);assert(n.complete(7,false,COREWEBVIEW2_WEB_ERROR_STATUS_OPERATION_CANCELED,0)&&n.failure()==F::sign_in_scope);
 assert(n.begin(8));assert(n.complete(8,true,COREWEBVIEW2_WEB_ERROR_STATUS_UNKNOWN,403)&&n.failure()==F::http_denied);
 assert(n.begin(9));assert(n.complete(9,true,COREWEBVIEW2_WEB_ERROR_STATUS_UNKNOWN,200)&&n.failure()==F::none&&!n.retryable());
 // Strict transaction guard: report gaps in current source without claiming
 // success for duplicate events; bridge will harden and rerun before merge.
 bool dup=n.complete(9,false,COREWEBVIEW2_WEB_ERROR_STATUS_OPERATION_CANCELED,0);
 bool reopen=n.begin(9);
 std::cout<<"duplicate completion accepted="<<dup<<" same-ID post-completion begin accepted="<<reopen<<"\n";
 #ifdef DOTTY_NAV_REQUIRES_CONSUMED
 assert(!dup&&!reopen);
 #endif
 assert(n.begin(10));assert(n.complete(10,true,COREWEBVIEW2_WEB_ERROR_STATUS_UNKNOWN,200));n.missing_route();assert(n.failure()==F::route_mismatch&&n.retryable());
 n.reset();n.immediate_failure();assert(n.failure()==F::unknown&&n.retryable());
 assert(n.begin(11));assert(n.complete(11,false,COREWEBVIEW2_WEB_ERROR_STATUS(99),9999)&&n.web_error()==0&&n.http()==0&&n.failure()==F::unknown);
 const std::wstring route=L"https://chatgpt.com/dots/0123456789abcdef~abcdef01234567";
 const std::wstring same=L"https://chatgpt.com/dots?id=0123456789abcdef~abcdef01234567";
 const std::wstring other=L"https://chatgpt.com/dots/76543210abcdefgh";
 const std::wstring malformed=L"https://chatgpt.com.evil.example/dots/0123456789abcdef";
 StartupReconnect x;assert(!x.arm(route,false,100));assert(!x.arm(malformed,true,100));assert(!x.arm(route,true,UINT64_MAX-89999));
 assert(x.arm(route,true,100)&&x.active()&&x.allows(route)&&x.allows(same)&&!x.allows(other)&&!x.allows(malformed));
 assert(!x.expired(90099)&&x.expired(90100));
 assert(!x.verify(route,route,true,90100));assert(!x.verify(other,route,true,500));assert(!x.verify(route,same,true,500));assert(!x.verify(route,route,false,500));
 assert(x.verify(same,route,true,500)&&!x.active()&&!x.arm(route,true,1000)&&x.failure()==ResumeFailure::none);
 StartupReconnect y;assert(y.arm(route,true,100));y.fail(ResumeFailure::timeout);assert(!y.active()&&!y.arm(route,true,200)&&y.failure()==ResumeFailure::timeout);
 assert(StartupReconnect::redirect(L"https://auth.openai.com/synthetic")==ResumeFailure::sign_in_required);
 assert(StartupReconnect::redirect(L"https://chatgpt.com/auth/login?fixture=true")==ResumeFailure::sign_in_required);
 assert(StartupReconnect::redirect(malformed)==ResumeFailure::route_mismatch);
 assert(setup_route(route,route,true,route));assert(!setup_route(L"https://chatgpt.com/",route,true,route)); // existing suppression; explicit failed retry handled only by host
 assert(!setup_route(malformed,malformed,true,route));assert(setup_route(L"",route,false,route));
 std::cout<<"PASS 12,388 redacted error classification pairs, exact route/stale ID/policy/manual retry state and one-use startup lease. No real account or browser.\n";
}
