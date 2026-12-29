#ifdef DOTTY_PREVIEW_AUDIO_FIXTURE
 // Actual PreviewHost and PanelState code with a fake coordinator source and
 // fake workers/sink. No HWND, browser, profile, account or endpoint created.
 int hiddenAudioFixture(std::wstring_view seed){
  using namespace dotty_preview_audio_fixture;
  hidden_fixture_=true;audio_fixture_profile_=true;panel_=std::make_unique<PanelState>(seed);
  JsonObject options;options.Insert(L"animations",JsonValue::CreateBooleanValue(false));options.Insert(L"replyBubbles",JsonValue::CreateBooleanValue(false));options.Insert(L"autoPopup",JsonValue::CreateBooleanValue(false));panel_->set_preview_cosmetics(options);panel_->set_panel(L"none");ownership_.change(dotty_preview::launch::Surface::native);
  Shared proof;audio_=std::make_unique<dotty_preview_audio::Binding>([&]{return backend(proof);},[]{return GetTickCount64();},dotty_reply_audio::ThreadHooks{[&]{if(blood_thread_enter()!=0)return false;++proof.enters;return true;},[&]{assert(blood_last_trap_code()==0);blood_thread_leave();++proof.leaves;}});
  auto safe=[&]{return !window_&&!web_&&!local_&&!popup_.hwnd()&&!visual_.presented()&&!official_visible_;};
  auto wait=[&](auto condition,uint64_t limit){auto end=GetTickCount64()+limit;while(!condition()&&GetTickCount64()<end){audio_tick(GetTickCount64());if(!safe())return false;Sleep(10);}return condition()&&safe();};
  auto finish=[&](int result){audio_->shutdown();if(!wait([&]{return audio_->joined();},3000))return 99;audio_.reset();return result;};
  dotty_reply_audio::Preferences prefs;prefs.revision=prefs.voice.revision=1;prefs.voice.engine=2;prefs.voice.language=0;prefs.voice.automatic=false;prefs.voice.read_button=true;prefs.sound=false;prefs.volume=30;
  if(!audio_->configure(prefs)||!safe())return finish(10);
  const std::wstring id=L"0123456789abcdef~abcdef01234567",url=L"https://chatgpt.com/dots/"+id;fixture_reply_source_=Source{123,url,true};controller_id_=123;selected_=SelectedRoute{id,url};
  if(!coordinator_.select(id,true)||!coordinator_.attach(123,L"hidden_audio_fixture_owner_abc123")||!coordinator_.navigation_complete(*fixture_reply_source_))return finish(11);attached_=true;
  auto observe=[&](std::wstring const& row,std::wstring const& text,bool busy){auto now=GetTickCount64();auto b=coordinator_.begin({Op::follow,false,true},source(),now);if(!b.command)return false;auto stamp=b.command->stamp;status_started(now);if(!coordinator_.dispatch(stamp,source())||!coordinator_.poll(stamp,source()))return false;
   auto json=std::wstring(LR"({"connected":true,"ready":true,"busy":)")+(busy?L"true":L"false")+LR"(,"draftPresent":false,"attachmentsPresent":false,"atLatest":true,"workingIndicator":false,"pendingUser":false,"callActive":false,"latestAssistant":{"id":)"+quote(row)+L",\"text\":"+quote(text)+LR"(},"latestUser":{"id":"fixture-user"},"languageCard":null,"imageId":null})";
   if(coordinator_.complete(stamp,source(),json,now)!=Finish::read)return false;audio_accept_status(now);synchronize_local();status_finished(now);return safe();};
  if(!observe(L"baseline",L"Previous synthetic",false)||!wait([&]{return proof.enters==1;},1000)||proof.sound_opens||proof.starts)return finish(12);
  // New native session is silent until the explicit synthetic accepted audio
  // preferences change. Genuine arrival before opt-in must not replay later.
  if(!observe(L"disabled",L"Disabled synthetic",false))return finish(25);auto silence=GetTickCount64()+950;while(GetTickCount64()<silence){audio_tick(GetTickCount64());if(!safe())return finish(26);Sleep(10);}if(proof.sound_opens||proof.starts)return finish(27);
  prefs.revision=prefs.voice.revision=2;prefs.voice.automatic=true;prefs.sound=true;proof.catalog_revision=2;if(!audio_->configure(prefs))return finish(28);
  if(!observe(L"disabled",L"Disabled synthetic",false))return finish(29);silence=GetTickCount64()+950;while(GetTickCount64()<silence){audio_tick(GetTickCount64());if(!safe())return finish(30);Sleep(10);}if(proof.sound_opens||proof.starts)return finish(31);
  if(!observe(L"first",L"Partial synthetic",true)||!wait([&]{return proof.sound_opens==1;},1000)||proof.starts)return finish(13);auto seq=panel_->reply_sequence();
  if(!observe(L"first",L"Final synthetic answer",false)||panel_->reply_sequence()!=seq||!wait([&]{return audio_->status().pending;},500)||status_interval()>1000||proof.starts)return finish(14);
  if(!wait([&]{return proof.speech_frames==100&&proof.drains==2&&!audio_->poll_needed();},3000)||proof.starts!=1||proof.speech_opens!=1||proof.sound_opens!=1||proof.catalogs!=1)return finish(15);
  if(!observe(L"first",L"Final synthetic answer",false)||panel_->reply_sequence()!=seq||status_interval()<2000)return finish(16);
  proof.hold=true;if(!observe(L"second",L"Cancellable synthetic answer",false)||!wait([&]{return proof.starts==2;},3000)||proof.sound_opens!=2||proof.speech_frames!=100)return finish(17);
  // Actual status-failure proof revocation stops exact active fake render.
  // Retained last status or local repaint cannot create new proof/read replay.
  status_failed(GetTickCount64());if(!wait([&]{return proof.cancels==1&&!audio_->poll_needed();},1500)||proof.speech_frames!=100||proof.speech_opens!=1)return finish(18);
  if(!observe(L"second",L"Cancellable synthetic answer",false))return finish(20);auto quiet=GetTickCount64()+950;while(GetTickCount64()<quiet){audio_tick(GetTickCount64());if(!safe())return finish(21);Sleep(10);}if(proof.starts!=2||proof.sound_opens!=2)return finish(22);
  if(!observe(L"third",L"Cancellable synthetic answer",false)||!wait([&]{return proof.starts==3;},3000)||proof.sound_opens!=3)return finish(23);
  // Exact actual PreviewHost navigation invalidation, no official controller.
  on_navigation();if(!wait([&]{return proof.cancels==2&&!audio_->poll_needed();},1500)||proof.speech_frames!=100||proof.speech_opens!=1||!panel_->snapshot().GetNamedString(L"reply").empty())return finish(24);
  coordinator_.lost(123,false);attached_=false;fixture_reply_source_.reset();selected_.reset();auto result=finish(0);if(result||proof.leaves!=1||!safe())return 19;
  std::cout<<"OK:actual Preview234 PanelState/status owner -> dedicated Blood thread -> composed fake audio backend; explicit opt-in/no old replay, arrivals once, stream debounce, active cadence, status failure/no replay, navigation cancel and exact thread drain; no HWND/browser/device\n";return 0;
 }
#endif
