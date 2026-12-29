// Fixture-only fixed scene DOM probes. Insert within LocalPreviewPort public
// section. Production has no arbitrary ExecuteScript/string test API.
#ifdef DOTTY_PREVIEW_FIXTURE
 // Synthetic-only transport observation for exact scene frames; never logs
 // other messages, and only under a never-visible fixture owner HWND.
 unsigned fixture_scene_seen_=0,fixture_scene_accepted_=0;std::wstring fixture_scene_wire_;
 void fixtureSceneObserve(std::wstring_view raw,bool accepted){if(!hwnd_||IsWindowVisible(hwnd_)||raw.size()>1000||raw.find(L"\"op\":\"scene-raster\"")==std::wstring_view::npos)return;++fixture_scene_seen_;if(accepted)++fixture_scene_accepted_;fixture_scene_wire_=raw;}
 void fixtureSceneTransportDiagnostic(){std::wcerr<<L"hidden scene raw event seen="<<fixture_scene_seen_<<L" accepted="<<fixture_scene_accepted_<<L" queued="<<boundary_.queued()<<L"\n";if(!fixture_scene_wire_.empty())std::wcerr<<L"synthetic scene envelope: "<<fixture_scene_wire_<<L"\n";}
 enum class FixtureSceneAction{open_or_close,orbit_right,state};
 bool fixtureScene(FixtureSceneAction action,std::function<void(bool,std::wstring)> done){
  if(!ready()||!hwnd_||IsWindowVisible(hwnd_)||!done)return false;
  const wchar_t* code=action==FixtureSceneAction::open_or_close?
   LR"((()=>{const p=document.querySelector('#reply-panel .dotty-card');const b=p?.querySelector('button.text-btn');if(document.body.dataset.panel!=='reply'||!b)return false;b.click();return true;})())":
   action==FixtureSceneAction::orbit_right?
   LR"((()=>{const p=document.querySelector('#reply-panel .dotty-card');const b=p?.querySelector('button[aria-label="Right"],button[aria-label="Rechts"]');if(document.body.dataset.panel!=='reply'||!b)return false;b.click();return true;})())":
   LR"((()=>{const p=document.querySelector('#reply-panel .dotty-card'),c=p?.querySelector('canvas'),b=p?.querySelector('button.text-btn');return {panel:document.body.dataset.panel||'',open:b?.getAttribute('aria-expanded')==='true',canvas:!!c,engine:c?.dataset.sceneEngine||'',frame:Number(c?.dataset.sceneFrame||0),post:window.__dottySceneFixturePost||'',postBytes:window.__dottySceneFixtureBytes||0,width:c?.width||0,height:c?.height||0};})())";
  auto w=weak_from_this();auto g=boundary_.generation();auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([w,g,done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{auto s=w.lock();if(!s||FAILED(hr)||!json||!s->ready()||!s->hwnd_||IsWindowVisible(s->hwnd_)||s->boundary_.generation()!=g){done(false,L"");return S_OK;}auto n=wcsnlen_s(json,1025);if(!n||n>1024){done(false,L"");return S_OK;}done(true,std::wstring(json,n));return S_OK;});return SUCCEEDED(web_->ExecuteScript(code,cb.Get()));
 }
#endif
