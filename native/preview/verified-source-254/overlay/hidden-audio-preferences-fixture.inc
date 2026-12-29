#ifdef DOTTY_PREVIEW_AUDIO_FIXTURE
#ifdef DOTTY_PREVIEW_AUDIO_PREFERENCES
 // Header data is a fixed synthetic reference frame; no user preferences.
#endif
 // Actual PreviewHost and PanelState code with a fake coordinator source and
 // fake workers/sink. No HWND, browser, profile, account or endpoint created.
 int hiddenAudioPreferenceFixture(std::wstring_view seed){
  using namespace dotty_preview_audio_fixture;
  hidden_fixture_=true;audio_fixture_profile_=true;panel_=std::make_unique<PanelState>(seed);
  JsonObject options;options.Insert(L"animations",JsonValue::CreateBooleanValue(false));options.Insert(L"replyBubbles",JsonValue::CreateBooleanValue(false));options.Insert(L"autoPopup",JsonValue::CreateBooleanValue(false));panel_->set_preview_cosmetics(options);panel_->set_panel(L"none");ownership_.change(dotty_preview::launch::Surface::native);
  Shared proof;audio_=std::make_unique<dotty_preview_audio::Binding>([&]{return backend(proof);},[]{return GetTickCount64();},dotty_reply_audio::ThreadHooks{[&]{if(blood_thread_enter()!=0)return false;++proof.enters;return true;},[&]{assert(blood_last_trap_code()==0);blood_thread_leave();++proof.leaves;}});
  auto safe=[&]{return !window_&&!web_&&!local_&&!popup_.hwnd()&&!visual_.presented()&&!official_visible_;};
  auto wait=[&](auto condition,uint64_t limit){auto end=GetTickCount64()+limit;while(!condition()&&GetTickCount64()<end){audio_tick(GetTickCount64());if(!safe())return false;Sleep(10);}return condition()&&safe();};
  auto finish=[&](int result){audio_->shutdown();if(!wait([&]{return audio_->joined();},3000))return 99;
#ifdef DOTTY_PREVIEW_AUDIO_PREFERENCES
   audio_preferences_.reset();
#endif
   audio_.reset();return result;};
  dotty_reply_audio::Preferences prefs;prefs.revision=prefs.voice.revision=1;prefs.voice.engine=2;prefs.voice.language=0;prefs.voice.automatic=false;prefs.voice.read_button=true;prefs.sound=false;prefs.volume=30;
  #ifdef DOTTY_PREVIEW_AUDIO_PREFERENCES
  namespace ap=dotty_audio_preferences;
  struct FakeStore final:ap::Store{std::optional<ap::Readback> record;unsigned commits{};std::optional<ap::Readback> load_verified()override{return record;}ap::Commit commit(uint64_t expected,Preferences const& next)override{if(expected!=(record?record->audio.revision:0))return ap::Commit::refused;record=ap::Readback{next,true,true};++commits;return ap::Commit::committed;}} memory;
  ap::Receipts receipts;receipts.native_owner=receipts.actor_thread=receipts.sink_contract=receipts.user_sample_acceptance=receipts.playback_stop_verified=receipts.windows_worker=receipts.durable_store_epoch=receipts.durable_revision_exact=receipts.native_controls=receipts.notification_effect=receipts.auto_lifecycle=true; // fixture receipts only.
  auto wanted_catalog=[&](uint64_t revision){dotty_voice_host::Voice v{units(L"Synthetic HD"),units(L"en-US")};dotty_voice_identity::Fingerprint fp;fp.token[0]=1;fp.clsid[0]=2;fp.module[0]=3;fp.reviewed_package[0]=4;auto expires=GetTickCount64()+300000;return dotty_voice_identity::VerifiedCatalog{{{v},revision,expires},{{v,fp,true,true,true,true,true}},revision,expires};};
  auto wanted_device=[&](uint64_t revision,uint64_t now){dotty_preview_audio::FreshDeviceReceipt d{revision,now,now+6000,{},true,true,true,true};d.endpoint[0]=1;return d;};
  audio_preferences_=std::make_unique<dotty_preview_audio::PreferenceBinding>(*audio_,memory);
  auto setup_now=GetTickCount64();auto denied_device=wanted_device(1,setup_now);denied_device.sample_accepted=false;if(audio_preferences_->initialize(prefs,receipts,wanted_catalog(1),denied_device,setup_now)||audio_preferences_->capabilities().audio.read||memory.commits||proof.starts)return finish(46);if(!audio_preferences_->initialize(prefs,receipts,wanted_catalog(1),wanted_device(1,setup_now),setup_now)||!safe()||memory.commits||ap::enabled(*audio_preferences_->current()))return finish(10);
#else
  if(!audio_->configure(prefs)||!safe())return finish(10);
#endif
  const std::wstring id=L"0123456789abcdef~abcdef01234567",url=L"https://chatgpt.com/dots/"+id;fixture_reply_source_=Source{123,url,true};controller_id_=123;selected_=SelectedRoute{id,url};
  if(!coordinator_.select(id,true)||!coordinator_.attach(123,L"hidden_audio_fixture_owner_abc123")||!coordinator_.navigation_complete(*fixture_reply_source_))return finish(11);attached_=true;
  auto observe=[&](std::wstring const& row,std::wstring const& text,bool busy){auto now=GetTickCount64();auto b=coordinator_.begin({Op::follow,false,true},source(),now);if(!b.command)return false;auto stamp=b.command->stamp;status_started(now);if(!coordinator_.dispatch(stamp,source())||!coordinator_.poll(stamp,source()))return false;
   auto json=std::wstring(LR"({"connected":true,"ready":true,"busy":)")+(busy?L"true":L"false")+LR"(,"draftPresent":false,"attachmentsPresent":false,"atLatest":true,"workingIndicator":false,"pendingUser":false,"callActive":false,"latestAssistant":{"id":)"+quote(row)+L",\"text\":"+quote(text)+LR"(},"latestUser":{"id":"fixture-user"},"languageCard":null,"imageId":null})";
   if(coordinator_.complete(stamp,source(),json,now)!=Finish::read)return false;audio_accept_status(now);synchronize_local();status_finished(now);return safe();};
  if(!observe(L"baseline",L"Previous synthetic",false)||!wait([&]{return proof.enters==1;},1000)||proof.sound_opens||proof.starts)return finish(12);
  // New native session is silent until the explicit synthetic accepted audio
  // preferences change. Genuine arrival before opt-in must not replay later.
  if(!observe(L"disabled",L"Disabled synthetic",false))return finish(25);auto silence=GetTickCount64()+950;while(GetTickCount64()<silence){audio_tick(GetTickCount64());if(!safe())return finish(26);Sleep(10);}if(proof.sound_opens||proof.starts)return finish(27);
  #ifdef DOTTY_PREVIEW_AUDIO_PREFERENCES
  ap::AudioControlStamp control{{44,1,3,4,10,true,true,true,true,false,false},0,0,0,false,false,true,true,true};
  const std::array<ap::AudioControlRegion,2> plan{{{ap::AudioControl::normal_toggle,{0,0,20,20}},{ap::AudioControl::auto_toggle,{30,0,50,20}}}};
  auto context=[&]{return control.scope;};auto now=GetTickCount64();auto reviewed=dotty_voice_host::Bytes(fixture_audio_settings_frame.data(),fixture_audio_settings_frame.size());
  if(audio_preferences_->save(control.scope,1,reviewed,now,context)!=ap::Result::denied||memory.commits)return finish(41);
  if(!audio_preferences_->pointer_down(control,plan,{10,10},true,now+1)||!audio_preferences_->pointer_up(control,plan,{10,10},true,now+2,2)||!audio_preferences_->mark_enable(control,ap::AudioControl::normal_toggle,{10,10},true,now+3))return finish(42);
  if(!audio_preferences_->pointer_down(control,plan,{40,10},true,now+4)||!audio_preferences_->pointer_up(control,plan,{40,10},true,now+5,3)||!audio_preferences_->mark_enable(control,ap::AudioControl::auto_toggle,{40,10},true,now+6))return finish(43);
  proof.catalog_revision=2;
  if(audio_preferences_->save(control.scope,4,reviewed,now+7,context)!=ap::Result::saved||memory.commits!=1||!audio_preferences_->current()||audio_preferences_->current()->revision!=2||ap::enabled(*audio_preferences_->current())!=(ap::normal_sound|ap::auto_read)||!audio_preferences_->refresh(receipts,wanted_catalog(2),wanted_device(2,now+7),now+7))return finish(28);
#else
  prefs.revision=prefs.voice.revision=2;prefs.voice.automatic=true;prefs.sound=true;proof.catalog_revision=2;if(!audio_->configure(prefs))return finish(28);
#endif
  if(!observe(L"disabled",L"Disabled synthetic",false))return finish(29);silence=GetTickCount64()+950;while(GetTickCount64()<silence){audio_tick(GetTickCount64());if(!safe())return finish(30);Sleep(10);}if(proof.sound_opens||proof.starts)return finish(31);
  if(!observe(L"first",L"Partial synthetic",true)||!wait([&]{return proof.sound_opens==1;},1000)||proof.starts)return finish(13);auto seq=panel_->reply_sequence();
  if(!observe(L"first",L"Final synthetic answer",false)||panel_->reply_sequence()!=seq||!wait([&]{return audio_->status().pending;},500)||status_interval()>1000||proof.starts)return finish(14);
  if(!wait([&]{return proof.speech_frames==100&&proof.drains==2&&!audio_->poll_needed()&&audio_->exclusive_idle()&&platform_retirement_idle();},3000)||proof.starts!=1||proof.speech_opens!=1||proof.sound_opens!=1||proof.catalogs!=1)return finish(15);
  if(!observe(L"first",L"Final synthetic answer",false)||panel_->reply_sequence()!=seq||status_interval()<2000)return finish(16);
  proof.hold=true;if(!observe(L"second",L"Cancellable synthetic answer",false)||!wait([&]{return proof.starts==2;},3000)||proof.sound_opens!=2||proof.speech_frames!=100||platform_retirement_idle())return finish(17);
  // Actual status-failure proof revocation stops exact active fake render.
  // Retained last status or local repaint cannot create new proof/read replay.
  status_failed(GetTickCount64());if(!wait([&]{return proof.cancels==1&&!audio_->poll_needed()&&audio_->exclusive_idle()&&platform_retirement_idle();},1500)||proof.speech_frames!=100||proof.speech_opens!=1)return finish(18);
  if(!observe(L"second",L"Cancellable synthetic answer",false))return finish(20);auto quiet=GetTickCount64()+950;while(GetTickCount64()<quiet){audio_tick(GetTickCount64());if(!safe())return finish(21);Sleep(10);}if(proof.starts!=2||proof.sound_opens!=2)return finish(22);
  if(!observe(L"third",L"Cancellable synthetic answer",false)||!wait([&]{return proof.starts==3;},3000)||proof.sound_opens!=3||platform_retirement_idle())return finish(23);
  // Exact actual PreviewHost navigation invalidation, no official controller.
  on_navigation();if(!wait([&]{return proof.cancels==2&&!audio_->poll_needed()&&platform_retirement_idle();},1500)||proof.speech_frames!=100||proof.speech_opens!=1||!panel_->snapshot().GetNamedString(L"reply").empty())return finish(24);
#ifdef DOTTY_PREVIEW_AUDIO_PREFERENCES
  auto expired=wanted_device(2,GetTickCount64());expired.checked_at=1;expired.expires=2;
  if(audio_preferences_->refresh(receipts,wanted_catalog(2),expired,GetTickCount64())||audio_preferences_->capabilities().audio.read)return finish(45);
#endif
  coordinator_.lost(123,false);attached_=false;fixture_reply_source_.reset();selected_.reset();auto result=finish(0);if(result||proof.leaves!=1||!safe())return 19;
  #ifdef DOTTY_PREVIEW_AUDIO_PREFERENCES
  std::cout<<"OK:actual Preview253-rebased typed opt-in fake store + PanelState/status owner -> dedicated Blood thread -> composed fake audio backend; explicit opt-in/no old replay, arrivals once, stream debounce, active cadence, status failure/no replay, navigation cancel and exact thread drain; platform retirement drain guard verified; no HWND/browser/device\n";
#else
  std::cout<<"OK:actual Preview243-rebased legacy direct-configure PanelState/status owner fixture; no typed preference proof\n";
#endif
  return 0;
 }
#endif

