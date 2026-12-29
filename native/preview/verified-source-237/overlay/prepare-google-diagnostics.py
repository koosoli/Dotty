import pathlib
p=pathlib.Path('.')
def once(s,old,new):
 assert s.count(old)==1,(old[:90],s.count(old));return s.replace(old,new,1)
def patch(n,fn):
 f=p/n;s=f.read_text(encoding='utf-8-sig');s=fn(s);f.write_text(s,encoding='utf-8',newline='\n')
def guidance(s):
 s=once(s,'#pragma once','#pragma once\n#include "navigation-diagnostic.hpp"')
 s=once(s,'uint32_t webError=0,http=0;bool signInRequired=false;', '''uint32_t webError=0,http=0;bool signInRequired=false;
 dotty_nav_diagnostic::Destination blockedDestination=dotty_nav_diagnostic::Destination::none;
 dotty_nav_diagnostic::Origin blockedOrigin=dotty_nav_diagnostic::Origin::none;
 dotty_nav_diagnostic::Provider blockedProvider=dotty_nav_diagnostic::Provider::none;
 void record_blocked(dotty_nav_diagnostic::Destination d,dotty_nav_diagnostic::Origin o,dotty_nav_diagnostic::Provider phase){if(d==dotty_nav_diagnostic::Destination::none||o==dotty_nav_diagnostic::Origin::none)return;blockedDestination=d;blockedOrigin=o;blockedProvider=phase;}
 void clear_blocked(){blockedDestination=dotty_nav_diagnostic::Destination::none;blockedOrigin=dotty_nav_diagnostic::Origin::none;blockedProvider=dotty_nav_diagnostic::Provider::none;}''')
 return s
patch('connection-guidance.hpp',guidance)
def heartbeat(s):
 s=once(s,'#include <windows.h>','#include "navigation-diagnostic.hpp"\n#include <windows.h>')
 s=once(s,'signInRequired{},knownAuthPage{};','signInRequired{},knownAuthPage{},blockedDestination{},blockedOrigin{},blockedProvider{},authProvider{};')
 s=once(s,'sizeof(Payload)==112','sizeof(Payload)==128')
 s=once(s,'sizeof(Wire)==120','sizeof(Wire)==136')
 s=once(s,'&&(!(p.flags&1u)||!p.signInRequired);','&&(!(p.flags&1u)||!p.signInRequired)&&p.blockedDestination<=dotty_nav_diagnostic::destination_max&&p.blockedOrigin<=dotty_nav_diagnostic::origin_max&&p.blockedProvider<=dotty_nav_diagnostic::provider_max&&p.authProvider<=dotty_nav_diagnostic::provider_max&&((p.blockedDestination==0)==(p.blockedOrigin==0))&&(!p.blockedDestination?p.blockedProvider==0:true)&&(!p.authProvider||p.knownAuthPage);')
 return s
patch('redacted-heartbeat.hpp',heartbeat)
patch('heartbeat-status.hpp',lambda s:once(s,'b("knownAuthPage",p->knownAuthPage!=0);out+=','b("knownAuthPage",p->knownAuthPage!=0);n("blockedDestination",p->blockedDestination);n("blockedOrigin",p->blockedOrigin);n("blockedProvider",p->blockedProvider);n("authProvider",p->authProvider);out+='))
def publication(s):
 s=once(s,'bool currentVisibleKnownAuthPage){','bool currentVisibleKnownAuthPage,dotty_nav_diagnostic::Provider currentProvider=dotty_nav_diagnostic::Provider::none){')
 s=once(s,'p.knownAuthPage=!trusted&&currentVisibleKnownAuthPage;','''p.knownAuthPage=!trusted&&currentVisibleKnownAuthPage;
 p.blockedDestination=uint32_t(n.blockedDestination);p.blockedOrigin=uint32_t(n.blockedOrigin);p.blockedProvider=uint32_t(n.blockedProvider);p.authProvider=p.knownAuthPage?uint32_t(currentProvider):0;''')
 return s
patch('heartbeat-publication.hpp',publication)
def popup(s):
 s=once(s,'#include "auth-popup-policy.hpp"','#include "auth-popup-policy.hpp"\n#include "navigation-diagnostic.hpp"')
 s=once(s,' std::function<void()> unavailable;',' std::function<void(dotty_nav_diagnostic::Destination,dotty_nav_diagnostic::Provider)> blocked;\n std::function<void()> unavailable;')
 old='bool ok=s&&s->on_thread()&&same_identity(sender,s->target_.Get())&&s->assigned_&&s->fresh()&&SUCCEEDED(e->get_Uri(&u));auto url=take(u);'
 new='''bool scoped=s&&s->on_thread()&&same_identity(sender,s->target_.Get())&&s->assigned_&&s->fresh();bool ok=scoped&&SUCCEEDED(e->get_Uri(&u))&&u;auto count=u?wcsnlen_s(u,8193):0;auto category=!ok?dotty_nav_diagnostic::Destination::uri_missing:count>8192?dotty_nav_diagnostic::Destination::length:dotty_nav_diagnostic::blocked(std::wstring_view(u,count));std::wstring url;if(ok&&count<=8192)url.assign(u,count);if(u)CoTaskMemFree(u);if(count>8192)ok=false;'''
 s=once(s,old,new)
 s=once(s,'if(!ok||!allowed(url)){e->put_Cancel(TRUE);if(s)s->close_requested_=true;}','if(!ok||!allowed(url)){e->put_Cancel(TRUE);if(s){if(scoped&&s->hooks_.blocked)s->hooks_.blocked(category,s->current_provider());s->close_requested_=true;}}')
 s=once(s,' bool active()const{return creating_||assigned_;}',''' bool active()const{return creating_||assigned_;}
 dotty_nav_diagnostic::Provider current_provider()const{if(!on_thread()||!assigned_||!fresh()||!hwnd_||!IsWindowVisible(hwnd_)||!target_)return dotty_nav_diagnostic::Provider::none;LPWSTR u=nullptr;if(FAILED(target_->get_Source(&u))||!u){if(u)CoTaskMemFree(u);return dotty_nav_diagnostic::Provider::none;}auto count=wcsnlen_s(u,8193);auto result=count<=8192?dotty_nav_diagnostic::provider(std::wstring_view(u,count)):dotty_nav_diagnostic::Provider::none;CoTaskMemFree(u);return result;}''')
 return s
patch('official-auth-popup.hpp',popup)
def host(s):
 s=once(s,'ConnectionDiagnostic connection_diag_;VisibleAuthReturn auth_return_;','ConnectionDiagnostic connection_diag_;VisibleAuthReturn auth_return_;dotty_nav_diagnostic::Provider last_auth_provider_=dotty_nav_diagnostic::Provider::none;')
 s=once(s,' const bool currentVisibleKnownAuthPage=official_visible_&&IsWindowVisible(window_)&&web_&&known_signin_source(view_source(web_.Get()));',' const auto currentProvider=current_auth_provider();const bool currentVisibleKnownAuthPage=currentProvider!=dotty_nav_diagnostic::Provider::none;')
 s=once(s,'now,currentVisibleKnownAuthPage));','now,currentVisibleKnownAuthPage,currentProvider));')
 s=once(s,' void create_auth_popup_adapter(){',''' dotty_nav_diagnostic::Provider current_auth_provider()const{using namespace dotty_nav_diagnostic;if(!official_visible_||!window_||!IsWindowVisible(window_))return Provider::none;if(auth_popup_){auto pop=auth_popup_->current_provider();if(pop!=Provider::none)return pop;}return web_?provider(view_source(web_.Get())):Provider::none;}
 bool google_signin_visible()const{return current_auth_provider()==dotty_nav_diagnostic::Provider::google;}
 void google_signin_notice(){notice(tr(L"Google sign-in is unavailable in WebView2. Choose another official sign-in method for the same account, if available.",L"Google-Anmeldung wird in WebView2 nicht unterst\\u00fctzt. Nutze eine andere offizielle Anmeldemethode desselben Kontos, falls verf\\u00fcgbar."));}
 void record_navigation_block(dotty_nav_diagnostic::Destination d,dotty_nav_diagnostic::Origin o,dotty_nav_diagnostic::Provider source){connection_diag_.record_blocked(d,o,source);}
 void observe_auth_provider(){auto phase=current_auth_provider();if(phase==last_auth_provider_)return;last_auth_provider_=phase;if(phase==dotty_nav_diagnostic::Provider::google)google_signin_notice();refresh_controls();}
 void create_auth_popup_adapter(){''')
 s=once(s,'  h.unavailable=[w]()','  h.blocked=[w](dotty_nav_diagnostic::Destination d,dotty_nav_diagnostic::Provider phase){if(auto self=w.lock();self&&self->auth_scope_active())self->record_navigation_block(d,dotty_nav_diagnostic::Origin::popup,phase);};\n  h.unavailable=[w]()')
 s=once(s,'if(FAILED(e->get_Uri(&p))||!p){self->navigation_.block(navigationId,NavigationFailure::policy);return e->put_Cancel(TRUE);}','if(FAILED(e->get_Uri(&p))||!p){if(p)CoTaskMemFree(p);self->record_navigation_block(dotty_nav_diagnostic::Destination::uri_missing,dotty_nav_diagnostic::Origin::main,self->current_auth_provider());self->navigation_.block(navigationId,NavigationFailure::policy);self->navigation_notice();return e->put_Cancel(TRUE);}')
 s=once(s,'if(length>8192){CoTaskMemFree(p);self->navigation_.block(navigationId,NavigationFailure::policy);return e->put_Cancel(TRUE);}','if(length>8192){CoTaskMemFree(p);self->record_navigation_block(dotty_nav_diagnostic::Destination::length,dotty_nav_diagnostic::Origin::main,self->current_auth_provider());self->navigation_.block(navigationId,NavigationFailure::policy);self->navigation_notice();return e->put_Cancel(TRUE);}')
 s=once(s,'if(!allowed_official_navigation(url,self->auth_scope_active())){self->navigation_.block','if(!allowed_official_navigation(url,self->auth_scope_active())){self->record_navigation_block(dotty_nav_diagnostic::blocked(url),dotty_nav_diagnostic::Origin::main,self->current_auth_provider());self->navigation_.block')
 # Existing known auth source guidance stays, with exact Google-specific
 # provider limitation; no new allowlist branch and no navigation from it.
 s=once(s,'notice(auth_scope_active()?tr(L"Official sign-in is open.','if(google_signin_visible())google_signin_notice();else notice(auth_scope_active()?tr(L"Official sign-in is open.')
 s=once(s,'notice(tr(L"Continue the official sign-in here. Dotty is waiting; sign-in has not been restarted.",','if(google_signin_visible())google_signin_notice();else notice(tr(L"Continue the official sign-in here. Dotty is waiting; sign-in has not been restarted.",')
 s=once(s,' void connect(bool admitted=false){',''' void use_other_signin_method(){
  // Only an explicit visible native setup button calls this. It is not a
  // fallback on a blocked URI or provider event; never parses a next query.
  if(!google_signin_visible()||!web_||!auth_scope_active()||!manual_connect_admit()||auth_setup_epoch_==UINT64_MAX)return;
  if(auth_popup_)auth_popup_->cancel();++auth_setup_epoch_;auth_setup_=true;auth_setup_deadline_=GetTickCount64()+900000;auth_return_.clear();setup_selection_.clear();connection_diag_.clear_blocked();navigation_.visible_auth_page(false);initial_local_=false;
  if(selected_)settings_.begin(selected_->id,SendMessageW(remember_,BM_GETCHECK,0,0)==BST_CHECKED,GetTickCount64());
  notice(tr(L"Opening the official sign-in choices for your existing account...",L"Offizielle Anmeldemethoden f\\u00fcr dein bestehendes Konto werden ge\\u00f6ffnet..."));
  if(FAILED(web_->Navigate(L"https://chatgpt.com/auth/login"))){navigation_.immediate_failure();navigation_notice();}
 }
 void connect(bool admitted=false){''')
 # A new explicit ordinary Connect starts a fresh diagnostic scope; repeated
 # auth-preserving Connect has already returned before this anchor.
 s=once(s,'++auth_setup_epoch_;auth_return_.clear();setup_selection_.clear();','++auth_setup_epoch_;connection_diag_.clear_blocked();auth_return_.clear();setup_selection_.clear();')
 s=once(s,'if(auth_popup_)auth_popup_->tick();if(local_)','if(auth_popup_)auth_popup_->tick();observe_auth_provider();if(local_)')
 # If source remains Google after a policy denial, expose limitation; fixed
 # redacted blocked category still retained by connection_diag.
 old=' void navigation_notice(){connection_diag_.observed(navigation_,official_visible_&&web_&&known_signin_source(view_source(web_.Get())));if(panel_){panel_->set_login_required(connection_diag_.signInRequired);synchronize_local();}'
 new=old+'if(google_signin_visible()){google_signin_notice();refresh_controls();return;}'
 s=once(s,old,new)
 s=once(s,'  const bool returnAfterSetup=auth_scope_active()&&!initial_local_;revoke_auth_scope();','  if(auth_popup_&&auth_popup_->active()){if(google_signin_visible())google_signin_notice();else notice(tr(L"Official sign-in is still open.",L"Die offizielle Anmeldung ist noch ge\\u00f6ffnet."));return;}\n  const bool returnAfterSetup=auth_scope_active()&&!initial_local_;revoke_auth_scope();')
 return s
for name in ('preview-main.cpp','preview-main-revision-fixture.cpp'):patch(name,host)
print('Bounded diagnostics and Google guidance exact 237 + staged v2; no allowlist expansion')