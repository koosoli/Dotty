#pragma once
// Local display/diagnostics only. Never a source of navigation or account
// authority; no URL is retained after known-host classification.
namespace dotty_preview {
inline bool known_signin_source(std::wstring_view url){auto h=official_host(url);if(h!=OfficialHost::none&&h!=OfficialHost::chatgpt)return true;return h==OfficialHost::chatgpt&&(url==L"https://chatgpt.com/auth/login"||url.starts_with(L"https://chatgpt.com/auth/login?"));}
struct ConnectionDiagnostic {
 NavigationFailure navigation=NavigationFailure::none;ResumeFailure resume=ResumeFailure::none;uint32_t webError=0,http=0;bool signInRequired=false;
 void observed(NavigationTracker const& n,bool knownAuthSource){navigation=n.failure();webError=n.web_error();http=n.http();signInRequired=knownAuthSource||navigation==NavigationFailure::sign_in_scope||navigation==NavigationFailure::authentication;}
 void failed_resume(ResumeFailure why,NavigationTracker const& n){observed(n,false);resume=why;if(navigation==NavigationFailure::none){switch(why){case ResumeFailure::sign_in_required:navigation=NavigationFailure::sign_in_scope;break;case ResumeFailure::route_mismatch:navigation=NavigationFailure::route_mismatch;break;case ResumeFailure::timeout:navigation=NavigationFailure::timeout;break;case ResumeFailure::unavailable:navigation=NavigationFailure::unknown;break;default:break;}}signInRequired=why==ResumeFailure::sign_in_required||signInRequired;}
 void verified(){*this={};}
};
enum class ConnectLabel:uint8_t{connect,bind,retry};
inline ConnectLabel connect_label(bool visibleOfficial,bool exactVisiblePersonalDot,bool previousSelected,bool retryableFailure){if(previousSelected&&retryableFailure)return ConnectLabel::retry;return visibleOfficial&&exactVisiblePersonalDot?ConnectLabel::bind:ConnectLabel::connect;}
}