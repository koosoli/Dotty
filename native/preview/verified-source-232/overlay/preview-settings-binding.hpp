#pragma once
#include "preview-settings-service.hpp"
#include "route-memory.hpp"
namespace dotty_preview {
// Privileged local owner-thread wiring only. Never exposed as renderer IPC.
class SettingsBinding {
 using Store=dotty_preview_storage::PreviewSettingsService;
 std::unique_ptr<Store> store_;uint64_t owner_=0;RouteMemoryLatch latch_;bool warning_=false;
public:
 bool ready()const{return store_&&store_->storage_state()==dotty_preview_storage::StoreState::ready;}
 bool uncertain()const{return store_&&store_->write_uncertain(owner_);}
 bool warning()const{return warning_||uncertain();}
 std::optional<JsonObject> initialize(std::wstring anchor,uint64_t owner,uint64_t now,JsonObject seed){
  try{owner_=owner;store_=std::make_unique<Store>(std::move(anchor),owner_,now,[](std::wstring_view u){return bool(selected_route(u));},seed,true,false);if(ready())return store_->cosmetics(owner_);warning_=true;}catch(...){store_.reset();warning_=true;}return{};
 }
 std::optional<std::wstring> hint()const{return store_&&!uncertain()?store_->route_hint(owner_):std::nullopt;}
 bool save(JsonObject const& exact_cosmetics,uint64_t now,bool explicitRetention=true){
  if(!ready()){warning_=true;return false;}
  try{if(!store_->set_rolling_retention(owner_,explicitRetention,true))return false;auto old=store_->cosmetics(owner_);auto t=store_->apply_cosmetics(owner_,now,exact_cosmetics,old,true).transition;
   warning_=t.persistence_failed||t.uncertain||(!t.persisted&&store_->cosmetics(owner_).Stringify()!=exact_cosmetics.Stringify());return !warning_;
  }catch(...){warning_=true;return false;}
 }
 bool resize(double size,uint64_t now){
  if(!ready()){warning_=true;return false;}
  try{auto stored=store_->cosmetics(owner_);if(stored.GetNamedNumber(L"size")==size)return true;JsonObject request;request.Insert(L"size",winrt::Windows::Data::Json::JsonValue::CreateNumberValue(size));auto t=store_->apply_cosmetics(owner_,now,request,stored,true).transition;warning_=t.persistence_failed||t.uncertain||!t.persisted;return !warning_;}catch(...){warning_=true;return false;}
 }
 void begin(std::wstring id,bool remember,uint64_t now){disconnect(now);latch_.begin(std::move(id),remember,true,now);}
 void verified(std::wstring id,std::wstring route,bool exact,bool fresh,uint64_t now){
  auto parsed=selected_route(route);if(!parsed||parsed->id!=id){latch_.cancel();return;}auto d=latch_.verified(id,std::move(route),exact,fresh,now);if(!d)return;if(!store_){warning_=d->remember;return;}
  try{auto t=store_->record_connection(owner_,now,d->route,true,d->remember).transition;auto h=hint();warning_=t.persistence_failed||t.uncertain||(d->remember&&(!h||*h!=d->route));}catch(...){warning_=true;}
 }
 bool resume_verified(std::wstring route,uint64_t now){
  try{if(!ready()||uncertain()||hint()!=std::optional<std::wstring>(route))return false;auto t=store_->record_remembered_connection(owner_,now,route).transition;warning_=!t.changed||t.uncertain||t.persistence_failed;return !warning_&&!t.persisted&&hint()==std::optional<std::wstring>(route);}
  catch(...){warning_=true;return false;}
 }
 void checkbox(bool checked,bool exact_verified_live_route,uint64_t now){
  if(uncertain()){warning_=true;return;}
  latch_.checkbox(checked,true);if(!store_||checked&&(!exact_verified_live_route||!store_->connected_route(owner_)))return;
  try{auto t=store_->remember(owner_,now,checked,true).transition;auto h=hint();warning_=t.persistence_failed||t.uncertain||(checked&&!h)||(!checked&&h.has_value());}catch(...){warning_=true;}
 }
 void disconnect(uint64_t now){try{if(store_&&store_->connected_route(owner_))store_->disconnect(owner_,now);}catch(...){warning_=true;}}
 void cancel(uint64_t now){latch_.cancel();disconnect(now);}
 void close(uint64_t now){cancel(now);try{if(store_)store_->close(owner_,now);}catch(...){}store_.reset();}
};
}