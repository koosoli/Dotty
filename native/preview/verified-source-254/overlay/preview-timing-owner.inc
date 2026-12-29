// Included inside PreviewHost only with DOTTY_PREVIEW_TIMING_OWNER.
// This fixed owner seam has no LocalOp, no renderer authority, no account path.
using TimingScope=dotty_timing_pointer::Scope;
using TimingStatus=dotty_timing_pointer::Status;
std::unique_ptr<dotty_timing::Store> timing_store_;
dotty_timing::Snapshot timing_current_{};
dotty_timing::State timing_store_state_=dotty_timing::State::unavailable;
bool timing_verified_=false,timing_effect_bound_=false,timing_fault_=false,timing_missing_=false,timing_owner_attempted_=false;
uint64_t timing_settings_session_=0;
struct TimingFormResult{bool ok=false;std::wstring message;};
std::optional<std::wstring> timing_anchor()const{
 PWSTR p=nullptr;if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&p))||!p)return{};std::wstring anchor(p);CoTaskMemFree(p);return anchor;
}
bool timing_owner_ready(bool fixture=false)const{
 if(fixture){
#ifndef DOTTY_PREVIEW_HOST_FIXTURE
  return false;
#else
  if(!hidden_test_mode())return false;
#endif
 }else if(hidden_test_mode())return false;
 if(!panel_||!local_||!local_->ready()||!local_owner_visible()||panel_->panel()!=L"settings"||layout_dirty_||layout_pending_||held_layout_||pet_preparing_||closing_||official_visible_||auth_setup_||approval_request_||local_pending_||confirming_||coordinator_.snapshot().review_required||startup_resume_.active()||resume_shutdown_)return false;
 if(active_&&!preemptible_status_read())return false;
 auto source=local_->source();return local_session_&&layout_epoch_&&local_->boundary().generation()&&exact_local(source,source.controller);
}
dotty_timing_ui::Gate timing_gate(bool owner=false)const{
 return {timing_store_state_,timing_verified_,timing_effect_bound_,bool(timing_store_)&&!timing_fault_,owner&&!timing_fault_,timing_fault_||timing_store_state_==dotty_timing::State::uncertain};
}
void timing_project(bool owner=false){if(panel_)panel_->set_timing_owner_gate(timing_gate(owner));}
void timing_reset_measure(uint64_t now){
 ++measure_token_;source_measure_pending_=false;measure_deadline_=0;blur_notice_=fit_notice_=false;
 panel_timeout_.set_panel(PanelState::panel_kind(panel_->panel()),true,now,panel_->reply_preferences());
}
bool timing_readback(bool initialOwner=false){
 if(!timing_store_||timing_fault_)return false;auto read=timing_store_->load_verified();timing_store_state_=read.state;
 if(!read.verified||!read.snapshot.values.valid()||(read.state!=dotty_timing::State::empty&&read.state!=dotty_timing::State::ready&&read.state!=dotty_timing::State::full)){timing_verified_=false;timing_project(false);return false;}
 if(timing_verified_&&read.snapshot!=timing_current_){timing_verified_=false;timing_store_state_=dotty_timing::State::blocked;timing_project(false);return false;}
 // Only the established store receipt can change the effective local values.
 timing_current_=read.snapshot;timing_verified_=true;timing_effect_bound_=true;
 if(!panel_->apply_timing_owner_effects(JsonObject{},timing_current_.values,timing_gate(initialOwner))){timing_effect_bound_=false;timing_verified_=false;timing_store_state_=dotty_timing::State::blocked;timing_project(false);return false;}
 timing_reset_measure(GetTickCount64());return true;
}
void timing_startup_existing(){
 if(hidden_test_mode()||timing_store_||timing_fault_)return;auto anchor=timing_anchor();if(!anchor)return;
 try{timing_store_=std::make_unique<dotty_timing::NativeTimingStore>(*anchor,true,dotty_static_settings::private_api(),false);timing_readback(false);}
 catch(dotty_timing::OpenError const& e){timing_missing_=e.state==dotty_timing::OpenState::absent;timing_store_state_=timing_missing_?dotty_timing::State::unavailable:dotty_timing::State::blocked;timing_project(false);}
 catch(...){timing_store_state_=dotty_timing::State::blocked;timing_project(false);}
}
void timing_on_settings_owner(bool fixture=false){
 if(!timing_owner_ready(fixture)||timing_fault_){timing_project(false);return;}
 if(timing_settings_session_==local_session_){timing_project(true);return;}timing_settings_session_=local_session_;
 if(!timing_store_){
  if(fixture)return; // test injects an isolated app-owned store; no system paths.
  if(!timing_missing_||timing_owner_attempted_)return;timing_owner_attempted_=true;
  try{auto anchor=timing_anchor();if(!anchor)throw std::runtime_error("timing anchor");timing_store_=std::make_unique<dotty_timing::NativeTimingStore>(*anchor,true);timing_missing_=false;}
  catch(...){timing_store_state_=dotty_timing::State::blocked;timing_project(false);return;}
 }
 // Verify latest identity and exact receipt once per owner-settings entry,
 // never from a periodic status timer. No generation record on open.
 timing_readback(true);
}
TimingScope timing_scope(uint32_t request)const {auto s=manual_scope(dotty_manual::Gesture::click);return {s.session,s.layout,s.focus,s.settings,s.localGen,s.remoteGen,request,s.kind==dotty_manual::Kind::save};}
std::wstring timing_refusal_message()const{
 using S=dotty_timing::State;if(timing_store_state_==S::full)return tr(L"Timing storage is full. Existing timing settings remain unchanged.",L"Zeitspeicher ist voll. Bisherige Zeiten bleiben unver\u00e4ndert.");
 return tr(L"Timing settings were not saved. Check the visible Settings form and local storage.",L"Zeiteinstellungen nicht gespeichert. Sichtbares Formular und lokalen Speicher pr\u00fcfen.");
}
static bool timing_has_fields(JsonObject const& raw){for(auto k:dotty_timing_ui::names)if(raw.HasKey(hstring(k)))return true;return false;}
TimingFormResult timing_save_form(LocalRequest const& req,bool nativePointer,bool fixture=false){
 namespace tp=dotty_timing_pointer;TimingFormResult result;result.message=timing_refusal_message();
 if(!nativePointer||req.op!=LocalOp::save||!req.id||!timing_owner_ready(fixture)||!timing_store_||!timing_verified_||!timing_effect_bound_||timing_fault_||settings_revision_==UINT64_MAX||measure_token_==UINT64_MAX||!cosmetic_)return result;
 auto scope=timing_scope(req.id);auto currentPort=local_.get();auto controller=local_->source().controller;
 auto exactOwner=[&](TimingScope const& expected){return timing_owner_ready(fixture)&&scope==expected&&scope==timing_scope(req.id)&&local_.get()==currentPort&&local_->source().controller==controller;};
 try{
  if(!scope.valid()||!exactOwner(scope))return result;auto displayed=panel_->snapshot().GetNamedObject(L"preferences");auto raw=req.args.GetNamedObject(L"prefs");
  auto split=dotty_timing_ui::split(raw,displayed,timing_current_.values,timing_gate(true));if(!split)return result;
  auto next=std::make_unique<CosmeticSettings>(cosmetic_->exposed());if(!next->apply(split->appearance,displayed))return result;
  auto appearanceCurrent=cosmetic_->exposed();auto appearanceNext=next->exposed();
  tp::AppearancePlan plan{SettingsBinding::appearance_digest(appearanceCurrent),SettingsBinding::appearance_digest(appearanceNext),settings_revision_,bool(resize_save_due_)};
  std::optional<SettingsBinding::FrozenAppearance> frozen;
  if(plan.changed()){frozen=settings_.freeze_appearance();if(!frozen||SettingsBinding::appearance_digest(frozen->cosmetics)!=plan.durable||plan.pendingResize)return result;}
  std::optional<SettingsBinding::StorageReceipt> storageReceipt;
  tp::AppearanceStorage ap;
  ap.preflight=[&](auto const& p){return frozen&&settings_.preflight_storage_only(*frozen,p);};
  ap.commit=[&](auto const& p){if(!frozen)return tp::AppearanceReceipt{};auto committed=settings_.commit_storage_only(*frozen,p,appearanceNext,GetTickCount64(),nativePointer);storageReceipt=std::move(committed.second);return committed.first;};
  tp::Transaction transaction(*timing_store_,std::move(ap));
  auto publish=[&](TimingScope const& s,tp::Publication const& effects){
   if(!exactOwner(s)||!effects.changed()||settings_revision_==UINT64_MAX)return false;
   auto gate=timing_gate(true);auto targetSnapshot=timing_current_;auto targetState=timing_store_state_;
   if(effects.timing){auto verified=timing_store_->load_verified();if(!verified.verified||verified.snapshot!=*effects.timing||(verified.state!=dotty_timing::State::ready&&verified.state!=dotty_timing::State::full))return false;targetSnapshot=verified.snapshot;targetState=verified.state;gate.store=targetState;}
   if(effects.appearance&&(!storageReceipt||SettingsBinding::appearance_digest(appearanceNext)!=*effects.appearance||!settings_.publish_storage_only_cache(*storageReceipt)))return false;
   if(!exactOwner(s))return false;
   if(!panel_->apply_timing_owner_effects(effects.appearance?appearanceNext:JsonObject{},effects.timing?std::optional<dotty_timing::Values>(targetSnapshot.values):std::nullopt,gate))return false;
   if(effects.appearance){cosmetic_=std::move(next);if(effects.clearResize)resize_save_due_=0;refresh_chat_shortcut();}
   if(effects.timing){timing_current_=targetSnapshot;timing_store_state_=targetState;timing_reset_measure(GetTickCount64());}
   ++settings_revision_;
#ifdef DOTTY_PREVIEW_DICTATION_OWNER
  if(dictation_&&dictation_->active())cancel_dictation(false);
#endif
  return true;
  };
  auto outcome=transaction.save(scope,exactOwner,plan,timing_current_,split->timing,nativePointer,publish);
  if(outcome.status==TimingStatus::saved||outcome.status==TimingStatus::no_change){result.ok=true;result.message.clear();return result;}
  if(outcome.status==TimingStatus::partial_refused){result.message=tr(L"Appearance saved. Timing settings were not saved; your edits are kept.",L"Darstellung gespeichert. Zeiten nicht gespeichert; deine Eingaben bleiben erhalten.");return result;}
  if(transaction.blocked()||outcome.status==TimingStatus::owner_lost||outcome.status==TimingStatus::effect_fault){timing_fault_=true;timing_verified_=false;timing_store_state_=dotty_timing::State::uncertain;settings_.invalidate_storage_only_cache();chat_chord_.stop();shortcut_paused_=false;panel_->set_chat_shortcut_status(L"disabled");timing_project(false);result.message=tr(L"Settings may have been stored but their effect is uncertain. Reopen Dotty and verify Settings before another save.",L"Einstellungen wurden eventuell gespeichert, Wirkung unklar. Dotty neu starten und Einstellungen pr\u00fcfen.");return result;}
  return result;
 }catch(...){return result;}
}
