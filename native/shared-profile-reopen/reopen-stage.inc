
  // Everyday collapsed mode: keep the exact live synthetic observer, but
  // release local InPrivate WebView controller and owner. No visible window.
  auto old_owner=local_owner;auto old_generation=local_generation;
  auto remote_cookie=cookie_manager(web.Get());
  {auto local_cookie=cookie_manager(local_web.Get());
   require(read_cookie(remote_cookie.Get()).empty()&&read_cookie(local_cookie.Get()).empty(),"reopen precondition cookies");
   write_cookie(remote_cookie.Get(),L"remote-continuity-only");write_cookie(local_cookie.Get(),L"local-ephemeral-only");
   require(read_cookie(remote_cookie.Get())==L"remote-continuity-only"&&read_cookie(local_cookie.Get())==L"local-ephemeral-only","reopen seed cookie isolation");
  }
  local_bridge.invalidate();panel.set_panel(L"none");
  require(SUCCEEDED(local_ctx_rx->remove_DevToolsProtocolEventReceived(lctx)),"detach local CDP context");
  local_ctx_rx.Reset();local_contexts.clear();
  require(SUCCEEDED(local_web->remove_NavigationStarting(ln))&&SUCCEEDED(local_web->remove_NavigationCompleted(lc))&&
          SUCCEEDED(local_web->remove_WebResourceRequested(lr))&&SUCCEEDED(local_web->RemoveWebResourceRequestedFilter(L"*",COREWEBVIEW2_WEB_RESOURCE_CONTEXT_ALL))&&
          SUCCEEDED(local_web->remove_WebMessageReceived(lm))&&SUCCEEDED(local_web->remove_NewWindowRequested(lp))&&
          SUCCEEDED(local_web->remove_PermissionRequested(lperm)),"detach closed local owner event handlers");
  require(SUCCEEDED(local_ctl->Close()),"close local controller");
  local_settings.Reset();local3.Reset();local_web.Reset();local_ctl.Reset();local_options.Reset();
  require(DestroyWindow(local_hwnd),"destroy closed hidden local HWND");local_hwnd=nullptr;local_window=nullptr;
  require(!local_web&&!local_ctl&&local_bridge.queued()==0&&!local_bridge.matches({local_id,LocalOrigin,LocalOrigin,true}),"old local owner still reachable");
  UINT32 surviving_pid=0;require(SUCCEEDED(web->get_BrowserProcessId(&surviving_pid))&&surviving_pid==remote_pid,"remote observer browser lost after local close");
  require(read_cookie(remote_cookie.Get())==L"remote-continuity-only","remote cookie lost after local close");
  auto before_remote_only=accepted_signals;
  require(SUCCEEDED(execute(web.Get(),L"document.querySelector('[data-message-id=answer-1] .message-text').textContent='Synthetic remote-only observer update'").hr),"remote-only mutation");
  require(wait_for([&]{return accepted_signals>before_remote_only;},5000),"remote-only observer marker lost");
  auto quiet_until=GetTickCount64()+700;
  require(wait_for([&]{return GetTickCount64()>=quiet_until;},1200)&&accepted_signals==before_remote_only+1,"duplicate remote-only observer marker");
  run({Op::status});
  require(execute(web.Get(),L"window.__fixtureSends").raw==L"1"&&execute(web.Get(),L"window.__fixtureChoices").raw==L"1","remote-only duplicate command");
  std::cout<<"REMOTE_ONLY_OBSERVER_OK"<<std::endl;
  std::cout<<"MEASURE_REMOTE "<<remote_pid<<" "<<remote_pid<<std::endl;measure_hold();

  // Reopen same named private local profile explicitly, fresh immutable owner
  // and generation, no old UI/message callbacks/permissions carried forward.
  local_hwnd=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,L"STATIC",L"Hidden reopened Dotty UI fixture only",WS_POPUP,0,0,550,750,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
  require(local_hwnd&&!IsWindowVisible(local_hwnd),"reopened local HWND hidden");local_window=local_hwnd;
  ready=false;result=E_PENDING;
  require(SUCCEEDED(env10->CreateCoreWebView2ControllerOptions(&local_options))&&local_options&&
   SUCCEEDED(local_options->put_ProfileName(L"DottyFixtureLocal"))&&SUCCEEDED(local_options->put_IsInPrivateModeEnabled(TRUE)),"reopened profile options");
  require(SUCCEEDED(env10->CreateCoreWebView2ControllerWithOptions(local_hwnd,local_options.Get(),local_ctlcb.Get())),"reopened local controller request");
  require(wait_for([&]{return ready;},25000)&&SUCCEEDED(result)&&local_ctl,"reopened local controller");
  require(SUCCEEDED(local_ctl->put_IsVisible(FALSE))&&SUCCEEDED(local_ctl->put_Bounds(local_bounds))&&SUCCEEDED(local_ctl->get_CoreWebView2(&local_web))&&local_web,"reopened local controller hidden");
  require(SUCCEEDED(local_web->get_Settings(&local_settings))&&local_settings&&SUCCEEDED(local_settings->put_AreHostObjectsAllowed(FALSE))&&
   SUCCEEDED(local_settings->put_IsWebMessageEnabled(TRUE))&&SUCCEEDED(local_settings->put_AreDevToolsEnabled(FALSE)),"reopened local message boundary");
  require(SUCCEEDED(local_web.As(&local3))&&local3&&SUCCEEDED(local3->SetVirtualHostNameToFolderMapping(L"dotty-ui.invalid",assets.c_str(),COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_DENY_CORS)),"reopened local asset mapping");
  auto reopened_profile=get_profile(local_web.Get(),L"DottyFixtureLocal",true);
  auto remote_profile=get_profile(web.Get(),L"DottyFixtureRemote",false);
  require(profile_path(reopened_profile.Get())!=profile_path(remote_profile.Get()),"reopened profile overlaps remote");
  reopened_profile.Reset();remote_profile.Reset();
  {auto local_cookie=cookie_manager(local_web.Get());
   require(read_cookie(remote_cookie.Get())==L"remote-continuity-only","remote cookie lost across local reopen");
   require(read_cookie(local_cookie.Get()).empty(),"closed private local cookie persisted into reopen");
  }
  require(SUCCEEDED(remote_cookie->DeleteCookiesWithDomainAndPath(cookie_name,cookie_domain,L"/"))&&
   wait_for([&]{return read_cookie(remote_cookie.Get()).empty();},4000),"reopen synthetic remote cleanup");remote_cookie.Reset();
  local_id=3;local_generation=2;local_owner=old_owner+L"_r2";
  require(local_bridge.bind(local_id,local_owner,local_generation),"reopened owner binding");
  local_nav_pending=true;local_complete=false;local_success=false;
  require(SUCCEEDED(local_web->add_NavigationStarting(local_nav.Get(),&ln))&&SUCCEEDED(local_web->add_NavigationCompleted(local_done.Get(),&lc))&&
          SUCCEEDED(local_web->AddWebResourceRequestedFilter(L"*",COREWEBVIEW2_WEB_RESOURCE_CONTEXT_ALL))&&SUCCEEDED(local_web->add_WebResourceRequested(local_resource.Get(),&lr))&&
          SUCCEEDED(local_web->add_WebMessageReceived(local_msg.Get(),&lm))&&SUCCEEDED(local_web->add_NewWindowRequested(pop.Get(),&lp))&&SUCCEEDED(local_web->add_PermissionRequested(perm.Get(),&lperm)),"reopened resource/event restrictions");
  shim=bootstrap(local_owner,local_generation);require(bool(shim),"reopened facade");shim_ready=false;shim_result=E_PENDING;
  require(SUCCEEDED(local_web->AddScriptToExecuteOnDocumentCreated(shim->c_str(),shimcb.Get()))&&wait_for([&]{return shim_ready;})&&SUCCEEDED(shim_result),"reopened immutable shim injection");
  panel.set_panel(L"chat");panel.synchronize(coordinator);
  require(SUCCEEDED(local_web->Navigate(LocalOrigin))&&wait_for([&]{return local_complete;})&&local_success&&source(local_web.Get())==LocalOrigin,"reopened local exact source failed");
  require(wait_ui([&]{return local_exec(L"document.body.dataset.panel==='chat'&&Object.isFrozen(window.dotty)&&Object.getOwnPropertyDescriptor(window,'dotty').writable===false&&Object.getOwnPropertyDescriptor(window,'dotty').configurable===false").raw==L"true";}),"reopened local facade/state");
  auto denied_old=local_denied;
  wstring old_wire=L"{\"v\":1,\"owner\":"+quote(old_owner)+L",\"generation\":"+std::to_wstring(old_generation)+L",\"id\":4294967293,\"op\":\"send\",\"args\":{\"text\":\"stale owner must not send\",\"mode\":\"chat\"}}";
  local_exec(L"chrome.webview.postMessage("+quote(old_wire)+L")");
  require(wait_ui([&]{return local_denied>denied_old;})&&execute(web.Get(),L"window.__fixtureSends").raw==L"1","stale owner accepted after reopen");
  require(local_bridge.arm(local_source(),Permit::history,GetTickCount64(),true),"reopened history permit");
  require(local_exec(L"document.querySelector('#chat-history').click();true").raw==L"true","reopened history click");
  require(wait_ui([&]{return local_exec(L"document.body.dataset.panel==='history'&&document.querySelector('#history-messages').innerText.includes('Synthetic remote-only observer update')").raw==L"true";}),"reopened local history missing remote-only update");
  require(execute(web.Get(),L"window.__fixtureSends").raw==L"1"&&execute(web.Get(),L"window.__fixtureChoices").raw==L"1","reopen duplicate command");
  require(SUCCEEDED(local_web->get_BrowserProcessId(&local_pid))&&local_pid==remote_pid,"reopened local browser changed");
  std::cout<<"REOPEN_OWNER_COOKIE_OK"<<std::endl;
  std::cout<<"MEASURE_REOPEN "<<remote_pid<<" "<<local_pid<<std::endl;measure_hold();
