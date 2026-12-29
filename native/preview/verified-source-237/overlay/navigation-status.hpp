#pragma once
#include <cstdint>
#include <WebView2.h>
namespace dotty_preview {
enum class NavigationFailure:uint8_t{none,policy,sign_in_scope,certificate,network,dns,timeout,redirect,canceled,authentication,proxy_auth,http_denied,http_rate,http_server,http_other,route_mismatch,unknown};
inline NavigationFailure navigation_failure(COREWEBVIEW2_WEB_ERROR_STATUS e,int http){
 if(http==401)return NavigationFailure::authentication;if(http==403)return NavigationFailure::http_denied;if(http==407)return NavigationFailure::proxy_auth;if(http==429)return NavigationFailure::http_rate;if(http>=500&&http<=599)return NavigationFailure::http_server;if(http>=400&&http<=499)return NavigationFailure::http_other;
 switch(e){case COREWEBVIEW2_WEB_ERROR_STATUS_CERTIFICATE_COMMON_NAME_IS_INCORRECT:case COREWEBVIEW2_WEB_ERROR_STATUS_CERTIFICATE_EXPIRED:case COREWEBVIEW2_WEB_ERROR_STATUS_CLIENT_CERTIFICATE_CONTAINS_ERRORS:case COREWEBVIEW2_WEB_ERROR_STATUS_CERTIFICATE_REVOKED:case COREWEBVIEW2_WEB_ERROR_STATUS_CERTIFICATE_IS_INVALID:return NavigationFailure::certificate;
 case COREWEBVIEW2_WEB_ERROR_STATUS_SERVER_UNREACHABLE:case COREWEBVIEW2_WEB_ERROR_STATUS_CONNECTION_ABORTED:case COREWEBVIEW2_WEB_ERROR_STATUS_CONNECTION_RESET:case COREWEBVIEW2_WEB_ERROR_STATUS_DISCONNECTED:case COREWEBVIEW2_WEB_ERROR_STATUS_CANNOT_CONNECT:return NavigationFailure::network;
 case COREWEBVIEW2_WEB_ERROR_STATUS_HOST_NAME_NOT_RESOLVED:return NavigationFailure::dns;
 case COREWEBVIEW2_WEB_ERROR_STATUS_TIMEOUT:return NavigationFailure::timeout;
 case COREWEBVIEW2_WEB_ERROR_STATUS_REDIRECT_FAILED:return NavigationFailure::redirect;
 case COREWEBVIEW2_WEB_ERROR_STATUS_OPERATION_CANCELED:return NavigationFailure::canceled;
 case COREWEBVIEW2_WEB_ERROR_STATUS_VALID_AUTHENTICATION_CREDENTIALS_REQUIRED:return NavigationFailure::authentication;
 case COREWEBVIEW2_WEB_ERROR_STATUS_VALID_PROXY_AUTHENTICATION_REQUIRED:return NavigationFailure::proxy_auth;
 default:return NavigationFailure::unknown;}
}
class NavigationTracker {
 uint64_t latest_=0;bool pending_=false,visible_auth_page_=false;NavigationFailure blocked_=NavigationFailure::none,failure_=NavigationFailure::none;uint32_t web_error_=0,http_=0;
public:
 bool begin(uint64_t id){if(!id||id<latest_)return false;if(id!=latest_){latest_=id;pending_=true;visible_auth_page_=false;blocked_=failure_=NavigationFailure::none;web_error_=http_=0;}return pending_&&blocked_==NavigationFailure::none;}
 void block(uint64_t id,NavigationFailure why){if(pending_&&id&&id==latest_&&(why==NavigationFailure::policy||why==NavigationFailure::sign_in_scope||why==NavigationFailure::route_mismatch)){blocked_=failure_=why;}}
 bool complete(uint64_t id,bool ok,COREWEBVIEW2_WEB_ERROR_STATUS e,int http){if(!pending_||!id||id!=latest_)return false;pending_=false;web_error_=uint32_t(e)<=18?uint32_t(e):0;http_=http>=100&&http<=599?uint32_t(http):0;
  if(blocked_!=NavigationFailure::none){failure_=blocked_;return true;}failure_=(ok&&!(http_>=400))?NavigationFailure::none:navigation_failure(e,int(http_));return true;}
 void missing_route(){if(failure_==NavigationFailure::none)failure_=NavigationFailure::route_mismatch;}
 void immediate_failure(){pending_=false;blocked_=NavigationFailure::none;failure_=NavigationFailure::unknown;web_error_=http_=0;}
 void reset(){latest_=0;pending_=false;visible_auth_page_=false;blocked_=failure_=NavigationFailure::none;web_error_=http_=0;}
 bool pending()const{return pending_;}
 void visible_auth_page(bool knownVisible){visible_auth_page_=knownVisible;}
 bool retryable()const{return failure()!=NavigationFailure::none;}
 NavigationFailure failure()const{return visible_auth_page_?NavigationFailure::sign_in_scope:failure_;}
 uint32_t web_error()const{return web_error_;}uint32_t http()const{return http_;}
};
}