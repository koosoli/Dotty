
static wstring take_string(LPWSTR p){wstring value=p?p:L"";if(p)CoTaskMemFree(p);return value;}
static ComPtr<ICoreWebView2Profile> get_profile(ICoreWebView2* web,const wchar_t* expected, bool private_expected){
 ComPtr<ICoreWebView2_13> w13;ComPtr<ICoreWebView2Profile> profile;
 require(SUCCEEDED(web->QueryInterface(IID_PPV_ARGS(w13.GetAddressOf())))&&w13&&SUCCEEDED(w13->get_Profile(&profile))&&profile,"profile API unavailable");
 LPWSTR name=nullptr;BOOL inprivate=FALSE;
 require(SUCCEEDED(profile->get_ProfileName(&name))&&name,"profile name readback");
 require(take_string(name)==expected,"unexpected profile name");
 require(SUCCEEDED(profile->get_IsInPrivateModeEnabled(&inprivate))&&(inprivate!=FALSE)==private_expected,"unexpected private mode");
 return profile;
}
static std::filesystem::path profile_path(ICoreWebView2Profile* profile){
 LPWSTR p=nullptr;require(SUCCEEDED(profile->get_ProfilePath(&p))&&p,"profile path readback");
 auto path=std::filesystem::path(take_string(p));require(path.is_absolute()&&std::filesystem::is_directory(path),"profile path is not a real absolute directory");
 return std::filesystem::weakly_canonical(path);
}
static bool below(std::filesystem::path const& path,std::filesystem::path const& parent){
 auto a=path.begin(),b=parent.begin();for(;b!=parent.end();++b,++a){if(a==path.end()||_wcsicmp(a->c_str(),b->c_str())!=0)return false;}return a!=path.end();
}
static const wchar_t* cookie_url=L"https://dotty-cookie.invalid/";
static const wchar_t* cookie_domain=L"dotty-cookie.invalid";
static const wchar_t* cookie_name=L"dotty_fixture_only";
static ComPtr<ICoreWebView2CookieManager> cookie_manager(ICoreWebView2* web){
 ComPtr<ICoreWebView2_2> w2;ComPtr<ICoreWebView2CookieManager> mgr;
 require(SUCCEEDED(web->QueryInterface(IID_PPV_ARGS(w2.GetAddressOf())))&&w2&&SUCCEEDED(w2->get_CookieManager(&mgr))&&mgr,"cookie manager unavailable");return mgr;
}
static wstring read_cookie(ICoreWebView2CookieManager* manager){
 // Fixed NEVER-navigated .invalid origin; read only our synthetic cookie, no
 // generic cookie enumeration and no account/profile data copied.
 struct Read{bool done=false; HRESULT hr=E_PENDING;ComPtr<ICoreWebView2CookieList> list;};
 auto state=std::make_shared<Read>();
 auto cb=Callback<ICoreWebView2GetCookiesCompletedHandler>([state](HRESULT hr,ICoreWebView2CookieList* list)->HRESULT{state->hr=hr;if(list)state->list=list;state->done=true;return S_OK;});
 require(SUCCEEDED(manager->GetCookies(cookie_url,cb.Get()))&&wait_for([&]{return state->done;})&&SUCCEEDED(state->hr)&&state->list,"synthetic cookie query failed");
 UINT count=0;require(SUCCEEDED(state->list->get_Count(&count))&&count<=1,"unexpected synthetic cookie count");
 if(!count)return L"";
 ComPtr<ICoreWebView2Cookie> cookie;LPWSTR name=nullptr,value=nullptr,domain=nullptr,path=nullptr;
 require(SUCCEEDED(state->list->GetValueAtIndex(0,&cookie))&&cookie&&SUCCEEDED(cookie->get_Name(&name))&&name&&
  SUCCEEDED(cookie->get_Value(&value))&&value&&SUCCEEDED(cookie->get_Domain(&domain))&&domain&&SUCCEEDED(cookie->get_Path(&path))&&path,"synthetic cookie readback failed");
 auto n=take_string(name),v=take_string(value),d=take_string(domain),p=take_string(path);
 require(n==cookie_name&&(d==cookie_domain||d==wstring(L".")+cookie_domain)&&p==L"/","unexpected cookie identity");
 return v;
}
static void write_cookie(ICoreWebView2CookieManager* manager,const wchar_t* value){
 ComPtr<ICoreWebView2Cookie> cookie;require(SUCCEEDED(manager->CreateCookie(cookie_name,value,cookie_domain,L"/",&cookie))&&cookie&&
  SUCCEEDED(cookie->put_IsSecure(TRUE))&&SUCCEEDED(cookie->put_IsHttpOnly(TRUE))&&SUCCEEDED(manager->AddOrUpdateCookie(cookie.Get())),"synthetic cookie write failed");
}
static void prove_profiles(ICoreWebView2* remote,ICoreWebView2* local,std::filesystem::path const& root){
 auto rp=get_profile(remote,L"DottyFixtureRemote",false),lp=get_profile(local,L"DottyFixtureLocal",DOTTY_LOCAL_PRIVATE!=0);
 auto rootpath=std::filesystem::weakly_canonical(root),rpath=profile_path(rp.Get()),lpath=profile_path(lp.Get());
 require(rpath!=lpath&&below(rpath,rootpath)&&below(lpath,rootpath),"profile storage is not separately rooted in synthetic UDF");
 auto rm=cookie_manager(remote),lm=cookie_manager(local);
 require(read_cookie(rm.Get()).empty()&&read_cookie(lm.Get()).empty(),"fresh synthetic cookies not empty");
 write_cookie(rm.Get(),L"remote-fixture-one");
 require(read_cookie(rm.Get())==L"remote-fixture-one"&&read_cookie(lm.Get()).empty(),"remote cookie leaked to local");
 write_cookie(lm.Get(),L"local-fixture-one");
 require(read_cookie(lm.Get())==L"local-fixture-one"&&read_cookie(rm.Get())==L"remote-fixture-one","local cookie leaked to remote");
 write_cookie(rm.Get(),L"remote-fixture-two");
 require(read_cookie(rm.Get())==L"remote-fixture-two"&&read_cookie(lm.Get())==L"local-fixture-one","remote update leaked");
 require(SUCCEEDED(lm->DeleteCookiesWithDomainAndPath(cookie_name,cookie_domain,L"/")),"local synthetic delete");
 require(wait_for([&]{require(read_cookie(rm.Get())==L"remote-fixture-two","local delete leaked to remote");return read_cookie(lm.Get()).empty();},4000),"local synthetic cookie was not deleted");
 require(SUCCEEDED(rm->DeleteCookiesWithDomainAndPath(cookie_name,cookie_domain,L"/")),"remote synthetic delete");
 require(wait_for([&]{require(read_cookie(lm.Get()).empty(),"remote delete leaked to local");return read_cookie(rm.Get()).empty();},4000),"remote synthetic cookie was not deleted");
 COREWEBVIEW2_PREFERRED_COLOR_SCHEME oldr{},oldl{},checkr{},checkl{};
 require(SUCCEEDED(rp->get_PreferredColorScheme(&oldr))&&SUCCEEDED(lp->get_PreferredColorScheme(&oldl)),"profile preference unavailable");
 require(SUCCEEDED(rp->put_PreferredColorScheme(COREWEBVIEW2_PREFERRED_COLOR_SCHEME_DARK))&&
  SUCCEEDED(lp->put_PreferredColorScheme(COREWEBVIEW2_PREFERRED_COLOR_SCHEME_LIGHT))&&
  SUCCEEDED(rp->get_PreferredColorScheme(&checkr))&&SUCCEEDED(lp->get_PreferredColorScheme(&checkl))&&
  checkr==COREWEBVIEW2_PREFERRED_COLOR_SCHEME_DARK&&checkl==COREWEBVIEW2_PREFERRED_COLOR_SCHEME_LIGHT,"profile preference cross-talk");
 require(SUCCEEDED(rp->put_PreferredColorScheme(oldr))&&SUCCEEDED(lp->put_PreferredColorScheme(oldl)),"synthetic preference restore");
 std::cout<<"PROFILE_ISOLATION_OK local-private="<<DOTTY_LOCAL_PRIVATE<<std::endl;
}
