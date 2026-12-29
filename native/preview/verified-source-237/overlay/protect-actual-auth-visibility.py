import pathlib
p=pathlib.Path('.')
def once(s,old,new):
 assert s.count(old)==1,(old[:90],s.count(old))
 return s.replace(old,new,1)
for name in ('preview-main.cpp','preview-main-revision-fixture.cpp'):
 f=p/name;s=f.read_text(encoding='utf-8-sig')
 s=once(s,'bool auth_scope_active()const{return dotty_preview::setup_scope_active(auth_setup_,official_visible_&&IsWindowVisible(window_),closing_,GetTickCount64(),auth_setup_deadline_);}',
 '''bool official_surface_visible()const{BOOL actual=FALSE;RECT bounds{};auto expected=setup_plan_.body.rect();return official_visible_&&window_&&IsWindowVisible(window_)&&!IsIconic(window_)&&setup_chrome_visible_&&setup_plan_.body.valid()&&controller_&&!ownership_.localWanted()&&!ownership_.nativeRequests()&&SUCCEEDED(controller_->get_IsVisible(&actual))&&actual!=FALSE&&SUCCEEDED(controller_->get_Bounds(&bounds))&&EqualRect(&bounds,&expected);}
 bool auth_scope_active()const{return dotty_preview::setup_scope_active(auth_setup_,official_surface_visible(),closing_,GetTickCount64(),auth_setup_deadline_);}''')
 s=once(s,'if(!official_visible_||!window_||!IsWindowVisible(window_))return Provider::none;','if(!official_surface_visible())return Provider::none;')
 s=once(s,'bool authPage=official_visible_&&IsWindowVisible(window_)&&known_signin_source(current.actual_url);','bool authPage=official_surface_visible()&&known_signin_source(current.actual_url);')
 assert s.count('official_visible_&&web_&&known_signin_source(view_source(web_.Get()))')==2;s=s.replace('official_visible_&&web_&&known_signin_source(view_source(web_.Get()))','official_surface_visible()&&web_&&known_signin_source(view_source(web_.Get()))')
 s=once(s,'self->official_visible_&&IsWindowVisible(self->window_)!=FALSE,self->auth_setup_epoch_','self->official_surface_visible(),self->auth_setup_epoch_')
 s=once(s,'official_visible_=show&&bool(controller_);if(controller_)controller_->put_IsVisible(official_visible_);','official_visible_=show&&bool(controller_);if(controller_&&!show)controller_->put_IsVisible(FALSE);')
 s=once(s,'if(!web_||!official_visible_||!IsWindowVisible(window_))return false;','if(!web_||!official_surface_visible())return false;')
 s=once(s,'if(preserve_signin_in_progress())return;stop_read_observer();','if(official_visible_&&controller_&&!official_surface_visible()){notice(tr(L"Enlarge the setup window to display the official page.",L"Vergr\\u00f6\\u00dfere das Einrichtungsfenster, damit die offizielle Seite sichtbar wird."));refresh_controls();return;}if(preserve_signin_in_progress())return;stop_read_observer();')
 s=once(s,'if(!allowed_official_navigation(url,self->auth_scope_active()))','if(!official_setup_navigation(url,self->auth_scope_active()))')
 # The existing hidden resume exact route is still allowed after proof;
 # explicit setup waits for actual current WebView presentation; successful
 # permission audit is not treated as a timeout while waiting for resize.
 s=once(s,'if(official_permission_fault_||(official_deny_deadline_&&GetTickCount64()>=official_deny_deadline_))','if(official_nav_pending_&&official_deny_&&official_deny_->ready_for_navigation())official_deny_deadline_=0;if(official_permission_fault_||(official_deny_deadline_&&GetTickCount64()>=official_deny_deadline_))')
 s=once(s,'if(official_nav_pending_&&official_deny_&&official_deny_->ready_for_navigation()){official_nav_pending_','if(official_nav_pending_&&official_deny_&&official_deny_->ready_for_navigation()&&(startup_resume_.active()||official_surface_visible())){official_nav_pending_')
 # Hidden synthetic Google layout toggle is not actual visible auth authority.
 s=once(s,'setup_fixture_google_=true;setup_advanced_=false;layout();auto help=setup_plan_;','setup_fixture_google_=true;setup_advanced_=false;layout();if(official_surface_visible()||auth_scope_active()||google_signin_visible())return 18;auto help=setup_plan_;')
 f.write_text(s,encoding='utf-8',newline='\n')
f=p/'connection-guidance.hpp';s=f.read_text(encoding='utf-8')
s=once(s,'struct ConnectionDiagnostic {','inline bool official_setup_navigation(std::wstring_view url,bool actualVisibleScope){return allowed_official_navigation(url,actualVisibleScope)&&(actualVisibleScope||!known_signin_source(url));}\nstruct ConnectionDiagnostic {')
f.write_text(s,encoding='utf-8',newline='\n')
f=p/'navigation-diagnostic-fixture.cpp';s=f.read_text(encoding='utf-8')
s=once(s,'assert(!allowed_official_navigation(L"https://accounts.youtube.com/accounts/CheckConnection?synthetic=1",true));','assert(!allowed_official_navigation(L"https://accounts.youtube.com/accounts/CheckConnection?synthetic=1",true));assert(!official_setup_navigation(L"https://chatgpt.com/auth/login?next=synthetic",false));assert(official_setup_navigation(L"https://chatgpt.com/auth/login?next=synthetic",true));assert(official_setup_navigation(L"https://chatgpt.com/dots/0123456789abcdef~abcdef01234567",false));assert(!official_setup_navigation(L"https://accounts.google.com/v3/signin/identifier",false));')
f.write_text(s,encoding='utf-8',newline='\n')
print('Actual owned official body+controller visibility gates auth, hidden auth route denied, explicit setup waits for actual presentation')