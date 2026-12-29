#pragma once
#include "navigation-diagnostic.hpp"
// Local display/diagnostics only. Never a source of navigation or account
// authority; no URL is retained after known-host classification.
namespace dotty_preview {
inline bool known_signin_source(std::wstring_view url){auto h=official_host(url);if(h!=OfficialHost::none&&h!=OfficialHost::chatgpt)return true;return h==OfficialHost::chatgpt&&(url==L"https://chatgpt.com/auth/login"||url.starts_with(L"https://chatgpt.com/auth/login?"));}
inline bool official_setup_navigation(std::wstring_view url,bool actualVisibleScope){return allowed_official_navigation(url,actualVisibleScope)&&(actualVisibleScope||!known_signin_source(url));}
struct ConnectionDiagnostic {
 NavigationFailure navigation=NavigationFailure::none;ResumeFailure resume=ResumeFailure::none;uint32_t webError=0,http=0;bool signInRequired=false;
 dotty_nav_diagnostic::Destination blockedDestination=dotty_nav_diagnostic::Destination::none;
 dotty_nav_diagnostic::Origin blockedOrigin=dotty_nav_diagnostic::Origin::none;
 dotty_nav_diagnostic::Provider blockedProvider=dotty_nav_diagnostic::Provider::none;
 void record_blocked(dotty_nav_diagnostic::Destination d,dotty_nav_diagnostic::Origin o,dotty_nav_diagnostic::Provider phase){if(d==dotty_nav_diagnostic::Destination::none||o==dotty_nav_diagnostic::Origin::none)return;blockedDestination=d;blockedOrigin=o;blockedProvider=phase;}
 void clear_blocked(){blockedDestination=dotty_nav_diagnostic::Destination::none;blockedOrigin=dotty_nav_diagnostic::Origin::none;blockedProvider=dotty_nav_diagnostic::Provider::none;}
 void observed(NavigationTracker const& n,bool knownAuthSource){navigation=n.failure();webError=n.web_error();http=n.http();signInRequired=knownAuthSource||navigation==NavigationFailure::sign_in_scope||navigation==NavigationFailure::authentication;}
 void failed_resume(ResumeFailure why,NavigationTracker const& n){observed(n,false);resume=why;if(navigation==NavigationFailure::none){switch(why){case ResumeFailure::sign_in_required:navigation=NavigationFailure::sign_in_scope;break;case ResumeFailure::route_mismatch:navigation=NavigationFailure::route_mismatch;break;case ResumeFailure::timeout:navigation=NavigationFailure::timeout;break;case ResumeFailure::unavailable:navigation=NavigationFailure::unknown;break;default:break;}}signInRequired=why==ResumeFailure::sign_in_required||signInRequired;}
 void verified(){*this={};}
};
enum class ConnectLabel:uint8_t{connect,bind,retry};
inline ConnectLabel connect_label(bool visibleOfficial,bool exactVisiblePersonalDot,bool previousSelected,bool retryableFailure){if(previousSelected&&retryableFailure)return ConnectLabel::retry;return visibleOfficial&&exactVisiblePersonalDot?ConnectLabel::bind:ConnectLabel::connect;}
}