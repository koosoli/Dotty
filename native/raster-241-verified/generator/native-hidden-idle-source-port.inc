// Add only under DOTTY_PREVIEW_FIXTURE in proven isolated LocalPreviewPort.
// Fixed CDP methods on app-owned local source, no account/remote/page access,
// no visible HWND or DevTools window. If hidden capture fails, STOP.
using IdlePng=std::vector<uint8_t>;
bool fixtureIdleMetrics(unsigned dpi,std::function<void(bool)> done){
 if(!ready()||!composition_||!hwnd_||IsWindowVisible(hwnd_)||GetFocus()==hwnd_||GetForegroundWindow()==hwnd_||local_read_source(web_.Get())!=LocalOrigin||(dpi!=96&&dpi!=144))return false;
 const wchar_t* args=dpi==96?L"{\"width\":194,\"height\":261,\"deviceScaleFactor\":1,\"mobile\":false}":L"{\"width\":194,\"height\":261,\"deviceScaleFactor\":1.5,\"mobile\":false}";
 auto cb=Microsoft::WRL::Callback<ICoreWebView2CallDevToolsProtocolMethodCompletedHandler>([done=std::move(done)](HRESULT hr,LPCWSTR)->HRESULT{done(SUCCEEDED(hr));return S_OK;});return SUCCEEDED(web_->CallDevToolsProtocolMethod(L"Emulation.setDeviceMetricsOverride",args,cb.Get()));
}
bool fixtureIdleBackground(std::function<void(bool)> done){
 if(!ready()||!composition_||!hwnd_||IsWindowVisible(hwnd_)||GetForegroundWindow()==hwnd_||GetFocus()==hwnd_||local_read_source(web_.Get())!=LocalOrigin)return false;
 auto cb=Microsoft::WRL::Callback<ICoreWebView2CallDevToolsProtocolMethodCompletedHandler>([done=std::move(done)](HRESULT hr,LPCWSTR)->HRESULT{done(SUCCEEDED(hr));return S_OK;});return SUCCEEDED(web_->CallDevToolsProtocolMethod(L"Emulation.setDefaultBackgroundColorOverride",L"{\"color\":{\"r\":0,\"g\":0,\"b\":0,\"a\":0}}",cb.Get()));
}
bool fixtureIdleFreeze(unsigned ms,bool dark,unsigned dpi,std::function<void(bool)> done){
 if(!ready()||!composition_||!hwnd_||IsWindowVisible(hwnd_)||GetForegroundWindow()==hwnd_||GetFocus()==hwnd_||local_read_source(web_.Get())!=LocalOrigin||ms>=2800||(dpi!=96&&dpi!=144))return false;
 // Only fixed numeric test values; synthetic local state already supplied.
 std::wstring script=L"(()=>{const a=document.getAnimations();if(a.length!==1||a[0].animationName!=='pixelBreathe'||document.body.dataset.pose!=='4'||document.body.dataset.panel!=='none'||document.body.dataset.bubbleTone!==";
 script+=dark?L"'dark'":L"'light'";script+=L"||innerWidth!==194||innerHeight!==261||devicePixelRatio!==";script+=dpi==96?L"1":L"1.5";script+=L"||document.hasFocus())return false;a[0].pause();a[0].currentTime= "+std::to_wstring(ms)+L";const m=new DOMMatrixReadOnly(getComputedStyle(a[0].effect.target).transform);return a[0].currentTime==="+std::to_wstring(ms)+L"&&m.m42==="+std::to_wstring(ms<700?0:ms<1400?-1:ms<2100?-2:-1)+L";})()";
 auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{done(SUCCEEDED(hr)&&json&&std::wstring_view(json)==L"true");return S_OK;});return SUCCEEDED(web_->ExecuteScript(script.c_str(),cb.Get()));
}
// Prove the current fixed track has actually settled after the pause request,
// and verify again after local renderer capture. Never re-freeze in a proof.
bool fixtureIdleProof(unsigned ms,bool dark,unsigned dpi,std::function<void(bool)> done){
 if(!ready()||!composition_||!hwnd_||IsWindowVisible(hwnd_)||GetForegroundWindow()==hwnd_||GetFocus()==hwnd_||local_read_source(web_.Get())!=LocalOrigin||ms>=2800||(dpi!=96&&dpi!=144))return false;
 std::wstring script=L"(()=>{const a=document.getAnimations();if(a.length!==1||a[0].animationName!=='pixelBreathe'||a[0].pending||a[0].playState!=='paused'||a[0].playbackRate!==1||document.body.dataset.pose!=='4'||document.body.dataset.panel!=='none'||document.body.dataset.bubbleTone!==";
 script+=dark?L"'dark'":L"'light'";script+=L"||innerWidth!==194||innerHeight!==261||devicePixelRatio!==";script+=dpi==96?L"1":L"1.5";script+=L"||document.hasFocus())return false;const m=new DOMMatrixReadOnly(getComputedStyle(a[0].effect.target).transform);const t=a[0].effect.getTiming();return t.duration===2800&&t.iterations===Infinity&&a[0].currentTime==="+std::to_wstring(ms)+L"&&m.is2D&&m.a===1&&m.b===0&&m.c===0&&m.d===1&&m.e===0&&m.f==="+std::to_wstring(ms<700?0:ms<1400?-1:ms<2100?-2:-1)+L";})()";
 auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{done(SUCCEEDED(hr)&&json&&std::wstring_view(json)==L"true");return S_OK;});return SUCCEEDED(web_->ExecuteScript(script.c_str(),cb.Get()));
}
std::optional<std::wstring> fixtureIdleBrowserVersion()const{
 if(!ready()||!env_||!hwnd_||IsWindowVisible(hwnd_)||GetFocus()==hwnd_||GetForegroundWindow()==hwnd_)return {};
 LPWSTR raw=nullptr;if(FAILED(env_->get_BrowserVersionString(&raw))||!raw)return {};
 std::wstring result(raw);CoTaskMemFree(raw);if(result.empty()||result.size()>64||result.find_first_not_of(L"0123456789.")!=std::wstring::npos)return {};return result;
}
// Fixed isolated source layer compositor; no arbitrary script, no actual
// user page. mode 0 removes our own style, 1 draws HUD only, 2 scene only.
// This mirrors original source oracle selectors, not full-frame correction.
bool fixtureIdleLayer(unsigned mode,std::function<void(bool)> done){
 if(mode>2||!ready()||!composition_||!hwnd_||IsWindowVisible(hwnd_)||GetForegroundWindow()==hwnd_||GetFocus()==hwnd_||local_read_source(web_.Get())!=LocalOrigin)return false;
 const wchar_t* code=mode==0?LR"((()=>{const sheet=[...document.styleSheets].find(s=>s.href==='https://dotty-ui.invalid/avatar.css');if(!sheet||document.hasFocus())return false;const match=r=>typeof r.selectorText==='string'&&r.selectorText.includes('data-dotty-fixture-layer');const found=[...sheet.cssRules].map((r,i)=>match(r)?i:-1).filter(i=>i>=0);if(found.length!==1||!document.body.dataset.dottyFixtureLayer)return false;sheet.deleteRule(found[0]);delete document.body.dataset.dottyFixtureLayer;return ![...sheet.cssRules].some(match)&&!document.body.dataset.dottyFixtureLayer;})())":mode==1?LR"((()=>{const sheet=[...document.styleSheets].find(s=>s.href==='https://dotty-ui.invalid/avatar.css');if(!sheet||document.hasFocus()||document.body.dataset.dottyFixtureLayer||[...sheet.cssRules].some(r=>typeof r.selectorText==='string'&&r.selectorText.includes('data-dotty-fixture-layer')))return false;const nodes=[...document.querySelectorAll('#mascot > svg')];if(!nodes.length)return false;const rule="body[data-dotty-fixture-layer=hud] #mascot > svg{visibility:hidden!important}";sheet.insertRule(rule,sheet.cssRules.length);document.body.dataset.dottyFixtureLayer='hud';return nodes.every(n=>getComputedStyle(n).visibility==='hidden');})())":LR"((()=>{const sheet=[...document.styleSheets].find(s=>s.href==='https://dotty-ui.invalid/avatar.css');if(!sheet||document.hasFocus()||document.body.dataset.dottyFixtureLayer||[...sheet.cssRules].some(r=>typeof r.selectorText==='string'&&r.selectorText.includes('data-dotty-fixture-layer')))return false;const nodes=[...document.querySelectorAll('.mascot-wrap > :not(.mascot),#mascot > :not(svg),.close-app')];if(!nodes.length)return false;const rule="body[data-dotty-fixture-layer=scene] .mascot-wrap > :not(.mascot),body[data-dotty-fixture-layer=scene] #mascot > :not(svg),body[data-dotty-fixture-layer=scene] .close-app{visibility:hidden!important}";sheet.insertRule(rule,sheet.cssRules.length);document.body.dataset.dottyFixtureLayer='scene';return nodes.every(n=>getComputedStyle(n).visibility==='hidden');})())";
 auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{done(SUCCEEDED(hr)&&json&&std::wstring_view(json)==L"true");return S_OK;});return SUCCEEDED(web_->ExecuteScript(code,cb.Get()));
}
bool fixtureIdlePng(std::function<void(std::optional<IdlePng>)> done){
 if(!ready()||!composition_||!hwnd_||IsWindowVisible(hwnd_)||GetForegroundWindow()==hwnd_||GetFocus()==hwnd_||local_read_source(web_.Get())!=LocalOrigin)return false;
 auto weak=weak_from_this();auto generation=boundary_.generation();auto cb=Microsoft::WRL::Callback<ICoreWebView2CallDevToolsProtocolMethodCompletedHandler>([weak,generation,done=std::move(done)](HRESULT hr,LPCWSTR raw)->HRESULT{
  std::optional<IdlePng> result;auto self=weak.lock();try{if(self&&self->ready()&&self->boundary_.generation()==generation&&self->hwnd_&&!IsWindowVisible(self->hwnd_)&&SUCCEEDED(hr)&&raw&&std::wstring_view(raw).size()<=2*1024*1024){auto j=JsonObject::Parse(hstring(raw));auto data=std::wstring(j.GetNamedString(L"data"));DWORD n=0;if(j.Size()==1&&data.size()<=2*1024*1024&&CryptStringToBinaryW(data.c_str(),DWORD(data.size()),CRYPT_STRING_BASE64,nullptr,&n,nullptr,nullptr)&&n>=24&&n<=1024*1024){IdlePng out(n);if(CryptStringToBinaryW(data.c_str(),DWORD(data.size()),CRYPT_STRING_BASE64,out.data(),&n,nullptr,nullptr)&&n==out.size()&&out[0]==137&&out[1]==80&&out[2]==78&&out[3]==71)result=std::move(out);}}}catch(...){}done(std::move(result));return S_OK;
 });return SUCCEEDED(web_->CallDevToolsProtocolMethod(L"Page.captureScreenshot",L"{\"format\":\"png\",\"fromSurface\":true,\"captureBeyondViewport\":false}",cb.Get()));
}
// Exact original source DOM semantic mask, same definition as source atlas.
bool fixtureIdleDomMask(unsigned dpi,std::function<void(std::optional<std::vector<uint8_t>>)> done){
 if(!ready()||!composition_||!hwnd_||IsWindowVisible(hwnd_)||GetForegroundWindow()==hwnd_||GetFocus()==hwnd_||local_read_source(web_.Get())!=LocalOrigin||(dpi!=96&&dpi!=144))return false;
 const unsigned w=dpi==96?194:291,h=dpi==96?261:392;const size_t count=size_t(w)*h;
 std::wstring script=LR"((()=>{const ids={'write-btn':2,'voice-btn':3,'vision-btn':4,'brain-btn':5,'code-btn':6,'settings-btn':7,'close-app':8,'drag-handle':9,'avatar-resize-grip':10,'badge':11,'greeting':11};const targets=Object.keys(ids).map(id=>'#'+id).join(',');const map=[],cache=new Map();const dpr=devicePixelRatio;if(document.hasFocus()||document.body.dataset.pose!=='4'||document.body.dataset.panel!=='none'||innerWidth!==194||innerHeight!==261||dpr!==)";
 script+=dpi==96?L"1":L"1.5";script+=L")return null;for(let y=0;y<"+std::to_wstring(h)+L";y++)for(let x=0;x<"+std::to_wstring(w)+LR"(;x++){const e=document.elementFromPoint((x+.5)/dpr,(y+.5)/dpr);let v=0;if(e){if(cache.has(e))v=cache.get(e);else{const node=e.closest(targets);if(node&&!node.hidden&&!(node.id==='greeting'&&node.dataset.clickable!=='true')&&!(node.id==='badge'&&document.body.dataset.unread!=='true'))v=ids[node.id]||0;else if(e.closest('[id^="art-pixel-"]')&&e.closest('#mascot'))v=1;cache.set(e,v);}}map.push(v);}return map;})())";
 auto weak=weak_from_this();auto generation=boundary_.generation();auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([weak,generation,count,done=std::move(done)](HRESULT hr,LPCWSTR raw)->HRESULT{
  std::optional<std::vector<uint8_t>> result;auto self=weak.lock();try{if(self&&self->ready()&&self->boundary_.generation()==generation&&self->hwnd_&&!IsWindowVisible(self->hwnd_)&&SUCCEEDED(hr)&&raw&&std::wstring_view(raw).size()<=512000){auto arr=JsonArray::Parse(hstring(raw));if(arr.Size()==count){std::vector<uint8_t> v;v.reserve(count);bool body=false;for(auto item:arr){auto n=item.GetNumber();if(!std::isfinite(n)||n<0||n>11||std::floor(n)!=n){v.clear();break;}v.push_back(uint8_t(n));body|=n==1;}if(v.size()==count&&body)result=std::move(v);}}}catch(...){}done(std::move(result));return S_OK;
 });return SUCCEEDED(web_->ExecuteScript(script.c_str(),cb.Get()));
}
