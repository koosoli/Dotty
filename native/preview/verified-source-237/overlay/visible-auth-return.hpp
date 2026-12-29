#pragma once
// Visible official setup only. Local, one-use fallback after a genuine
// known auth source was observed. Never decides whether sign-in succeeded.
namespace dotty_preview {
inline bool canonical_auth_return_surface(std::wstring_view url){
 return url==L"https://chatgpt.com/"||url==L"https://chatgpt.com/dots"||url==L"https://chatgpt.com/dots/";
}
struct VisibleAuthScope{uint64_t controller{},setup{},deadline{};bool visibleAuthorized{},noReviewOrMutation{};};
class VisibleAuthReturn{
 struct Attempt{uint64_t controller,setup,deadline;SelectedRoute selected;bool seenAuth{},queued{},consumed{};};
 std::optional<Attempt> attempt_;
 static bool valid(VisibleAuthScope s,uint64_t now){return s.controller&&s.setup&&s.deadline&&now<s.deadline&&s.visibleAuthorized&&s.noReviewOrMutation;}
 static bool same(Attempt const& a,VisibleAuthScope s,SelectedRoute const& r){return a.controller==s.controller&&a.setup==s.setup&&a.deadline==s.deadline&&a.selected.id==r.id&&a.selected.url==r.url;}
public:
 void clear(){attempt_.reset();}
 // Called only for a trusted exact current top-level completed source event.
 // An actual exact selected page needs no fallback. A different personal Dot
 // is never overridden. Unrelated paths do not grant any navigation.
 void observe(VisibleAuthScope s,std::optional<SelectedRoute> const& selected,std::wstring_view actual,uint64_t now){
  if(!valid(s,now)||!selected){if(attempt_){attempt_->queued=false;attempt_->consumed=true;}return;}auto exact=selected_route(selected->url);if(!exact||exact->id!=selected->id){if(attempt_){attempt_->queued=false;attempt_->consumed=true;}return;}
  if(attempt_&&!same(*attempt_,s,*selected)){attempt_->queued=false;attempt_->consumed=true;return;}
  if(known_signin_source(actual)){
   if(!attempt_)attempt_=Attempt{s.controller,s.setup,s.deadline,*selected,true,false,false};
   // A second auth prompt after the one retry is not another authorization.
   return;
  }
  if(!attempt_)return;auto& a=*attempt_;if(a.consumed)return;
  if(auto r=selected_route(actual)){a.queued=false;a.consumed=true;return;}
  if(a.seenAuth&&canonical_auth_return_surface(actual)){a.queued=true;return;}
  a.queued=false;a.consumed=true;
 }
 // Recheck exact current owner and current source when leaving navigation
 // callback; consume even if the source moved. No retry loop.
 std::optional<SelectedRoute> take(VisibleAuthScope s,std::optional<SelectedRoute> const& selected,std::wstring_view actual,uint64_t now){
  if(!attempt_||!attempt_->queued||attempt_->consumed)return{};auto& a=*attempt_;a.queued=false;a.consumed=true;
  if(!selected||!valid(s,now)||!same(a,s,*selected)||!canonical_auth_return_surface(actual))return{};return a.selected;
 }
 bool queued()const{return attempt_&&attempt_->queued&&!attempt_->consumed;}
};
}