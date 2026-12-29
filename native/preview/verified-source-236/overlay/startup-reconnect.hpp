#pragma once
// One read-only startup attempt, only for a separately opted-in, exact
// previously verified and durably remembered personal Dot route.
namespace dotty_preview {
enum class ResumeFailure{none,route_mismatch,sign_in_required,timeout,unavailable};
class StartupReconnect {
 std::optional<SelectedRoute> route_;uint64_t deadline_=0;bool attempted_=false;ResumeFailure failure_=ResumeFailure::none;
public:
 bool arm(std::optional<std::wstring> const& remembered,bool explicitStartupOptIn,uint64_t now){if(attempted_||!explicitStartupOptIn||!remembered||now>UINT64_MAX-90000)return false;auto r=selected_route(*remembered);if(!r)return false;attempted_=true;route_=std::move(r);deadline_=now+90000;return true;}
 bool active()const{return bool(route_);}
 bool cancel_for_manual(){if(!active())return false;fail(ResumeFailure::none);return true;}
 SelectedRoute const* route()const{return route_?&*route_:nullptr;}
 bool expired(uint64_t now)const{return active()&&now>=deadline_;}
 bool allows(std::wstring_view incoming)const{auto actual=selected_route(incoming);return active()&&actual&&actual->id==route_->id;}
 static ResumeFailure redirect(std::wstring_view incoming){auto h=official_host(incoming);if(h!=OfficialHost::none&&h!=OfficialHost::chatgpt)return ResumeFailure::sign_in_required;if(incoming==L"https://chatgpt.com/auth/login"||incoming.starts_with(L"https://chatgpt.com/auth/login?"))return ResumeFailure::sign_in_required;return ResumeFailure::route_mismatch;}
 std::optional<ResumeFailure> check_source(std::wstring_view actual,uint64_t now)const{if(!active())return{};if(expired(now))return ResumeFailure::timeout;if(!allows(actual))return redirect(actual);return{};}
 bool verify(std::wstring_view actual,std::wstring_view remembered,bool exactFreshConnected,uint64_t now){if(!active()||expired(now)||!exactFreshConnected||!allows(actual)||remembered!=route_->url)return false;route_.reset();deadline_=0;failure_=ResumeFailure::none;return true;}
 void fail(ResumeFailure f){route_.reset();deadline_=0;failure_=f;}
 void acknowledge_connected(){if(!active())failure_=ResumeFailure::none;}
 ResumeFailure failure()const{return failure_;}
};
}