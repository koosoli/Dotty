#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
// Owner-thread latch only: an explicit native Connect authorizes remembering
// exactly one selected identifier, once a fresh actual status proves that
// same selected Dot. A loaded hint is never an authorization or navigation.
namespace dotty_preview {
struct RouteMemoryDecision { std::wstring route; bool remember; };
class RouteMemoryLatch {
 struct Pending { std::wstring id; bool remember; uint64_t deadline; };
 std::optional<Pending> pending_;
public:
 bool begin(std::wstring id,bool checked,bool explicit_connect,uint64_t now){
  pending_.reset();if(!explicit_connect||id.empty()||id.size()>512||now>UINT64_MAX-600000)return false;
  pending_=Pending{std::move(id),checked,now+600000};return true;
 }
 void cancel(){pending_.reset();}
 void checkbox(bool checked,bool exact_native_checkbox){if(pending_&&exact_native_checkbox)pending_->remember=checked;}
 bool pending()const{return bool(pending_);}
 std::optional<RouteMemoryDecision> verified(std::wstring_view id,std::wstring route,bool exact_current_route,bool fresh_verified_status,uint64_t now){
  if(!pending_)return{};if(now>=pending_->deadline||pending_->id!=id){pending_.reset();return{};}
  if(!exact_current_route||!fresh_verified_status||route.empty()||route.size()>550)return{};
  bool remember=pending_->remember;pending_.reset();return RouteMemoryDecision{std::move(route),remember};
 }
};
}