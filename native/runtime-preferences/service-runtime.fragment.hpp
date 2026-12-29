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
