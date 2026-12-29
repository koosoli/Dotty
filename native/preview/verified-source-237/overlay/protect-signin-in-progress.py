import pathlib
p=pathlib.Path('.')
def once(s,old,new):
 assert s.count(old)==1,(old[:90],s.count(old))
 return s.replace(old,new,1)
for name in ('preview-main.cpp','preview-main-revision-fixture.cpp'):
 f=p/name;s=f.read_text(encoding='utf-8-sig')
 s=once(s,'void service_auth_return(){if(!auth_return_.queued())return;', 'void service_auth_return(){if(!auth_return_.queued()||(auth_popup_&&auth_popup_->active()))return;')
 s=once(s,' void connect(bool admitted=false){if(!admitted&&!manual_connect_admit())return;stop_read_observer();',
 ''' bool preserve_signin_in_progress(){
  if(!web_||!official_visible_||!IsWindowVisible(window_))return false;
  auto current=source();bool popupActive=auth_popup_&&auth_popup_->active(),authPage=known_signin_source(current.actual_url);if(!popupActive&&!authPage)return false;
  // A repeated Connect while the actual official sign-in is open is NOT an
  // instruction to cancel OAuth, reload the form, or navigate to another Dot.
  // An expired visible setup may be renewed by a new explicit Connect on
  // the existing auth page only, without restarting the current page.
  if(!auth_scope_active()&&!popupActive&&authPage&&auth_setup_epoch_!=UINT64_MAX){
   ++auth_setup_epoch_;auth_setup_=true;auth_setup_deadline_=GetTickCount64()+900000;setup_selection_.clear();auth_return_.clear();auth_return_.observe(current_auth_return_scope(),selected_,current.actual_url,GetTickCount64());
  }
  if(authPage){navigation_.visible_auth_page(true);connection_diag_.observed(navigation_,true);if(panel_)panel_->set_login_required(true);synchronize_local();}
  notice(tr(L"Continue the official sign-in here. Dotty is waiting; sign-in has not been restarted.",L"Setze die offizielle Anmeldung hier fort. Dotty wartet; die Anmeldung wurde nicht neu gestartet."));refresh_controls();return true;
 }
 void connect(bool admitted=false){if(!admitted&&!manual_connect_admit())return;if(preserve_signin_in_progress())return;stop_read_observer();''')
 f.write_text(s,encoding='utf-8',newline='\n')
print('repeated Connect keeps actual visible official sign-in and active popup; deferred exact route fallback waits for popup drain')