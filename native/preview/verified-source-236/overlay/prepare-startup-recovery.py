import pathlib
p=pathlib.Path('.')
def once(s,old,new):
    assert s.count(old)==1,(old[:150],s.count(old))
    return s.replace(old,new,1)
def patch(n,fn):
    f=p/n;s=f.read_text(encoding='utf-8-sig');s=fn(s);f.write_text(s,encoding='utf-8',newline='\n')
def startup(s):
    s=once(s,' bool active()const{return bool(route_);}',' bool active()const{return bool(route_);}\n bool cancel_for_manual(){if(!active())return false;fail(ResumeFailure::none);return true;}')
    s=once(s,' bool verify(std::wstring_view actual',' std::optional<ResumeFailure> check_source(std::wstring_view actual,uint64_t now)const{if(!active())return{};if(expired(now))return ResumeFailure::timeout;if(!allows(actual))return redirect(actual);return{};}\n bool verify(std::wstring_view actual')
    return s
patch('startup-reconnect.hpp',startup)
patch('coordinator.cpp',lambda s:once(s,' Snapshot snapshot()const{',' bool bound_source(Source const& s)const{return source_matches(s);}\n Snapshot snapshot()const{'))
patch('navigation-status.hpp',lambda s:once(s,' bool retryable()const{',' bool pending()const{return pending_;}\n bool retryable()const{'))
def host(s):
    s=once(s,' uint64_t next_status_=0,controller_id_=0;',' uint64_t next_status_=0,controller_id_=0,official_create_epoch_=0;')
    s=once(s,'EnableWindow(connect_,!creating_&&!active_&&!official_nav_pending_);','EnableWindow(connect_,!closing_&&!approval_request_&&!coordinator_.snapshot().review_required&&(!active_||preemptible_status_read())&&((!creating_&&!official_nav_pending_)||startup_resume_.active()||resume_shutdown_));')
    s=once(s,' void bind_navigation(){if(closing_||!attached_)return;',''' bool guard_resume_source(std::wstring_view actual){auto why=startup_resume_.check_source(actual,GetTickCount64());if(!why)return true;if(*why==ResumeFailure::route_mismatch)navigation_.missing_route();fail_startup_resume(*why);return false;}
 void bind_navigation(){if(closing_||!attached_||resume_shutdown_)return;auto current=source();if(!guard_resume_source(current.actual_url))return;''')
    s=once(s,'auto ok=coordinator_.navigation_complete(source());if(ok){','if(coordinator_.bound_source(current)){refresh_controls();return;}auto ok=coordinator_.navigation_complete(current);if(ok){')
    s=once(s,' void shutdown_controller(bool crash){setup_selection_.clear();if(startup_resume_.active())startup_resume_.fail(ResumeFailure::unavailable);',' void shutdown_controller(bool crash){if(official_create_epoch_!=UINT64_MAX)++official_create_epoch_;setup_selection_.clear();if(startup_resume_.active()){connection_diag_.failed_resume(ResumeFailure::unavailable,navigation_);startup_resume_.fail(ResumeFailure::unavailable);if(panel_)panel_->set_login_required(false);}')
    old='if(SUCCEEDED(e->get_IsNewDocument(&new_doc))&&!new_doc){self->on_navigation();self->bind_navigation();}'
    new='''if(SUCCEEDED(e->get_IsNewDocument(&new_doc))&&!new_doc&&!self->resume_shutdown_){auto current=self->source();if(!self->guard_resume_source(current.actual_url)){self->on_navigation();return S_OK;}if(self->coordinator_.bound_source(current))return S_OK;if(self->navigation_.pending()&&!self->coordinator_.snapshot().connected)return S_OK;self->on_navigation();self->bind_navigation();}'''
    s=once(s,old,new)
    # A same-document mismatch can occur while an exact prior read is active;
    # invalidating on_navigation revokes it; the deferred shutdown retains failure.
    s=once(s,' void open_controller(){\n  if(creating_||closing_)return;auto path=user_data_folder();if(!path){notice(L"Could not initialize separate preview profile.");return;}creating_=true;',
      ''' void official_init_failed(std::wstring const& message){creating_=false;if(startup_resume_.active())fail_startup_resume(ResumeFailure::unavailable);else notice(message);refresh_controls();}
 void open_controller(){
  if(creating_||closing_||official_create_epoch_==UINT64_MAX)return;auto path=user_data_folder();if(!path){official_init_failed(L"Could not initialize separate preview profile.");return;}auto createEpoch=++official_create_epoch_;creating_=true;''')
    s=once(s,'[w](HRESULT hr,ICoreWebView2Environment* e)->HRESULT{if(auto self=w.lock()){if(self->closing_)return S_OK;if(FAILED(hr)||!e){self->creating_=false;self->refresh_controls();self->notice(L"Installed WebView2 runtime unavailable.");return S_OK;}',
       '[w,createEpoch](HRESULT hr,ICoreWebView2Environment* e)->HRESULT{if(auto self=w.lock()){if(self->closing_||!self->creating_||self->official_create_epoch_!=createEpoch)return S_OK;if(FAILED(hr)||!e){self->official_init_failed(L"Installed WebView2 runtime unavailable.");return S_OK;}')
    s=once(s,'[w](HRESULT h,ICoreWebView2Controller* v)->HRESULT{if(auto host=w.lock()){if(host->closing_){if(v)v->Close();return S_OK;}if(FAILED(h)||!v){host->creating_=false;host->refresh_controls();host->notice(L"WebView2 controller creation failed.");return S_OK;}host->attach_controller(v);}return S_OK;}',
       '[w,createEpoch](HRESULT h,ICoreWebView2Controller* v)->HRESULT{if(auto host=w.lock()){if(host->closing_||!host->creating_||host->official_create_epoch_!=createEpoch){if(v)v->Close();return S_OK;}if(FAILED(h)||!v){host->official_init_failed(L"WebView2 controller creation failed.");return S_OK;}host->attach_controller(v);}else if(v)v->Close();return S_OK;}')
    s=once(s,'self->creating_=false;self->refresh_controls();self->notice(L"WebView2 controller initialization failed.");','self->official_init_failed(L"WebView2 controller initialization failed.");')
    s=once(s,'creating_=false;refresh_controls();notice(L"WebView2 environment initialization failed.");','official_init_failed(L"WebView2 environment initialization failed.");')
    s=once(s,' void connect(){if(startup_resume_.active()||resume_shutdown_)return;abort_observer_install();if(creating_||active_||official_nav_pending_||auth_setup_epoch_==UINT64_MAX)return;',
      ''' bool manual_connect_admit(){if(closing_||confirming_||approval_request_||coordinator_.snapshot().review_required||auth_setup_epoch_==UINT64_MAX)return false;
  abort_observer_install();if(active_&&!preempt_status_read())return false;
  if(resume_shutdown_){resume_shutdown_=false;shutdown_controller(false);}
  startup_resume_.cancel_for_manual();return true;
 }
 void connect(bool admitted=false){if(!admitted&&!manual_connect_admit())return;''')
    s=once(s,'auto pasted=get_text(route_,550);std::optional<SelectedRoute> r;','''auto pasted=get_text(route_,550);std::optional<SelectedRoute> r;
  // Explicit manual takeover while the same hidden controller is creating or
  // its mandatory permission audit is outstanding. Do not start a second
  // controller; the existing callback now presents visible setup.
  if(creating_||official_nav_pending_){if(selected_)settings_.begin(selected_->id,SendMessageW(remember_,BM_GETCHECK,0,0)==BST_CHECKED,GetTickCount64());show_official(true);notice(tr(L"Opening official Dot setup...",L"Offizielle Dot-Einrichtung wird ge\\u00f6ffnet..."));return;}
  bool retryRemembered=selected_&&(navigation_.retryable()||connection_diag_.resume!=ResumeFailure::none||!coordinator_.snapshot().connected);''')
    s=once(s,'if(!r&&selected_&&navigation_.retryable()&&pasted==selected_->url)','if(!r&&retryRemembered&&pasted==selected_->url)')
    s=once(s,'const bool retrySame=selected_&&navigation_.retryable()&&r->id==selected_->id;','const bool retrySame=retryRemembered&&r->id==selected_->id;')
    s=once(s,'else open_controller();return;}\n  const bool retrySame','else {show_official(true);open_controller();}return;}\n  const bool retrySame')
    s=once(s,'else open_controller();\n }\n static bool is_status_read','else {show_official(true);open_controller();}\n }\n static bool is_status_read')
    s=once(s,'''case LocalOp::connect_official:if(startup_resume_.active()||resume_shutdown_){deny(tr(L"Checking your remembered Dot. Please wait a moment.",L"Dein gemerkter Dot wird gepr\\u00fcft. Bitte kurz warten."));break;}if(panel_->panel()==L"chat"&&!active_){local_reply(*req,dotty_local::result(true,L"Opening official Dot selection"));show_official(true);connect();}else deny(L"Connect unavailable in current panel");break;''',
      '''case LocalOp::connect_official:if(panel_->panel()==L"chat"&&manual_connect_admit()){local_reply(*req,dotty_local::result(true,L"Opening official Dot selection"));connect(true);}else deny(tr(L"Finish the current protected action before connecting.",L"Zuerst die aktuelle gesch\\u00fctzte Aktion abschlie\\u00dfen."));break;''')
    s=once(s,'''case LocalOp::official:if(startup_resume_.active()||resume_shutdown_){deny(tr(L"Checking your remembered Dot. Please wait a moment.",L"Dein gemerkter Dot wird gepr\\u00fcft. Bitte kurz warten."));break;}local_reply(*req,dotty_local::result(true,L"Official view"));show_official(true);break;''',
      '''case LocalOp::official:if(startup_resume_.active()||resume_shutdown_){if(!manual_connect_admit()){deny(tr(L"Finish the current protected action before connecting.",L"Zuerst die aktuelle gesch\\u00fctzte Aktion abschlie\\u00dfen."));break;}local_reply(*req,dotty_local::result(true,L"Opening official Dot selection"));connect(true);break;}local_reply(*req,dotty_local::result(true,L"Official view"));show_official(true);break;''')
    s=once(s,'int run(HINSTANCE i,bool resumeRemembered=false){','int run(HINSTANCE i,bool resumeRemembered=false,bool explicitSetup=false){')
    s=once(s,'collapse();resume_remembered_route(resumeRemembered);','collapse();if(explicitSetup)connect();else resume_remembered_route(resumeRemembered);')
    s=once(s,'bool resume=argc==3&&std::wstring_view(argv[1])==L"--preview"&&std::wstring_view(argv[2])==L"--resume-remembered";std::wstring mode=argc==2||resume?argv[1]:L"";',
        'bool resume=argc==3&&std::wstring_view(argv[1])==L"--preview"&&std::wstring_view(argv[2])==L"--resume-remembered";bool setup=argc==3&&std::wstring_view(argv[1])==L"--preview"&&std::wstring_view(argv[2])==L"--setup";std::wstring mode=argc==2||resume||setup?argv[1]:L"";')
    s=once(s,'result=app->run(i,resume);','result=app->run(i,resume,setup);')
    return s
for n in ('preview-main.cpp','preview-main-revision-fixture.cpp'):patch(n,host)
def fixture(s):
    anchor='attached_=true;initial_local_=true;\n  auto prefs='
    return once(s,anchor,'''attached_=true;initial_local_=true;
  // Real production manual admission cancels only the exact pending read;
  // duplicate bind on an already-bound exact current route is idempotent.
  auto genBefore=coordinator_.snapshot().generation;
  if(!startup_resume_.arm(std::optional<wstring>(fixture_url),true,GetTickCount64()))return 151;
  bind_navigation();if(coordinator_.snapshot().generation!=genBefore||!coordinator_.bound_source(source())||navigation_.failure()!=NavigationFailure::none)return 152;
  auto startupRead=coordinator_.begin({Op::follow,false,true},source(),GetTickCount64());if(!startupRead.command)return 153;
  active_=startupRead.command->stamp;if(!coordinator_.dispatch(*active_,source())||!manual_connect_admit()||active_||startup_resume_.active()||coordinator_.snapshot().review_required||!safe())return 154;
  if(startup_resume_.arm(std::optional<wstring>(fixture_url),true,GetTickCount64()))return 155;
  std::wcout<<L"PASS explicit Connect cancels exact hidden startup read; duplicate bind idempotent; no automatic retry or visible/account action\\n";
  auto prefs=''')
patch('preview-main-revision-fixture.cpp',fixture)
def late(s):
    anchor='  coordinator_.lost(123,false);attached_=false;fixture_reply_source_.reset();selected_.reset();'
    return once(s,anchor,'''  // Fresh synthetic lease at teardown: a same-document chooser mismatch is
  // classified without waiting 90s, no authentication inferred from chooser.
  startup_resume_=StartupReconnect{};if(!startup_resume_.arm(std::optional<wstring>(fixture_url),true,GetTickCount64()))return 156;
  if(guard_resume_source(L"https://chatgpt.com/dots")||!resume_shutdown_||startup_resume_.failure()!=ResumeFailure::route_mismatch||connection_diag_.signInRequired||!safe())return 157;
  resume_shutdown_=false;startup_resume_=StartupReconnect{};if(!startup_resume_.arm(std::optional<wstring>(fixture_url),true,GetTickCount64()))return 158;
  if(guard_resume_source(L"https://chatgpt.com/auth/login")||!resume_shutdown_||startup_resume_.failure()!=ResumeFailure::sign_in_required||!connection_diag_.signInRequired||!safe())return 159;
  resume_shutdown_=false;std::wcout<<L"PASS same-document hidden resume mismatch/auth classified immediately, chooser is not sign-in proof\\n";
  coordinator_.lost(123,false);attached_=false;fixture_reply_source_.reset();selected_.reset();''')
patch('preview-main-revision-fixture.cpp',late)
for n in ('preview-state.json','preview-state-generic.json'):
    patch(n,lambda s:once(s,'0.14.0-preview.2.3.5','0.14.0-preview.2.3.6'))
print('236 isolated startup recovery, exact existing source anchors applied')