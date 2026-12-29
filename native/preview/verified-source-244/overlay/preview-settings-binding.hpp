#pragma once
#include "preview-settings-service.hpp"
#include "appearance-capacity.hpp"
#include "route-memory.hpp"
#include "route-feedback.hpp"
#include "timing-pointer-transaction.hpp"
namespace dotty_preview {
// Privileged local owner-thread wiring only. Never exposed as renderer IPC.
class SettingsBinding {
 using Store=dotty_preview_storage::PreviewSettingsService;
 std::unique_ptr<Store> store_;uint64_t owner_=0;RouteMemoryLatch latch_;bool warning_=false,verified_chord_opted_in_=false;dotty_route_feedback::Feedback route_feedback_;
public:
 bool ready()const{return store_&&store_->storage_state()==dotty_preview_storage::StoreState::ready;}
 bool uncertain()const{return store_&&store_->write_uncertain(owner_);}
 bool warning()const{return warning_||uncertain();}
 // Only the current ready, known persisted native settings snapshot counts.
 // A seed, local session-only appearance or uncertain write cannot activate it.
 bool chat_shortcut_cached()const{return verified_chord_opted_in_&&ready()&&!uncertain();}
 bool chat_shortcut_opted_in(){verified_chord_opted_in_=false;if(!ready()||uncertain())return false;try{verified_chord_opted_in_=store_->cosmetics(owner_).GetNamedString(L"shortcutChat",L"")==L"Control+Alt+Shift";return chat_shortcut_cached();}catch(...){return false;}}
 dotty_route_feedback::State route_feedback_state()const{return route_feedback_.state();}
 std::wstring_view route_feedback_text(bool de)const{return route_feedback_.text(de);}
 bool route_feedback_attention()const{return route_feedback_.needs_attention();}
 dotty_appearance_capacity::Status appearance_capacity()const{return dotty_appearance_capacity::inspect(store_.get(),owner_);}
 std::optional<JsonObject> initialize(std::wstring anchor,uint64_t owner,uint64_t now,JsonObject seed){
  try{seed.Insert(L"shortcutChat",winrt::Windows::Data::Json::JsonValue::CreateStringValue(L""));owner_=owner;store_=std::make_unique<Store>(std::move(anchor),owner_,now,[](std::wstring_view u){return bool(selected_route(u));},seed,true,false);if(ready()){route_feedback_.loaded(true,hint().has_value());auto current=store_->cosmetics(owner_);verified_chord_opted_in_=current.GetNamedString(L"shortcutChat",L"")==L"Control+Alt+Shift"&&!uncertain();return current;}warning_=true;}catch(...){store_.reset();warning_=true;}return{};
 }
 std::optional<std::wstring> hint()const{return ready()&&!uncertain()?store_->route_hint(owner_):std::nullopt;}
 bool save(JsonObject const& exact_cosmetics,uint64_t now,bool explicitRetention=true){
  verified_chord_opted_in_=false;if(!ready()){warning_=true;return false;}
  try{auto old=store_->cosmetics(owner_);
   // Exact existing verified immutable state: no new revision or prune.
   if(old.Stringify()==exact_cosmetics.Stringify()){warning_=!ready()||uncertain();if(!warning_)verified_chord_opted_in_=old.GetNamedString(L"shortcutChat",L"")==L"Control+Alt+Shift";return !warning_;}
   // False means no new retention authorization, not implicit policy change.
   if(explicitRetention&&!store_->set_rolling_retention(owner_,true,true)){warning_=true;return false;}
   auto t=store_->apply_cosmetics(owner_,now,exact_cosmetics,old,true).transition;
   warning_=t.persistence_failed||t.uncertain||!t.persisted;if(!warning_)chat_shortcut_opted_in();return !warning_;
  }catch(...){warning_=true;return false;}
 }
 using AppearanceDigest=dotty_timing_pointer::Digest;
 using StorageReceipt=Store::StorageReceipt;
 using FrozenAppearance=Store::DurableAppearance;
 // Canonical 24-field projection fixed insertion order and exact values.
 static AppearanceDigest appearance_digest(JsonObject const& exact){
  if(exact.Size()!=cosmetic_fields.size())throw std::runtime_error("appearance digest schema");
  JsonObject canonical;for(auto k:cosmetic_fields){auto key=winrt::hstring(k);if(!exact.HasKey(key))throw std::runtime_error("appearance digest field");canonical.Insert(key,exact.GetNamedValue(key));}
  auto bytes=winrt::to_string(canonical.Stringify());auto h=dotty_export::sha({reinterpret_cast<uint8_t const*>(bytes.data()),bytes.size()});AppearanceDigest out{};static_assert(sizeof h==sizeof out);std::memcpy(out.data(),&h,sizeof h);return out;
 }
 std::optional<FrozenAppearance> freeze_appearance()const{
  if(!ready()||uncertain())return{};return store_->durable_appearance(owner_);
 }
 bool preflight_storage_only(FrozenAppearance const& frozen,dotty_timing_pointer::AppearancePlan const& plan)const{
  try{auto current=freeze_appearance();auto cap=appearance_capacity();return plan.valid()&&plan.changed()&&!plan.pendingResize&&current&&current->sequence==frozen.sequence&&current->generation==frozen.generation&&cap.kind==dotty_appearance_capacity::Kind::ready&&appearance_digest(current->cosmetics)==plan.durable&&appearance_digest(frozen.cosmetics)==plan.durable;}catch(...){return false;}
 }
 std::pair<dotty_timing_pointer::AppearanceReceipt,StorageReceipt> commit_storage_only(FrozenAppearance const& frozen,dotty_timing_pointer::AppearancePlan const& plan,JsonObject const& exact_next,uint64_t now,bool exact_native_pointer){
  using namespace dotty_timing_pointer;
  try{if(!exact_native_pointer||!preflight_storage_only(frozen,plan)||appearance_digest(exact_next)!=plan.next)return{};
   auto r=store_->storage_only_appearance(owner_,now,frozen,exact_next,true);
   if(r.uncertain){verified_chord_opted_in_=false;warning_=true;return{AppearanceReceipt{Domain::uncertain,{},false},std::move(r)};}
   if(!r.committed)return{AppearanceReceipt{},std::move(r)};
   // Do not touch shortcut cache or effects until the single publication.
   auto d=appearance_digest(r.actual);if(d!=plan.next){verified_chord_opted_in_=false;warning_=true;return{AppearanceReceipt{Domain::uncertain,{},false},std::move(r)};}
   return{AppearanceReceipt{Domain::committed,d,true},std::move(r)};
  }catch(...){verified_chord_opted_in_=false;warning_=true;return{AppearanceReceipt{Domain::uncertain,{},false},StorageReceipt{}};}
 }
 bool publish_storage_only_cache(StorageReceipt const& r){
  try{auto actual=freeze_appearance();if(!r.committed||r.uncertain||!actual||actual->sequence!=r.sequence||actual->generation!=r.generation||appearance_digest(actual->cosmetics)!=appearance_digest(r.actual)){verified_chord_opted_in_=false;warning_=true;return false;}
   verified_chord_opted_in_=actual->cosmetics.GetNamedString(L"shortcutChat",L"")==L"Control+Alt+Shift";warning_=false;return true;
  }catch(...){verified_chord_opted_in_=false;warning_=true;return false;}
 }
 void invalidate_storage_only_cache(){verified_chord_opted_in_=false;warning_=true;}
 bool resize(double size,uint64_t now){
  if(!ready()){warning_=true;return false;}
  try{auto stored=store_->cosmetics(owner_);if(stored.GetNamedNumber(L"size")==size)return true;JsonObject request;request.Insert(L"size",winrt::Windows::Data::Json::JsonValue::CreateNumberValue(size));auto t=store_->apply_cosmetics(owner_,now,request,stored,true).transition;warning_=t.persistence_failed||t.uncertain||!t.persisted;return !warning_;}catch(...){warning_=true;return false;}
 }
 void begin(std::wstring id,bool remember,uint64_t now){disconnect(now);route_feedback_.pending(remember);latch_.begin(std::move(id),remember,true,now);}
 void verified(std::wstring id,std::wstring route,bool exact,bool fresh,uint64_t now){
  auto parsed=selected_route(route);if(!parsed||parsed->id!=id){latch_.cancel();return;}auto d=latch_.verified(id,std::move(route),exact,fresh,now);if(!d)return;if(!store_){warning_=true;route_feedback_.settled(d->remember,false);return;}
  try{auto t=store_->record_connection(owner_,now,d->route,true,d->remember).transition;auto h=hint();warning_=!ready()||t.persistence_failed||t.uncertain||(d->remember?(!h||*h!=d->route):h.has_value());route_feedback_.settled(d->remember,!warning_);}catch(...){warning_=true;route_feedback_.settled(d->remember,false);}
 }
 bool resume_verified(std::wstring route,uint64_t now){
  try{if(!ready()||uncertain()||hint()!=std::optional<std::wstring>(route))return false;auto t=store_->record_remembered_connection(owner_,now,route).transition;warning_=!t.changed||t.uncertain||t.persistence_failed;return !warning_&&!t.persisted&&hint()==std::optional<std::wstring>(route);}
  catch(...){warning_=true;return false;}
 }
 void checkbox(bool checked,bool exact_verified_live_route,uint64_t now){
  // Pending explicit selection follows the user's current checkbox state
  // immediately even if the private store is unavailable. This is not a
  // durable automatic-reconnect grant or a claim that off was saved.
  latch_.checkbox(checked,true);route_feedback_.pending(checked);
  if(!ready()||uncertain()){warning_=true;route_feedback_.settled(checked,false);return;}
  try{auto prior=hint();auto live=store_->connected_route(owner_);
   if(checked&&(!exact_verified_live_route||!live)){route_feedback_.awaiting_selection();return;} // pending Bind only
   if((!checked&&!prior)||(checked&&prior==live)){warning_=false;route_feedback_.settled(checked,true);return;}
   auto t=store_->remember(owner_,now,checked,true).transition;auto h=hint();warning_=!ready()||t.persistence_failed||t.uncertain||(checked?h!=live:h.has_value());route_feedback_.settled(checked,!warning_);
  }catch(...){warning_=true;route_feedback_.settled(checked,false);}
 }
 void disconnect(uint64_t now){try{if(store_&&store_->connected_route(owner_))store_->disconnect(owner_,now);}catch(...){warning_=true;}}
 void cancel(uint64_t now){latch_.cancel();disconnect(now);using dotty_route_feedback::State;auto q=route_feedback_.state();if(q==State::checking_on||q==State::checking_off||q==State::awaiting_selection)route_feedback_.loaded(ready()&&!uncertain(),hint().has_value());}
 void close(uint64_t now){verified_chord_opted_in_=false;cancel(now);try{if(store_)store_->close(owner_,now);}catch(...){}store_.reset();}
};
}