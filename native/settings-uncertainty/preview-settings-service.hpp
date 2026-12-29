#pragma once
#include "private-settings-static.hpp"
#include "preview-cosmetic.hpp"
#include "runtime-geometry-shortcuts.hpp"
namespace dotty_preview_storage {
using dotty_preview_settings::PrivateApi;
using dotty_preview_settings::Owned;
using dotty_preview_settings::RouteValidator;
using dotty_preview_settings::Listing;
using dotty_preview_settings::RecoveryStatus;
using dotty_preview_lifecycle::Lifecycle;
using dotty_preview_lifecycle::Transition;
using dotty_preview_lifecycle::Snapshot;
using dotty_preview_lifecycle::Text;
using dotty_export::Id;
using dotty_export::same;
using dotty_batch::units;
using dotty_batch::idbytes;
using dotty_preview::CosmeticSettings;
using dotty_preview::safe_preview_snapshot;
using dotty_preview::preview_cosmetics;
using dotty_preview::JsonObject;
namespace ds=dotty_settings;
using AppProbe=uint32_t(uint64_t,const uint16_t*,size_t,const uint8_t*,size_t,uint64_t*,uint32_t,uint32_t);
using AppValidate=uint32_t(uint64_t,const uint16_t*,size_t,const uint8_t*,size_t,uint64_t,const uint8_t*,size_t);
}
extern "C" {
dotty_preview_storage::AppProbe dotty_preview_app_root_probe;
dotty_preview_storage::AppValidate dotty_preview_app_root_validate;
}
namespace dotty_preview_storage {
class AppRoot {
 PrivateApi a_;Text anchor_path_,app_path_;Owned anchor_,app_;Id anchor_id_{},app_id_{};
 public:
 AppRoot(Text anchor_path,bool storage_activation):a_(dotty_static_settings::private_api()),anchor_path_(std::move(anchor_path)){
  if(!storage_activation)throw std::runtime_error("local storage not activated");
  auto h=a_.open(units(anchor_path_),anchor_path_.size());if(!h)throw std::runtime_error("trusted app ancestor refused");
  anchor_=Owned(a_,h);anchor_id_=anchor_.identity();
  uint64_t app=0;uint32_t status=dotty_preview_app_root_probe(anchor_.get(),units(anchor_path_),anchor_path_.size(),idbytes(anchor_id_),sizeof anchor_id_,&app,0,0);
  if(status==1)status=dotty_preview_app_root_probe(anchor_.get(),units(anchor_path_),anchor_path_.size(),idbytes(anchor_id_),sizeof anchor_id_,&app,1,1);
  if(status||!app)throw std::runtime_error("private app root refused");
  app_=Owned(a_,app);app_id_=app_.identity();app_path_=anchor_path_+L"\\DottyNativePreviewPreferences";
  if(!healthy())throw std::runtime_error("app root identity");
 }
 AppRoot(AppRoot const&)=delete;AppRoot& operator=(AppRoot const&)=delete;
 bool healthy()const{return dotty_preview_app_root_validate(anchor_.get(),units(anchor_path_),anchor_path_.size(),idbytes(anchor_id_),sizeof anchor_id_,app_.get(),idbytes(app_id_),sizeof app_id_)==0;}
 Text path()const{return app_path_;}Id identity()const{return app_id_;}
};
enum class StoreState{ready,empty_seed_failed,needs_recovery,blocked};
struct Outcome{Transition transition;StoreState storage;bool retained=false;};
class PreviewSettingsService {
 std::unique_ptr<AppRoot> root_;std::unique_ptr<Lifecycle> lifecycle_;uint64_t owner_;DWORD thread_;StoreState storage_=StoreState::blocked;
 bool closed_=false,approved_retention_=false,write_uncertain_=false;RouteValidator validate_route_;std::optional<Text> live_route_;
 bool owner(uint64_t o)const{return !closed_&&o==owner_&&thread_==GetCurrentThreadId();}
 bool healthy(uint64_t o)const{return owner(o)&&lifecycle_&&root_&&root_->healthy();}
 Outcome refused()const{Outcome r;r.storage=root_&&!root_->healthy()?StoreState::blocked:storage_;if(lifecycle_)r.transition.generation=lifecycle_->generation();return r;}
 Outcome finish(uint64_t o,uint64_t now,Transition t){
  Outcome r{t,storage_,false};
  if(!root_->healthy()){
   storage_=StoreState::blocked;r.storage=storage_;r.transition.uncertain=r.transition.persisted||r.transition.uncertain;
   write_uncertain_=write_uncertain_||r.transition.uncertain;
   r.transition.persisted=false;r.transition.persistence_failed=true;return r;
  }
  // Readable latest record is not proof of a known commit receipt or aligned
  // runtime state. No subsequent settings write, repair or prune until the
  // privileged owner explicitly closes/reopens and verifies actual effects.
  if(write_uncertain_||t.uncertain){
   write_uncertain_=true;storage_=StoreState::blocked;r.storage=storage_;
   r.transition.persisted=false;r.transition.persistence_failed=true;return r;
  }
  auto rs=lifecycle_->recovery_status(o);
  storage_=rs==RecoveryStatus::latest_ok?StoreState::ready:(rs==RecoveryStatus::empty?StoreState::empty_seed_failed:StoreState::needs_recovery);r.storage=storage_;
  // Explicit local retention preference only; immutable newest three retained.
  // Never delete a record selected by renderer or model. No implicit retries.
  if(t.persisted&&approved_retention_&&storage_==StoreState::ready){
   auto l=lifecycle_->generations(o);
   if(l&&l->generations.size()>3)r.retained=lifecycle_->prune_oldest(o,now,l->generations.front(),true);
  }
  return r;
 }
 public:
 // trusted_anchor resolved by privileged OS KnownFolder caller; never a
 // renderer supplied preference. Seed is built-in local display defaults,
 // NOT legacy profile or generated response. Only synthetic tests here.
 PreviewSettingsService(Text trusted_anchor,uint64_t owner,uint64_t now,RouteValidator route_validator,JsonObject trusted_seed,
                        bool storage_activation,bool approved_rolling_retention=false):owner_(owner),thread_(GetCurrentThreadId()),approved_retention_(approved_rolling_retention),validate_route_(route_validator){
  if(!owner_||!route_validator)throw std::runtime_error("owner");
  root_=std::make_unique<AppRoot>(std::move(trusted_anchor),storage_activation);
  auto store=std::make_unique<dotty_preview_settings::PreviewSettingsStore>(dotty_static_settings::private_api(),root_->path(),owner,true,route_validator);
  if(!same(store->parent_id(),root_->identity())||!root_->healthy())throw std::runtime_error("private root changed");
  auto recovered=store->recover_latest(owner);
  // Distinct storage-root service identity; actual output workspace must be
  // separately approved/picked via host workspace lifecycle, never this path.
  lifecycle_=std::make_unique<Lifecycle>(owner,now,0,root_->identity(),std::move(route_validator),dotty_static_settings::legacy_api(),std::vector<Text>{},std::move(store));
  if(recovered.status==RecoveryStatus::latest_ok){storage_=StoreState::ready;return;}
  if(recovered.status!=RecoveryStatus::empty||recovered.interrupted){storage_=StoreState::needs_recovery;return;}
  // Only 23 reviewed existing preview cosmetic fields from built-in seed.
  JsonObject filtered;for(auto kv:trusted_seed){if(dotty_preview::is_cosmetic(std::wstring(kv.Key())))filtered.Insert(kv.Key(),kv.Value());}
  CosmeticSettings initial(filtered);
  auto seeded=initial.snapshot();
  auto t=lifecycle_->form(owner,now,ds::utf8_strict(ds::json_bytes(safe_preview_snapshot(seeded))),true);
  auto root_healthy=root_->healthy();write_uncertain_=t.uncertain||(t.persisted&&!root_healthy);
  storage_=t.persisted?StoreState::ready:StoreState::empty_seed_failed;
  if(!root_healthy||write_uncertain_)storage_=StoreState::blocked;
 }
 PreviewSettingsService(PreviewSettingsService const&)=delete;PreviewSettingsService& operator=(PreviewSettingsService const&)=delete;
 uint64_t generation()const{return lifecycle_?lifecycle_->generation():0;}
 StoreState storage_state()const{return write_uncertain_||(root_&&!root_->healthy())?StoreState::blocked:storage_;}
 bool write_uncertain(uint64_t o)const{return owner(o)&&write_uncertain_;}
 JsonObject cosmetics(uint64_t o)const{
  if(!owner(o)||!lifecycle_)throw std::runtime_error("settings owner");
  return preview_cosmetics(safe_preview_snapshot(lifecycle_->snapshot(o)));
 }
 std::optional<Text> route_hint(uint64_t o)const{if(!healthy(o))return {};return lifecycle_->route_hint(o);}
 std::optional<Text> connected_route(uint64_t o)const{if(!owner(o)||!lifecycle_)return {};return live_route_;}
 Outcome apply_cosmetics(uint64_t o,uint64_t now,JsonObject const& request,JsonObject const& displayed,bool exact_native_approval){
  if(!healthy(o)||!exact_native_approval||storage_!=StoreState::ready)return refused();
  try{
   // Use exactly the existing preview validator and allowlist. Reject a stale
   // displayed model or mutation through noncosmetic keys.
   auto current=cosmetics(o);
   for(auto kv:current){if(!displayed.HasKey(kv.Key())||displayed.GetNamedValue(kv.Key()).Stringify()!=kv.Value().Stringify())return refused();}
    // Existing 23 cosmetic allowlist, strict changed native scalar validation.
   // Old unchanged read-only controls can remain displayed; they grant no authority.
   for(auto kv:request){auto k=std::wstring(kv.Key());if(dotty_preview::is_cosmetic(k)&&
      kv.Value().Stringify()!=current.GetNamedValue(kv.Key()).Stringify()&&
      !dotty_runtime_prefs::reviewable_scalar(k,kv.Value(),false))return refused();}
   CosmeticSettings trial(current);if(!trial.apply(request,displayed))return refused();
   return finish(o,now,lifecycle_->form(o,now,Text(trial.exposed().Stringify()),true));
  }catch(...){return refused();}
 }
 Outcome record_connection(uint64_t o,uint64_t now,Text route,bool explicit_connect,bool remember){
  if(!owner(o)||!lifecycle_||!explicit_connect||!validate_route_||!validate_route_(route))return refused();
  if(!healthy(o)||storage_!=StoreState::ready){
   // Official bridge has already connected; record only live metadata and
   // invalidate stale scope without touching blocked storage.
   auto t=lifecycle_->context_changed(o,now);if(t.changed)live_route_=std::move(route);
   t.persistence_failed=remember;return {t,storage_state(),false};
  }
  auto t=lifecycle_->record_explicit_connection(o,now,route,true,remember);
  if(t.changed)live_route_=std::move(route);
  return finish(o,now,t);
 }
 Outcome remember(uint64_t o,uint64_t now,bool checked,bool explicit_checkbox){
  if(!healthy(o)||!explicit_checkbox||storage_!=StoreState::ready||(checked&&!live_route_))return refused();
  if(checked&&lifecycle_->connected_route(o)!=live_route_){
   // Previously explicitly connected while storage was blocked. This fresh
   // native checkbox is explicit consent to remember that live route.
   return finish(o,now,lifecycle_->record_explicit_connection(o,now,*live_route_,true,true));
  }
  return finish(o,now,lifecycle_->remember_route(o,now,checked,true));
 }
 Outcome disconnect(uint64_t o,uint64_t now){
  if(!owner(o)||!lifecycle_)return refused();
  auto t=lifecycle_->record_disconnect(o,now);if(t.changed)live_route_.reset();
  if(!root_->healthy()){storage_=StoreState::blocked;return {t,storage_,false};}
  return finish(o,now,t);
 }
 Outcome context_changed(uint64_t o,uint64_t now){
  if(!owner(o)||!lifecycle_)return refused();
  auto t=lifecycle_->context_changed(o,now);
  if(!root_->healthy()){storage_=StoreState::blocked;return {t,storage_,false};}
  return finish(o,now,t);
 }
 std::optional<Listing> generations(uint64_t o)const{if(!healthy(o))return {};return lifecycle_->generations(o);}
 Outcome repair_older(uint64_t o,uint64_t now,uint64_t sequence,bool explicit_local_recovery){
  if(!healthy(o)||!explicit_local_recovery||storage_!=StoreState::needs_recovery)return refused();
  return finish(o,now,lifecycle_->repair_older(o,now,sequence,true));
 }
 // Scope-limited local retention policy; no deletion occurs when toggled.
 // Host may only invoke on exact native checkbox and display latest-three.
 bool set_rolling_retention(uint64_t o,bool enabled,bool exact_native_checkbox){
  if(!owner(o)||!exact_native_checkbox||write_uncertain_)return false;approved_retention_=enabled;return true;
 }
 bool rolling_retention(uint64_t o)const{return owner(o)&&approved_retention_;}
// Include runtime-geometry-shortcuts.hpp before PreviewSettingsService class.
// Add these privileged methods inside PreviewSettingsService. They use its
// already-owned single Lifecycle and app-root ACL health guard; no raw state
// pointer, no second settings store or model/renderer capability.
 struct RuntimeFormResult{dotty_runtime_prefs::FormOutcome effects;Outcome durable;};
 JsonObject runtime_view(uint64_t o,dotty_runtime_prefs::Capabilities const& caps)const{
  if(!owner(o)||!lifecycle_)throw std::runtime_error("runtime settings owner");
  JsonObject out;out.Insert(L"preferences",dotty_runtime_prefs::exposed(lifecycle_->snapshot(o)));
  out.Insert(L"capabilities",caps.describe());return out;
 }
 RuntimeFormResult apply_runtime_form(uint64_t o,uint64_t now,dotty_runtime_prefs::Capabilities const& caps,
      JsonObject const& request,JsonObject const& displayed,bool exact_native_approval,
      dotty_runtime_prefs::Effect const& apply,dotty_runtime_prefs::Effect const& rollback){
  if(!healthy(o)||storage_!=StoreState::ready)return {{},refused()};
  auto r=dotty_runtime_prefs::apply_form(*lifecycle_,o,now,caps,request,displayed,exact_native_approval,apply,rollback);
  auto durable=finish(o,now,r.storage);
  if(durable.transition.uncertain||!durable.transition.persisted&&r.storage.persisted)r.effect_diverged=true;
  return {r,durable};
 }
 std::optional<dotty_runtime_prefs::Geometry> restore_geometry(uint64_t o,dotty_runtime_prefs::Capabilities const& caps)const{
  if(!healthy(o)||storage_!=StoreState::ready)return {};
  return dotty_runtime_prefs::geometry_from(lifecycle_->snapshot(o),caps);
 }
 Outcome save_geometry(uint64_t o,uint64_t now,dotty_runtime_prefs::Capabilities const& caps,
      dotty_runtime_prefs::Geometry const& observed,bool exact_native_gesture,bool actual_effect_verified){
  if(!healthy(o)||storage_!=StoreState::ready)return refused();
  return finish(o,now,dotty_runtime_prefs::persist_geometry(*lifecycle_,o,now,caps,observed,exact_native_gesture,actual_effect_verified));
 }

 void close(uint64_t o,uint64_t now){if(owner(o)){lifecycle_->close(o,now);lifecycle_.reset();root_.reset();live_route_.reset();closed_=true;}}
};
}
