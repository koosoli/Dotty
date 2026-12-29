// Fixture-only actual hidden app-owned local source. No user/official profile,
// no window show/focus, no global process enumeration, no text readback.
struct RetirementProcess {DWORD pid{};HANDLE handle{};};
bool fixtureRetirementProcesses(std::vector<RetirementProcess>& result){
 if(!ready()||!env_||!web_||!hwnd_||IsWindowVisible(hwnd_)||GetFocus()==hwnd_||GetForegroundWindow()==hwnd_||local_read_source(web_.Get())!=LocalOrigin||!result.empty())return false;
 Microsoft::WRL::ComPtr<ICoreWebView2Environment8> e8;Microsoft::WRL::ComPtr<ICoreWebView2ProcessInfoCollection> list;UINT32 browser=0,count=0;
 if(FAILED(env_.As(&e8))||FAILED(e8->GetProcessInfos(&list))||FAILED(list->get_Count(&count))||count<1||count>32||FAILED(web_->get_BrowserProcessId(&browser))||!browser)return false;
 bool hasBrowser=false;for(UINT32 i=0;i<count;++i){Microsoft::WRL::ComPtr<ICoreWebView2ProcessInfo> item;INT32 pid=0;COREWEBVIEW2_PROCESS_KIND kind{};if(FAILED(list->GetValueAtIndex(i,&item))||FAILED(item->get_ProcessId(&pid))||FAILED(item->get_Kind(&kind))||pid<=0)return false;
  if(std::any_of(result.begin(),result.end(),[&](auto const& x){return x.pid==DWORD(pid);}))return false;
  HANDLE h=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,DWORD(pid));if(!h)return false;wchar_t image[32768]{};DWORD len=32768;if(!QueryFullProcessImageNameW(h,0,image,&len)||_wcsicmp(std::filesystem::path(image).filename().c_str(),L"msedgewebview2.exe")){CloseHandle(h);return false;}
  result.push_back({DWORD(pid),h});if(DWORD(pid)==browser&&kind==COREWEBVIEW2_PROCESS_KIND_BROWSER)hasBrowser=true;
 }return hasBrowser;
}
bool fixtureRetirementProbe(std::function<void(std::optional<unsigned>)> done){
 if(!ready()||!hwnd_||IsWindowVisible(hwnd_)||GetFocus()==hwnd_||GetForegroundWindow()==hwnd_||local_read_source(web_.Get())!=LocalOrigin)return false;auto weak=weak_from_this();auto gen=boundary_.generation();
 const wchar_t* code=LR"((()=>{const ids=['chat-input','reply-input','code-input'];const es=ids.map(id=>document.getElementById(id));if(!es.every(e=>e&&typeof e.value==='string'))return null;const p=document.body.dataset;let n=0;if(p.panel==='none'&&p.pose==='4'&&p.activity==='idle'&&p.busy==='false'&&p.calling==='false'&&p.unread==='false'&&p.seeing==='false'&&p.sleeping==='false')n|=1;if(es.every(e=>e.value.length===0))n|=2;if(!document.hasFocus()&&!es.includes(document.activeElement))n|=4;if(!document.querySelector('.mascot-wrap:hover'))n|=8;return n;})())";
 auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([weak,gen,done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{std::optional<unsigned> v;auto self=weak.lock();if(self&&self->ready()&&self->boundary_.generation()==gen&&self->hwnd_&&!IsWindowVisible(self->hwnd_)&&SUCCEEDED(hr)&&json){std::wstring_view raw(json);for(unsigned n=0;n<16;++n)if(raw==std::to_wstring(n))v=n;}done(v);return S_OK;});return SUCCEEDED(web_->ExecuteScript(code,cb.Get()));
}
bool fixtureRetirementDraft(bool write,std::function<void(bool)> done){
 if(!ready()||!hwnd_||IsWindowVisible(hwnd_)||GetFocus()==hwnd_||GetForegroundWindow()==hwnd_||local_read_source(web_.Get())!=LocalOrigin)return false;
 const wchar_t* code=write?LR"((()=>{const e=document.getElementById('chat-input');if(!e||document.body.dataset.panel!=='none'||e.value.length)return false;e.value='synthetic-retirement-marker';e.dispatchEvent(new Event('input',{bubbles:true}));return true;})())":LR"((()=>{const e=document.getElementById('chat-input');if(!e||document.body.dataset.panel!=='none'||e.value!=='synthetic-retirement-marker')return false;e.value='';e.dispatchEvent(new Event('input',{bubbles:true}));return true;})())";
 auto cb=Microsoft::WRL::Callback<ICoreWebView2ExecuteScriptCompletedHandler>([done=std::move(done)](HRESULT hr,LPCWSTR json)->HRESULT{done(SUCCEEDED(hr)&&json&&std::wstring_view(json)==L"true");return S_OK;});return SUCCEEDED(web_->ExecuteScript(code,cb.Get()));
}
