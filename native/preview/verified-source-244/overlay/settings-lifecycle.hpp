#pragma once
// Privileged owner-thread native preview settings lifecycle. Uses the dedicated
// store and pure unified Blood service. No browser/picker/profile discovery,
// no automatic connection, no generic filename reads.
#include "preview-settings-store.hpp"
namespace dotty_preview_lifecycle {
using namespace dotty_preview_settings;
using dotty_export::same;
using dotty_export::sha;
using dotty_export::Hash;
using dotty_export::Id;
using dotty_batch::units;
using dotty_batch::idbytes;
using dotty_settings::Text;
using dotty_settings::Snapshot;
struct LegacyReadApi{
 uint64_t(*open)(const uint16_t*,size_t);
 void(*close)(uint64_t);
 uint32_t(*identity)(uint64_t,uint8_t*,size_t);
 uint32_t(*read)(uint64_t,const uint16_t*,size_t,const uint8_t*,size_t,const uint16_t*,size_t,uint8_t*,size_t,uint32_t*,uint8_t*,size_t);
};
class LegacyHandle{
 LegacyReadApi const* api_=nullptr;uint64_t h_=0;
 public:
 LegacyHandle()=default;LegacyHandle(LegacyReadApi const& a,uint64_t h):api_(&a),h_(h){}
 ~LegacyHandle(){if(h_)api_->close(h_);}
 LegacyHandle(LegacyHandle const&)=delete;LegacyHandle& operator=(LegacyHandle const&)=delete;
 LegacyHandle(LegacyHandle&& o)noexcept:api_(o.api_),h_(std::exchange(o.h_,0)){}
 LegacyHandle& operator=(LegacyHandle&& o)noexcept{if(this!=&o){if(h_)api_->close(h_);api_=o.api_;h_=std::exchange(o.h_,0);}return *this;}
 uint64_t get()const{return h_;}
 Id identity()const{Id id{};if(!h_||api_->identity(h_,reinterpret_cast<uint8_t*>(&id),sizeof id))throw std::runtime_error("legacy root identity");return id;}
};
inline LegacyHandle legacy_open(LegacyReadApi const& a,Text const& root){auto h=a.open(units(root),root.size());if(!h)throw std::runtime_error("legacy canonical root");return LegacyHandle(a,h);}
struct LegacyContents{Bytes raw;Id id;Hash digest;};
inline LegacyContents legacy_read(LegacyReadApi const& a,LegacyHandle const& h,Text const& root,Id const& root_id){
 static const Text fixed=L"dotty-settings.json";
 LegacyContents r{Bytes(262144),{},{}};
 uint32_t n=0;auto code=a.read(h.get(),units(root),root.size(),idbytes(root_id),sizeof root_id,units(fixed),fixed.size(),r.raw.data(),r.raw.size(),&n,reinterpret_cast<uint8_t*>(&r.id),sizeof r.id);
 if(code||!n||n>r.raw.size())throw std::runtime_error("legacy read refused");r.raw.resize(n);r.digest=sha(r.raw);return r;
}
// Explicit narrow cosmetic field allowlist, not the entire old schema.
// Do not migrate old geometry/position/off-screen state, global shortcuts,
// startup, external browsing, vision/attachment, speech auto-read/voice,
// rememberMic or actual mic permission, private route/root/instructions.
inline Snapshot cosmetic_merge(Snapshot current,Snapshot const& legacy){
 current.text[3]=legacy.text[3]; // display name (cosmetic) only
 for(size_t i:{0u,1u,2u,3u,4u,5u,6u})current.enums[i]=legacy.enums[i]; // language/UI/character/theme/chat size/bubble/sound
 for(size_t i:{0u,1u,2u,3u,4u})current.number[i]=legacy.number[i]; // size, volume, bubble timings
 for(size_t i:{0u,1u,2u,3u,4u,5u,6u,7u,8u,10u,11u,12u,15u,16u,19u,20u,24u})current.boolean[i]=legacy.boolean[i];
 // Note: showText, enableVision, attachScreenshot, autoReadAloud,
 // rememberMic, micApproved, eco/alwaysExternal all remain actual current.
 frame(current);return current;
}
struct Transition{
 bool changed=false;bool persisted=false;bool persistence_failed=false;bool uncertain=false;
 uint64_t generation=0;uint32_t native_status=0;
};
struct MigrationToken{
 uint64_t generation=0,serial=0,a=0,b=0,expiry=0;
 bool operator==(MigrationToken const&)const=default;
};
struct MigrationReview{
 MigrationToken token;Text source;Snapshot proposed;Hash source_digest;size_t source_length=0;
};
struct MigrationPending{
 MigrationReview review;LegacyHandle root;Text root_path;Id root_id,source_id;Bytes raw;
};
class Lifecycle{
 std::unique_ptr<PreviewSettingsStore> store_;RouteValidator validate_route_;LegacyReadApi legacy_api_;
 std::vector<Text> legacy_roots_;uint64_t owner_;DWORD thread_;serviceprobe_ServiceState state_{};
 Snapshot current_;std::optional<Text> remembered_,connected_;Recovery recovery_{};
 std::unique_ptr<MigrationPending> migration_;uint64_t serial_=0;bool closed_=false;
 bool local(uint64_t owner)const{return !closed_&&owner==owner_&&GetCurrentThreadId()==thread_;}
 bool advance(uint64_t owner,uint64_t now){
  if(!local(owner)||dotty_service_tick(&state_,owner,thread_,now)!=1||blood_last_trap_code()!=0)return false;
  if(migration_&&(now>migration_->review.token.expiry||state_.generation!=migration_->review.token.generation))migration_.reset();
  return true;
 }
 Transition result()const{Transition r;r.generation=state_.generation;return r;}
 bool revise(uint64_t owner,uint64_t now){
  return dotty_service_revise(&state_,owner,thread_,now)==1&&blood_last_trap_code()==0;
 }
 Transition apply(uint64_t owner,uint64_t now,Snapshot candidate,std::optional<Text> hint,bool persist,bool session_already_changed){
  auto r=result();if(!advance(owner,now)||migration_)return r;
  frame(candidate);
  if(persist&&store_){
   // Canonical durable expectation computed before any write. Actual route,
   // root, voice/Brain or mic grant are not persisted by this safe record.
   auto expected=stable_safe(candidate);auto before_generation=state_.generation;SaveResult saved{};
   try{saved=store_->save(state_,owner,now,candidate,hint,hint.has_value());}
   catch(...){r.uncertain=true;}
   r.generation=state_.generation;r.uncertain=r.uncertain||saved.uncertain;r.native_status=saved.native_status;
   try{recovery_=store_->recover_latest(owner);
    if(saved.published){
     bool exact=recovery_.status==RecoveryStatus::latest_ok&&recovery_.sequence==saved.sequence&&recovery_.record&&!recovery_.record->route_hint_invalid&&recovery_.record->route_hint==hint&&frame(recovery_.record->prefs)==frame(expected);
     if(exact){current_=std::move(candidate);remembered_=std::move(hint);r.persisted=true;r.changed=true;return r;}
     r.uncertain=true; // known publish receipt but unverified exact readback
    }
   }catch(...){if(saved.published||saved.uncertain)r.uncertain=true;}
   r.persisted=false;r.persistence_failed=true;
   // A live official connection already changed must still update in-memory
   // scope, never claim remembered hint persistence after uncertain receipt.
   if(!session_already_changed)return r;
   if(state_.generation==before_generation&&!revise(owner,now)){r.generation=state_.generation;return r;}
   current_=std::move(candidate);r.changed=true;r.generation=state_.generation;return r;
  }
  if(!revise(owner,now))return r;
  current_=std::move(candidate);
  // No store: hint is session-local metadata only. If caller explicitly
  // requested volatile operation with store enabled, retain persisted hint,
  // don't claim remember checkbox was saved.
  if(!store_)remembered_=std::move(hint);
  r.changed=true;r.generation=state_.generation;return r;
 }
 public:
 Lifecycle(uint64_t owner,uint64_t now,uint64_t mode,Id root,RouteValidator validator,
           LegacyReadApi legacy,std::vector<Text> allowlisted_roots,std::unique_ptr<PreviewSettingsStore> store={}):
  store_(std::move(store)),validate_route_(std::move(validator)),legacy_api_(legacy),legacy_roots_(std::move(allowlisted_roots)),owner_(owner),thread_(GetCurrentThreadId()){
  if(!owner_||legacy_roots_.size()>2||!legacy_api_.open||!legacy_api_.close||!legacy_api_.identity||!legacy_api_.read||
     dotty_service_init(&state_,owner_,thread_,now,mode,&root)!=1||blood_last_trap_code()!=0)throw std::runtime_error("settings lifecycle init");
  current_=preview_safe(normalize(L"{}",false));
  if(store_){
   recovery_=store_->recover_latest(owner_);
   if(recovery_.status==RecoveryStatus::latest_ok&&recovery_.record){current_=preview_safe(recovery_.record->prefs);remembered_=recovery_.record->route_hint;}
  }
  // Hints only metadata. current.url remains DOT_HOME; no automatic Connect.
  connected_.reset();
 }
 Lifecycle(Lifecycle const&)=delete;Lifecycle& operator=(Lifecycle const&)=delete;
 Snapshot snapshot(uint64_t owner)const{if(!local(owner))throw std::runtime_error("settings observer");return current_;}
 std::optional<Text> route_hint(uint64_t owner)const{if(!local(owner))throw std::runtime_error("route hint observer");return remembered_;}
 std::optional<Text> connected_route(uint64_t owner)const{if(!local(owner))throw std::runtime_error("route observer");return connected_;}
 RecoveryStatus recovery_status(uint64_t owner)const{if(!local(owner))throw std::runtime_error("recovery observer");return recovery_.status;}
 // Exact current durable receipt for trusted owner-only mixed settings save.
 // Re-read immutable newest record, not merely the in-memory snapshot.
 std::optional<Recovery> durable_readback(uint64_t owner)const{
  if(!local(owner)||!store_||migration_||recovery_.status!=RecoveryStatus::latest_ok)return{};
  try{auto r=store_->recover_latest(owner);
   if(r.status!=RecoveryStatus::latest_ok||r.interrupted||!r.sequence||r.sequence!=recovery_.sequence||!r.record||r.record->route_hint_invalid||r.record->route_hint!=remembered_||frame(r.record->prefs)!=frame(stable_safe(current_)))return{};
   return r;
  }catch(...){return{};}
 }
 uint64_t generation()const{return state_.generation;}
 bool migration_pending()const{return bool(migration_);}
 // Integrated trusted dispatcher may use this private owner-thread state.
 // No remote/renderer raw state or token pointers. While migration modal
 // pending, dispatcher must refuse other prepare/picker/modal operations.
 serviceprobe_ServiceState& trusted_state(uint64_t owner){
  if(!local(owner)||migration_)throw std::runtime_error("native service state unavailable");return state_;
 }
 Transition form(uint64_t owner,uint64_t now,Text const& raw,bool persist=true){
  if(!advance(owner,now)||migration_)return result();
  try{return apply(owner,now,form_update(current_,raw),remembered_,persist,false);}catch(...){return result();}
 }
 // Called only after actual bridge confirms user-initiated exact connection.
 // This method records local scope metadata; it never initiates navigation.
 Transition record_explicit_connection(uint64_t owner,uint64_t now,Text route,bool explicit_connect,bool remember,bool persist=true){
  if(!advance(owner,now)||!explicit_connect||!validate_route_||!validate_route_(route))return result();
  migration_.reset(); // validated official route transition revokes migration
  auto candidate=current_;candidate.text[2]=route;candidate.boolean[21]=false;
  auto hint=remember?std::optional<Text>(route):std::nullopt;
  // Only no-hint unremembered connection may skip durable publication.
  if(!persist&&(remember||remembered_))return result();
  auto r=apply(owner,now,std::move(candidate),std::move(hint),persist,true);
  if(r.changed)connected_=std::move(route);
  return r;
 }
 // Restore only the exact existing durable route hint after the host has
 // verified a fresh real connection. No new generation on disk, no grant.
 Transition record_remembered_connection(uint64_t owner,uint64_t now,Text route){
  if(!advance(owner,now)||!store_||!remembered_||*remembered_!=route||!validate_route_||!validate_route_(route))return result();
  migration_.reset();auto candidate=current_;candidate.text[2]=route;candidate.boolean[21]=false;
  auto r=apply(owner,now,std::move(candidate),remembered_,false,true);if(r.changed)connected_=std::move(route);return r;
 }
 Transition record_disconnect(uint64_t owner,uint64_t now){
  if(!advance(owner,now))return result();
  migration_.reset();auto candidate=current_;candidate.text[2]=DOT_HOME;candidate.boolean[21]=false;
  auto r=apply(owner,now,std::move(candidate),remembered_,false,true);if(r.changed)connected_.reset();return r;
 }
 Transition remember_route(uint64_t owner,uint64_t now,bool checked,bool explicit_checkbox){
  if(!advance(owner,now)||migration_||!explicit_checkbox||(checked&&!connected_))return result();
  if(checked&&(!validate_route_||!validate_route_(*connected_)))return result();
  auto hint=checked?connected_:std::nullopt;
  return apply(owner,now,current_,std::move(hint),true,false);
 }
 // Actual trusted picker has already validated exact canonical selected root
 // and full identity. Workspace metadata stays in memory; no disk authority.
 Transition workspace(uint64_t owner,uint64_t now,Text selected,uint64_t mode,Id root){
  auto r=result();if(!advance(owner,now))return r;
  migration_.reset(); // trusted root selection supersedes pending migration
  auto candidate=current_;candidate.text[6]=mode==1?Text{}:std::move(selected);
  try{frame(candidate);}catch(...){return r;}
  if(dotty_service_reset_root(&state_,owner,thread_,now,mode,&root)!=1||blood_last_trap_code()!=0)return r;
  current_=std::move(candidate);r.changed=true;r.generation=state_.generation;return r;
 }
 // Only fixed dotty-settings.json inside one of the explicitly trusted
 // legacy app roots. No generic picker path traversal or profile discovery.
 std::optional<MigrationReview> prepare_migration(uint64_t owner,uint64_t now,Text source,bool explicit_local_source,std::array<uint64_t,2> nonce){
  if(!advance(owner,now)||migration_||!explicit_local_source||(!nonce[0]&&!nonce[1])||
     state_.picker.serial||state_.output.serial||serial_==UINT64_MAX||now>UINT64_MAX-120000)return {};
  auto it=std::find_if(legacy_roots_.begin(),legacy_roots_.end(),[&](Text const& root){return source==root+L"\\dotty-settings.json";});
  if(it==legacy_roots_.end())return {};
  try{
   auto h=legacy_open(legacy_api_,*it);auto id=h.identity();auto r=legacy_read(legacy_api_,h,*it,id);
   auto text=utf8_strict(std::string_view(reinterpret_cast<char const*>(r.raw.data()),r.raw.size()));
   if(!text.empty()&&text.front()==0xfeff)text.erase(text.begin());
   auto object=JsonObject::Parse(preparse(text));bool cosmetic=false;
   for(auto key:{L"name",L"language",L"uiStyle",L"avatarStyle",L"theme",L"size",L"animations",L"hideToolsOnIdle",L"greeting",L"avatarTop",L"chatTop",L"top",L"chatSize",L"replyBubbles",L"adaptiveBubbles",L"bubbleTone",L"autoPopup",L"showWhileOpen",L"badge",L"sound",L"clippySound",L"soundStyle",L"replyVolume",L"timeout",L"peekTimeout",L"chatTimeout",L"showVoice",L"showWrite",L"showBrain",L"readAloudButton",L"showCoding"})if(object.HasKey(hstring(key))){cosmetic=true;break;}
   if(!cosmetic)return {};
   auto safe=migrate_non_sensitive(text);auto proposed=cosmetic_merge(current_,safe);
   MigrationReview review{{state_.generation,++serial_,nonce[0],nonce[1],now+120000},std::move(source),proposed,r.digest,r.raw.size()};
   migration_=std::make_unique<MigrationPending>(MigrationPending{review,std::move(h),*it,id,r.id,std::move(r.raw)});
   return review; // no raw legacy content displayed or persisted, cosmetics only
  }catch(...){return {};}
 }
 Transition approve_migration(uint64_t owner,uint64_t now,MigrationToken token,bool accepted){
  if(!advance(owner,now)||!migration_||!(migration_->review.token==token))return result();
  auto p=std::move(migration_); // consume even on stale source/cancel
  if(!accepted||state_.picker.serial||state_.output.serial)return result();
  try{
   auto again=legacy_open(legacy_api_,p->root_path);
   if(!same(again.identity(),p->root_id)||!same(p->root.identity(),p->root_id))return result();
   auto fresh=legacy_read(legacy_api_,p->root,p->root_path,p->root_id);
   if(!same(fresh.id,p->source_id)||!same(fresh.digest,p->review.source_digest)||fresh.raw!=p->raw)return result();
   return apply(owner,now,std::move(p->review.proposed),remembered_,true,false);
  }catch(...){return result();}
 }
 std::optional<Listing> generations(uint64_t owner)const{
  if(!local(owner)||!store_)return {};try{return store_->list(owner);}catch(...){return {};}
 }
 Transition repair_older(uint64_t owner,uint64_t now,uint64_t seq,bool explicit_recovery){
  auto r=result();if(!advance(owner,now)||migration_||!store_||!explicit_recovery)return r;
  bool commit_started=false;
  try{
   auto old=store_->recover_older(owner,seq,true);auto candidate=old.prefs;
   candidate.text[2]=current_.text[2];candidate.text[4]=current_.text[4];candidate.text[5]=current_.text[5];candidate.text[6]=current_.text[6];
   candidate.coordinates=current_.coordinates;candidate.panels=current_.panels;candidate.boolean[21]=false;candidate.boolean[22]=current_.boolean[22];frame(candidate);
   auto expected=stable_safe(candidate);commit_started=true;
   // Exact repaired durable snapshot must match live candidate geometry;
   // earlier store API wrote older geometry while live retained current.
   auto saved=store_->repair_from_older_exact(state_,owner,now,seq,candidate,current_,true);
   r.generation=state_.generation;r.uncertain=saved.uncertain;r.native_status=saved.native_status;
   recovery_=store_->recover_latest(owner);
   if(saved.published){bool exact=recovery_.status==RecoveryStatus::latest_ok&&recovery_.sequence==saved.sequence&&recovery_.record&&!recovery_.record->route_hint_invalid&&!recovery_.record->route_hint&&frame(recovery_.record->prefs)==frame(expected);
    if(exact){current_=std::move(candidate);remembered_.reset();r.persisted=true;r.changed=true;return r;}r.uncertain=true;}
   r.persistence_failed=true;return r;
  }catch(...){r.generation=state_.generation;if(commit_started){r.persisted=false;r.uncertain=true;r.persistence_failed=true;}return r;}
 }
 bool prune_oldest(uint64_t owner,uint64_t now,uint64_t seq,bool explicit_retention){
  return advance(owner,now)&&!migration_&&store_&&explicit_retention&&store_->prune_oldest(owner,seq,true);
 }
 Transition context_changed(uint64_t owner,uint64_t now){
  auto r=result();if(!advance(owner,now))return r;migration_.reset();
  if(revise(owner,now)){r.changed=true;r.generation=state_.generation;}return r;
 }
 void close(uint64_t owner,uint64_t now){
  if(!local(owner))return;migration_.reset();
  (void)dotty_service_close(&state_,owner_,thread_,now);store_.reset();closed_=true;
 }
};
}
