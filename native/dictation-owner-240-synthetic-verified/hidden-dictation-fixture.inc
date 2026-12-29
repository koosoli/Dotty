#ifdef DOTTY_PREVIEW_DICTATION_FIXTURE
 // Actual PreviewHost owner facts + async fake recognizer + exact Blood116
 // transcript/insert plan + one local draft-only delivery. No HWND/browser or
 // actual profile/device ever created. Synthetic fixture source only.
 int hiddenDictationFixture(std::wstring_view seed){
  namespace m=dotty_mic_host;namespace f=dotty_preview_dictation_fixture;using S=m::DictStatus;
  hidden_fixture_=true;panel_=std::make_unique<PanelState>(seed);panel_->set_panel(L"chat");ownership_.change(dotty_preview::launch::Surface::native);
  auto safe=[&]{return !window_&&!web_&&!local_&&!popup_.hwnd()&&!visual_.presented()&&!official_visible_;};
  const std::wstring id=L"0123456789abcdef~abcdef01234567",url=L"https://chatgpt.com/dots/"+id;fixture_reply_source_=Source{123,url,true};controller_id_=123;selected_=SelectedRoute{id,url};if(!coordinator_.select(id,true)||!coordinator_.attach(123,L"hidden_dictation_fixture_owner_abc123")||!coordinator_.navigation_complete(*fixture_reply_source_))return 2;attached_=true;
  m::official::Binding route{123,coordinator_.snapshot().generation,13,L"fixture-account",L"DottyOfficial",id,url};f::FakeStore store;const m::ConsentKey old_call{1,route.principal,route.profile,route.selected_id};store.rows.push_back({1,old_call,true});f::FakeBackend backend;
  uint64_t now=100,serial=0;m::DictContext ctx{21,1,1,22,1,now,1,true,true,true,true,true,true,true};m::LocalDictStamp stamp{7,8,1,21,1,1,22,1,m::LocalPanel::chat};m::U16 text=f::u16("prefix suffix");bool local_current=true;
  auto current=[&](m::LocalDictStamp const& s)->std::optional<m::DictContext>{if(!local_current||s!=stamp)return {};ctx.now=now;return ctx;};auto sample=[&](){ctx.now=now;return m::LocalDraftSample{stamp,++serial,now,m::Draft{ctx,text,6}};};
  dictation_=std::make_unique<dotty_preview_dictation::Binding>(store,backend,[&]{return now;},current);
  auto finish=[&](int result){for(unsigned i=0;i<1000&&!dictation_->shutdown();++i){++now;Sleep(1);}if(!dictation_->drained())return 99;dictation_.reset();return result;};
  if(!dictation_->bind(route,L"DottyLocalPreview",{1,true,false,true,1},21)||store.call_access||!safe()||reply_owner().dictating)return finish(3);
  const m::RecognizerSpec spec{f::u16("fixture-de"),f::u16("de-DE"),true};
  auto pump=[&](S goal){for(unsigned i=0;i<1000;++i){++now;if(dictation_->active())dictation_->publish(sample());auto out=dictation_->tick();if(!safe())return dotty_preview_dictation::Outcome{S::quarantine,{}};if(out.status==goal)return out;if(out.status==S::denied||out.status==S::unavailable||out.status==S::stopped||out.status==S::draft||out.status==S::quarantine||out.status==S::idle)return out;Sleep(1);}return dotty_preview_dictation::Outcome{S::quarantine,{}};};
  auto forged=stamp;++forged.request;if(dictation_->begin(sample(),{forged,1},spec).status!=S::denied||reply_owner().dictating)return finish(4);
  auto start=dictation_->begin(sample(),{stamp,2},spec);if(start.status!=S::ask_application||start.delivery||!reply_owner().dictating||backend.starts||store.call_access)return finish(5);const auto owner=dictation_->owner();if(dictation_->resolve(forged,owner,true,true,true).status!=S::denied)return finish(6);if(dictation_->resolve(stamp,owner,true,true,false).status!=S::denied)return finish(7);if(dictation_->resolve(stamp,owner,true,true,true).status!=S::pending||store.dict_saves!=1||store.call_access)return finish(8);
  auto o=pump(S::wait_os);if(o.status!=S::wait_os||o.delivery||backend.prepares!=1||backend.starts||!reply_owner().dictating)return finish(9);ctx.os=2;o=pump(S::listening);if(o.status!=S::listening||backend.starts!=1||!reply_owner().dictating)return finish(10);backend.emit=true;o=pump(S::hold);if(o.status!=S::hold||o.delivery||!dictation_->active()||!reply_owner().dictating)return finish(11);
  o=pump(S::draft);if(o.status!=S::draft||!o.delivery||o.delivery->stamp!=stamp||o.delivery->transcript!=f::u16("Hallo!")||backend.closes!=1||dictation_->active()||reply_owner().dictating||store.call_access||text!=f::u16("prefix suffix"))return finish(12);auto exact=m::insert_draft(text,6,o.delivery->transcript);if(!exact||exact->first!=f::u16("prefix Hallo! suffix")||exact->second!=13)return finish(13);m::wipe(exact->first);m::wipe(o.delivery->transcript);if(dictation_->tick().delivery)return finish(14);
  // Remembered local dictation scope gets no repeat app prompt. A malformed
  // actor transcript bypasses C adapter trim in this synthetic fault only;
  // Blood116 host revalidation must deny and close, never return a draft.
  ++stamp.request;++stamp.focus;++stamp.composer_revision;ctx.focus=stamp.focus;ctx.composer_revision=stamp.composer_revision;if(dictation_->begin(sample(),{stamp,3},spec).status!=S::pending)return finish(15);o=pump(S::listening);if(o.status!=S::listening)return finish(16);backend.malformed=true;o=pump(S::unavailable);if(o.status!=S::unavailable||o.delivery||!dictation_->drained()||reply_owner().dictating||store.call_access)return finish(17);
  // Navigation invalidates exact local dictation owner even when recognition
  // already returned valid result and is awaiting physical close. No delivery.
  ++stamp.request;++stamp.focus;++stamp.composer_revision;ctx.focus=stamp.focus;ctx.composer_revision=stamp.composer_revision;if(dictation_->begin(sample(),{stamp,4},spec).status!=S::pending)return finish(18);o=pump(S::listening);if(o.status!=S::listening)return finish(19);backend.emit=true;o=pump(S::hold);if(o.status!=S::hold||o.delivery||!reply_owner().dictating)return finish(20);local_current=false;on_navigation();o=pump(S::stopped);if(o.status!=S::stopped||o.delivery||!dictation_->drained()||reply_owner().dictating||store.call_access||store.dict_erases!=1)return finish(21);if(store.rows.size()!=1||store.rows[0].key!=old_call||!store.rows[0].approved)return finish(22);
  coordinator_.lost(123,false);attached_=false;fixture_reply_source_.reset();selected_.reset();auto result=finish(0);if(result||!safe())return 23;
  std::cout<<"OK:actual Preview240 dictation-only owner -> dedicated fake MTA actor -> exact Blood116 transcript/insert plan -> one unchanged local draft response; one-time consent/focus/route/invalid transcript/close gates, no call record, no HWND/browser/device or send\n";return 0;
 }
#endif
