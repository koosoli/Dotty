import pathlib,sys
p=pathlib.Path(__file__).resolve().parent
for name in ['preview-main.cpp','preview-main-revision-fixture.cpp']:
 f=p/name;s=f.read_text(encoding='utf-8-sig');
 def repl(a,b):
  global s
  if a not in s:raise RuntimeError(f'{name}: missing {a!r}')
  s=s.replace(a,b,1)
 repl('#include <memory>','#ifdef DOTTY_PREVIEW_DICTATION_OWNER\n#include "preview-dictation-binding.hpp"\n#endif\n#ifdef DOTTY_PREVIEW_DICTATION_FIXTURE\n#include "preview-dictation-fixture-fake.hpp"\n#endif\n#include <memory>')
 repl(' std::shared_ptr<dotty_receive::OfficialObserver> read_observer_;','#ifdef DOTTY_PREVIEW_DICTATION_OWNER\n // No real backend/store factory. Production default is null, microphone denied.\n std::unique_ptr<dotty_preview_dictation::Binding> dictation_;bool dictation_cancel_pending_{},dictation_close_pending_{},dictation_quit_approved_{};\n#endif\n std::shared_ptr<dotty_receive::OfficialObserver> read_observer_;')
 repl(' void hide_local(){cancel_layout_hold();',' void hide_local(){\n#ifdef DOTTY_PREVIEW_DICTATION_OWNER\n  cancel_dictation(false);\n#endif\n  cancel_layout_hold();')
 repl(' void clear_private_services(){if(private_services_)',' void clear_private_services(){\n#ifdef DOTTY_PREVIEW_DICTATION_OWNER\n  cancel_dictation(false);\n#endif\n  if(private_services_)')
 repl(' bool local_owner_visible()const{','#ifdef DOTTY_PREVIEW_DICTATION_OWNER\n void cancel_dictation(bool route){if(!dictation_)return;if(route)dictation_->invalidate_route();else{auto result=dictation_->stop();if(result.delivery)dotty_mic_host::wipe(result.delivery->transcript);}dictation_cancel_pending_=!dictation_->drained();}\n void service_dictation_stop(){if(!dictation_||!dictation_cancel_pending_)return;auto out=dictation_->tick();if(out.delivery)dotty_mic_host::wipe(out.delivery->transcript);if(dictation_->drained())dictation_cancel_pending_=false;}\n#endif\n bool local_owner_visible()const{')
 repl('f.calling=s&&s->call==Call::active;f.attachments=s&&s->attachments;','f.calling=s&&s->call==Call::active;f.attachments=s&&s->attachments;\n#ifdef DOTTY_PREVIEW_DICTATION_OWNER\n  f.dictating=dictation_&&dictation_->active();\n#endif')
 repl(' void collapse(bool allowLocal=true){cancel_layout_hold();',' void collapse(bool allowLocal=true){\n#ifdef DOTTY_PREVIEW_DICTATION_OWNER\n  cancel_dictation(false);\n#endif\n  cancel_layout_hold();')
 repl(' void process_local(){',' void process_local(){\n#ifdef DOTTY_PREVIEW_DICTATION_OWNER\n  if(dictation_close_pending_)return;\n#endif')
 repl('case LocalOp::send:{auto text=','case LocalOp::send:{\n#ifdef DOTTY_PREVIEW_DICTATION_OWNER\n      if(dictation_&&dictation_->active()){deny(L"Dictation is still active; draft kept.");break;}\n#endif\n      auto text=')
 repl(' void on_navigation(){',' void on_navigation(){\n#ifdef DOTTY_PREVIEW_DICTATION_OWNER\n  cancel_dictation(true);\n#endif')
 repl(' void shutdown_controller(bool crash){',' void shutdown_controller(bool crash){\n#ifdef DOTTY_PREVIEW_DICTATION_OWNER\n  cancel_dictation(true);\n#endif')
 repl(' void start(Action a){',' void start(Action a){\n#ifdef DOTTY_PREVIEW_DICTATION_OWNER\n  if(dictation_close_pending_||((a.op==Op::send||a.op==Op::send_attached)&&dictation_&&dictation_->active()))return;\n#endif')
 repl(' void timer(){',' void timer(){\n#ifdef DOTTY_PREVIEW_DICTATION_OWNER\n  if(dictation_close_pending_){if(dictation_&&dictation_->shutdown()){dictation_.reset();dictation_close_pending_=dictation_cancel_pending_=false;PostMessageW(window_,WM_CLOSE,0,0);}return;}\n  service_dictation_stop();\n#endif')
 repl('  case WM_COMMAND:\n','  case WM_COMMAND:\n#ifdef DOTTY_PREVIEW_DICTATION_OWNER\n  if(dictation_close_pending_)return 0;\n#endif\n')
 # Preserve existing audio quit approval and native draft confirmation; no second prompt on exact deferred close.
 repl(' if(audio_close_pending_)return 0;const bool ask_quit=!audio_quit_approved_;\n#else\n const bool ask_quit=true;\n#endif','  if(audio_close_pending_)return 0;bool ask_quit=!audio_quit_approved_;\n#else\n  bool ask_quit=true;\n#endif\n#ifdef DOTTY_PREVIEW_DICTATION_OWNER\n  if(dictation_close_pending_)return 0;ask_quit=ask_quit&&!dictation_quit_approved_;\n#endif')
 repl('#ifdef DOTTY_PREVIEW_AUDIO_OWNER\n if(audio_){audio_->shutdown();','#ifdef DOTTY_PREVIEW_DICTATION_OWNER\n  if(dictation_){if(!dictation_->shutdown()){dictation_close_pending_=true;dictation_quit_approved_=true;notice(L"Stopping dictation before closing Dotty.");return 0;}dictation_.reset();}\n#endif\n#ifdef DOTTY_PREVIEW_AUDIO_OWNER\n  if(audio_){audio_->shutdown();')
 repl(' public:\n',' public:\n#include "hidden-dictation-fixture.inc"\n')
 f.write_text(s,encoding='utf-8',newline='\n')
print('optional exact 240 host seam staged; no LocalOp::dictate route enabled')
