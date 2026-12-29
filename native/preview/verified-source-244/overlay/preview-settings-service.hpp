#pragma once
#include "private-settings-static.hpp"
#include "preview-cosmetic.hpp"
#include "settings-reviewed-scalar.hpp"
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
 Outcome finish(uint64_t o,uint64_t now,Transition t,bool allow_retention=true){
  try{Outcome r{t,storage_,false};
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
  if(allow_retention&&t.persisted&&approved_retention_&&storage_==StoreState::ready){
   auto l=lifecycle_->generations(o);
   if(l&&l->generations.size()>3)r.retained=lifecycle_->prune_oldest(o,now,l->generations.front(),true);
  }
  return r;
  }catch(...){if(t.persisted||t.uncertain){write_uncertain_=true;storage_=StoreState::blocked;t.persisted=false;t.uncertain=true;t.persistence_failed=true;return {t,storage_,false};}return refused();}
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
 Outcome apply_cosmetics(uint64_t o,uint64_t now,JsonObject const& request,JsonObject const& displayed,bool exact_native_approval,bool allow_retention=true){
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
      !dotty_reviewed_settings::reviewable_scalar(k,kv.Value(),false))return refused();}
   CosmeticSettings trial(current);if(!trial.apply(request,displayed))return refused();
   return finish(o,now,lifecycle_->form(o,now,Text(trial.exposed().Stringify()),true),allow_retention);
  }catch(...){return refused();}
 }
 struct DurableAppearance{uint64_t generation=0,sequence=0;JsonObject cosmetics;};
 // Only owner-bound trusted host; not a new local IPC action.
 std::optional<DurableAppearance> durable_appearance(uint64_t o)const{
  if(!healthy(o)||write_uncertain_||storage_!=StoreState::ready)return{};
  try{auto r=lifecycle_->durable_readback(o);if(!r)return{};
   return DurableAppearance{lifecycle_->generation(),r->sequence,preview_cosmetics(safe_preview_snapshot(r->record->prefs))};
  }catch(...){return{};}
 }
 struct StorageReceipt{bool committed=false,uncertain=false;uint64_t sequence=0,generation=0;JsonObject actual;};
 StorageReceipt storage_only_appearance(uint64_t o,uint64_t now,DurableAppearance const& expected,JsonObject const& next,bool exact_native_approval){
  if(!exact_native_approval)return{};
  auto prior=durable_appearance(o);if(!prior||prior->generation!=expected.generation||prior->sequence!=expected.sequence||prior->cosmetics.Stringify()!=expected.cosmetics.Stringify())return{};
  if(next.Stringify()==prior->cosmetics.Stringify())return{};
  try{auto listing=generations(o);if(!listing||listing->interrupted||listing->generations.empty()||listing->generations.size()>=8||listing->generations.back()!=expected.sequence)return{};
   auto t=apply_cosmetics(o,now,next,prior->cosmetics,true,false).transition;
   auto actual=durable_appearance(o);
   if(t.persisted&&!t.persistence_failed&&!t.uncertain&&actual&&actual->sequence>expected.sequence&&actual->cosmetics.Stringify()==next.Stringify())return{true,false,actual->sequence,actual->generation,actual->cosmetics};
   if(t.uncertain||t.persisted||!actual||actual->sequence!=expected.sequence||actual->cosmetics.Stringify()!=expected.cosmetics.Stringify()){
    write_uncertain_=true;storage_=StoreState::blocked;return{false,true,0,0,{}};
   }
   return{};
  }catch(...){write_uncertain_=true;storage_=StoreState::blocked;return{false,true,0,0,{}};}
 }
 Outcome record_connection(uint64_t o,uint64_t now,Text route,bool explicit_connect,bool remember){
  if(!owner(o)||!lifecycle_||!explicit_connect||!validate_route_||!validate_route_(route))return refused();
  if(!healthy(o)||storage_!=StoreState::ready){
   // Official bridge has already connected; record only live metadata and
   // invalidate stale scope without touching blocked storage.
   auto t=lifecycle_->context_changed(o,now);if(t.changed)live_route_=std::move(route);
   // Explicit preference state (including off) could not be verified.
   t.persistence_failed=true;return {t,storage_state(),false};
  }
  auto prior=lifecycle_->route_hint(o);
  // Fresh trusted explicit Bind of the already-durable exact route does not
  // consume another preference generation; actual live scope still revises.
  auto t=remember&&prior==std::optional<Text>(route)?lifecycle_->record_remembered_connection(o,now,route):lifecycle_->record_explicit_connection(o,now,route,true,remember,remember||prior.has_value());
  if(t.changed)live_route_=std::move(route);
  return finish(o,now,t);
 }
 Outcome record_remembered_connection(uint64_t o,uint64_t now,Text route){
  if(!healthy(o)||storage_!=StoreState::ready||!validate_route_||!validate_route_(route)||lifecycle_->route_hint(o)!=std::optional<Text>(route))return refused();
  auto t=lifecycle_->record_remembered_connection(o,now,route);if(t.changed)live_route_=std::move(route);return finish(o,now,t);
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
 void close(uint64_t o,uint64_t now){if(owner(o)){lifecycle_->close(o,now);lifecycle_.reset();root_.reset();live_route_.reset();closed_=true;}}
};
}
