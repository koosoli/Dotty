#pragma once
#include <utility>
// App-owned visible Connect setup only. No account discovery or automation of
// credentials; this recognizes an actual trusted navigation to a chosen Dot.
namespace dotty_preview {
class SetupSelectionLease {
 struct Candidate{uint64_t controller,setup,nav,deadline;SelectedRoute route;};std::optional<Candidate> pending_;
public:
 void clear(){pending_.reset();}
 bool consider(uint64_t controller,uint64_t setup,uint64_t nav,uint64_t deadline,uint64_t now,bool visibleSetup,bool userInitiated,bool redirected,bool noReview,std::wstring_view current,std::wstring_view incoming){
  if(!controller||!setup||!nav||!visibleSetup||!noReview||!deadline||now>=deadline){clear();return false;}
  // Preserve only an already user-selected exact candidate through redirects
  // in the same navigation transaction (such as sign-in then direct return).
  if(redirected){if(!pending_||pending_->controller!=controller||pending_->setup!=setup||pending_->nav!=nav||pending_->deadline!=deadline){clear();return false;}return true;}
  clear();if(!userInitiated||official_host(current)!=OfficialHost::chatgpt)return false;auto target=selected_route(incoming);if(!target)return false;
  pending_=Candidate{controller,setup,nav,deadline,std::move(*target)};return true;
 }
 std::optional<SelectedRoute> take(uint64_t controller,uint64_t setup,uint64_t nav,uint64_t deadline,uint64_t now,bool visibleSetup,bool noReview,std::wstring_view actual){
  auto p=std::exchange(pending_,std::nullopt);if(!p||p->controller!=controller||p->setup!=setup||p->nav!=nav||p->deadline!=deadline||now>=deadline||!visibleSetup||!noReview)return {};
  auto route=selected_route(actual);if(!route||route->id!=p->route.id)return {};return route;
 }
};
}