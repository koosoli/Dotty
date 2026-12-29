import pathlib
p=pathlib.Path('.').resolve()
def once(s,old,new):
 assert s.count(old)==1,(old[:90],s.count(old));return s.replace(old,new,1)
f=p/'local-panel.cpp'; s=f.read_text(encoding='utf-8-sig');s=once(s,' uint32_t reply_sequence()const{return reply_lifecycle_.sequence();}', ''' // Privileged owner-only current reply; never exposed through local IPC.
 dotty_reply::ReplyLifecycle const& audio_lifecycle()const{return reply_lifecycle_;}
 bool set_audio_state(bool speaking,std::wstring_view status){if(state_.GetNamedBoolean(L"localSpeaking",false)==speaking&&state_.GetNamedString(L"readAloudStatus",L"")==status)return false;state_.Insert(L"localSpeaking",JsonValue::CreateBooleanValue(speaking));state_.Insert(L"readAloudStatus",JsonValue::CreateStringValue(hstring(status)));return true;}
 uint32_t reply_sequence()const{return reply_lifecycle_.sequence();}''');f.write_text(s,encoding='utf-8')
methods='''
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
 dotty_preview_audio::RemoteScope audio_remote_scope()const{auto snap=coordinator_.snapshot();auto st=coordinator_.last_status();bool named=official_deny_&&official_deny_->ready_for_navigation();
#ifdef DOTTY_PREVIEW_AUDIO_FIXTURE
  named|=hidden_test_mode()&&audio_fixture_profile_;
#endif
  return {controller_id_,snap.generation,exact(),named,bool(st&&snap.connected&&st->connected),auth_setup_,snap.review_required};}
 dotty_preview_audio::LocalScope audio_local_scope()const{const bool visible=local_owner_visible()&&!layout_dirty_&&!layout_pending_&&!pet_preparing_&&!official_visible_;auto name=panel_?panel_->panel():L"none";const auto hwnd=popup_.hwnd();return {visible?local_session_:0,visible&&local_?local_->boundary().generation():0,visible,visible,visible&&!hidden_test_mode()&&hwnd&&GetForegroundWindow()==hwnd,name==L"reply"||name==L"peek",name==L"settings"};}
 dotty_preview_audio::Facts audio_facts()const{auto own=reply_owner();if(!panel_)return {false,false,false,false,false,false,closing_,own.modal};auto st=panel_->snapshot();return {st.GetNamedBoolean(L"busy",false)||own.sending,own.calling,own.dictating,st.GetNamedBoolean(L"sleeping",false),st.GetNamedBoolean(L"replyDemo",false),st.GetNamedBoolean(L"replyHint",false),closing_,own.modal};}
 // Only called by exact successful status/follow completion BEFORE render_status
 // consumes authoritative arrival. Timer/repaint NEVER renew this proof.
 void audio_accept_status(uint64_t now){if(audio_)audio_->accepted(audio_remote_scope(),now);}
 void audio_invalidate(){if(audio_)audio_->invalidate();}
 void audio_observe(dotty_reply::Outcome outcome,uint64_t now){if(audio_&&panel_)audio_->observe(audio_remote_scope(),audio_local_scope(),audio_facts(),panel_->audio_lifecycle(),outcome,now);}
 void audio_tick(uint64_t now){if(!audio_)return;audio_->check(audio_remote_scope(),now);if(audio_->poll_needed()&&exact()){auto due=dotty_receive::due_after(now,1000);if(!next_status_||next_status_>due)next_status_=due;}if(!panel_)return;auto a=audio_->status();const wchar_t* text=a.fault?tr(L"Voice unavailable.",L"Stimme nicht verf\\u00fcgbar."):a.official_pending?tr(L"Official Read Aloud requested.",L"Offizielles Vorlesen angefragt."):a.local_speaking?tr(L"Reading locally...",L"Lokale Wiedergabe..."):L"";if(panel_->set_audio_state(a.local_speaking,text))synchronize_local();}
#endif
'''
for name in ['preview-main.cpp','preview-main-revision-fixture.cpp']:
 f=p/name;s=f.read_text(encoding='utf-8-sig')
 s=once(s,'#include "official-auth-popup.hpp"','#include "official-auth-popup.hpp"\n#ifdef DOTTY_PREVIEW_AUDIO_OWNER\n#include "preview-audio-binding.hpp"\n#endif\n#ifdef DOTTY_PREVIEW_AUDIO_FIXTURE\n#include "preview-audio-fixture-fake.hpp"\n#endif')
 s=once(s,' uint64_t next_status_=0,controller_id_=0;', ''' uint64_t next_status_=0,controller_id_=0;
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
 // Null in every production/default build: no actual audio factory activation.
 std::unique_ptr<dotty_preview_audio::Binding> audio_;bool audio_close_pending_{},audio_quit_approved_{};
#endif
#ifdef DOTTY_PREVIEW_AUDIO_FIXTURE
 bool audio_fixture_profile_{};
#endif''')
 s=once(s,' void synchronize_local(){if(panel_){auto now=GetTickCount64();auto oldImage=panel_->current_image();auto outcome=panel_->synchronize(coordinator_,reply_owner(),now);if(outcome.invalidateMedia)image_delivery_.invalidate();',methods+''' void synchronize_local(){if(panel_){auto now=GetTickCount64();auto oldImage=panel_->current_image();auto outcome=panel_->synchronize(coordinator_,reply_owner(),now);if(outcome.invalidateMedia)image_delivery_.invalidate();
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
  audio_observe(outcome,now);
#endif''')
 s=once(s,' void on_navigation(){stop_read_observer();',''' void on_navigation(){
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
  audio_invalidate();
#endif
 stop_read_observer();''')
 s=once(s,' void shutdown_controller(bool crash){if(startup_resume_.active())',''' void shutdown_controller(bool crash){
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
  audio_invalidate();
#endif
 if(startup_resume_.active())''')
 s=once(s,'  return dotty_receive::poll_ms(working,seconds,failed);','''#ifdef DOTTY_PREVIEW_AUDIO_OWNER
  if(audio_)working|=audio_->poll_needed();
#endif
  return dotty_receive::poll_ms(working,seconds,failed);''')
 s=once(s,'self->verified_route_memory();self->render_status();self->status_finished(GetTickCount64());','''self->verified_route_memory();
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
     self->audio_accept_status(GetTickCount64());
#endif
     self->render_status();self->status_finished(GetTickCount64());''')
 s=once(s,' void timer(){if(startup_resume_.expired(GetTickCount64()))',''' void timer(){
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
  if(audio_close_pending_){if(audio_&&audio_->joined()){audio_.reset();audio_close_pending_=false;PostMessageW(window_,WM_CLOSE,0,0);}return;}
  audio_tick(GetTickCount64());
#endif
  if(startup_resume_.expired(GetTickCount64()))''')
 old='case WM_CLOSE:if(closing_)return 0;if((active_||local_pending_||local_draft_||!get_text(draft_,8000).empty())&&MessageBoxW';new='''case WM_CLOSE:{if(closing_)return 0;
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
 if(audio_close_pending_)return 0;const bool ask_quit=!audio_quit_approved_;
#else
 const bool ask_quit=true;
#endif
 if(ask_quit&&(active_||local_pending_||local_draft_||!get_text(draft_,8000).empty())&&MessageBoxW''';s=once(s,old,new)
 s=once(s,'!=IDYES)return 0;closing_=true;cancel_approval();','''!=IDYES)return 0;
#ifdef DOTTY_PREVIEW_AUDIO_OWNER
 if(audio_){audio_->shutdown();if(!audio_->joined()){audio_quit_approved_=true;audio_close_pending_=true;notice(L"Stopping audio before closing Dotty.");return 0;}audio_.reset();}
#endif
 closing_=true;cancel_approval();''')
 s=once(s,'DestroyWindow(window_);return 0;\n  case WM_DESTROY:','DestroyWindow(window_);return 0;}\n  case WM_DESTROY:')
 f.write_text(s,encoding='utf-8')
print('source seams patched both exact 2.3.2 variants, default build disabled')
