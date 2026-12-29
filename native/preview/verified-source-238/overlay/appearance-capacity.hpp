#pragma once
#include "preview-settings-service.hpp"
namespace dotty_appearance_capacity {
using dotty_preview_storage::StoreState;
enum class Kind{unavailable,recovery,uncertain,ready,full};
struct Status{Kind kind=Kind::unavailable;uint32_t count=0;uint32_t limit=8;bool count_verified=false,retention_active=false;};
// Only invoked on explicit settings open / Save result; no periodic disk
// listing or background scan. Existing private bound store/owner only. No raw
// paths, record contents, sequence IDs, route hints, profile or grant data.
inline Status inspect(dotty_preview_storage::PreviewSettingsService const* store,uint64_t owner){
 Status r;if(!store||!owner)return r;
 try{
  if(store->write_uncertain(owner)){r.kind=Kind::uncertain;return r;}
  auto state=store->storage_state();if(state==StoreState::needs_recovery||state==StoreState::empty_seed_failed){r.kind=Kind::recovery;return r;}if(state!=StoreState::ready)return r;
  auto l=store->generations(owner);if(!l||l->generations.empty()||l->generations.size()>8)return r;
  r.count=uint32_t(l->generations.size());r.count_verified=true;r.retention_active=store->rolling_retention(owner);
  if(l->interrupted){r.kind=Kind::recovery;return r;}r.kind=r.count>=8?Kind::full:Kind::ready;
  // Recheck actual owner-bound state before claiming known capacity. An
  // uncertain receipt/root change invalidates all count/retention claims.
  if(store->write_uncertain(owner)){r={Kind::uncertain};return r;}if(store->storage_state()!=StoreState::ready)return {};
  return r;
 }catch(...){return {};}
}
}
