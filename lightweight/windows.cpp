#define NOMINMAX
#include <windows.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Media.SpeechSynthesis.h>
#include <winrt/Windows.Media.Playback.h>
#include <winrt/Windows.Media.Core.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Windows.Data.Json.h>
#include <algorithm>
#include <string>
#include <vector>
#include <thread>
#include <mutex>
using namespace winrt;
using namespace Windows::Media::SpeechSynthesis;
using namespace Windows::Media::Playback;
using namespace Windows::Data::Json;
using namespace std;
#define API extern "C" __declspec(dllexport) unsigned
static vector<VoiceInformation> voices;
static vector<string> names;
static string utf(hstring const &s){return to_string(s);}
static unsigned copyout(string const& s,char* p,size_t n){
 if(s.size()>n)return 0;
 memcpy(p,s.data(),s.size());return unsigned(s.size());
}
static mutex audioLock;
static MediaPlayer player{nullptr};
static unsigned playbackTicket=0;
#include <filesystem>
#include <atomic>
namespace fs=std::filesystem;
using namespace Windows::Storage::Streams;
static mutex rendererLock;
static atomic<unsigned> speechError{0};
static fs::path packDir(){
 wchar_t path[32768];
 DWORD n=GetModuleFileNameW(nullptr,path,32768);
 if(!n||n>=32768)throw 1;
 return fs::path(path).parent_path()/L"nano-de";
}
API dot_neural(unsigned op) noexcept{
 if(op==1)return speechError.exchange(0);
 try{
    for(auto f:{L"DottyNano.dll",L"onnxruntime.dll",L"anna.f32",L"ap-apptor-g2p-de.onnx",L"kitten_tts_2_nano_de_int4.onnx"})
        if(!fs::is_regular_file(packDir()/f))return 0;
    return 1;
 }catch(...){return 0;}
}
static IRandomAccessStream renderGerman(hstring const& text){
 auto folder=packDir();
 HMODULE h=LoadLibraryExW((folder/L"DottyNano.dll").c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
 if(!h)return nullptr;
 struct Release{ HMODULE h; ~Release(){FreeLibrary(h);} } release{h};
 using Render=unsigned(*)(const wchar_t*,const wchar_t*,int16_t*,unsigned);
 auto render=reinterpret_cast<Render>(GetProcAddress(h,"nano_de"));
 if(!render)return nullptr;
 vector<int16_t> samples(24000*60);
 unsigned count=render(folder.c_str(),text.c_str(),samples.data(),unsigned(samples.size()));
 if(!count||count>samples.size())return nullptr;
 InMemoryRandomAccessStream stream;
 DataWriter out(stream);
 out.ByteOrder(ByteOrder::LittleEndian);
 out.WriteString(L"RIFF");out.WriteUInt32(36+count*2);out.WriteString(L"WAVEfmt ");
 out.WriteUInt32(16);out.WriteUInt16(1);out.WriteUInt16(1);out.WriteUInt32(24000);
 out.WriteUInt32(48000);out.WriteUInt16(2);out.WriteUInt16(16);out.WriteString(L"data");out.WriteUInt32(count*2);
 auto bytes=reinterpret_cast<uint8_t*>(samples.data());
 out.WriteBytes(array_view<const uint8_t>(bytes,bytes+count*2));
 out.StoreAsync().get();out.DetachStream();stream.Seek(0);
 return stream;
}
static void speak(VoiceInformation voice,hstring text,unsigned ticket,bool neural){
 try{
 init_apartment();
 lock_guard<mutex> serialize(rendererLock);
 {lock_guard<mutex> g(audioLock);if(ticket!=playbackTicket)return;}
 IRandomAccessStream stream{nullptr};
 hstring format=L"audio/wav";
 if(neural&&text.size()<=350)try{stream=renderGerman(text);}catch(...){}
 if(!stream){
    if(!voice)throw 1;
    SpeechSynthesizer synth;
    synth.Voice(voice);
    auto system=synth.SynthesizeTextToStreamAsync(text).get();
    format=system.ContentType();stream=system;
 }
 lock_guard<mutex> g(audioLock);
 if(ticket!=playbackTicket)return;
 if(player)player.Close();
 player=MediaPlayer();
 player.Source(Windows::Media::Core::MediaSource::CreateFromStream(stream,format));
 player.Play();
 }catch(...){lock_guard<mutex> g(audioLock);if(ticket==playbackTicket)speechError=1;}
}
API dot_voices() noexcept {
 try{
 if(voices.empty())for(auto const& v:SpeechSynthesizer::AllVoices()){
 names.push_back(utf(v.DisplayName())+" ("+utf(v.Language())+")");voices.push_back(v);
 }
 return unsigned(voices.size());
 }catch(...){return 0;}
}
API dot_name(unsigned i,char* p,size_t n) noexcept{
 return i<names.size()?copyout(names[i],p,n):0;
}
API dot_speak(unsigned i,unsigned neural,const char* p,size_t n) noexcept{
 try{
 if((i>=voices.size()&&!neural)||!n||n>64000||memchr(p,0,n))return 0;
 lock_guard<mutex> g(audioLock);
 thread(speak,i<voices.size()?voices[i]:VoiceInformation{nullptr},to_hstring(string_view(p,n)),++playbackTicket,neural==1).detach();return 1;
 }catch(...){return 0;}
}

#include <wrl.h>
#include <WebView2.h>
#include "scripts.h"
using Microsoft::WRL::Callback;
template<class T>using Ptr=Microsoft::WRL::ComPtr<T>;
static HWND frame;
static Ptr<ICoreWebView2> web;
static Ptr<ICoreWebView2Controller> controller;
static string resultText, answerId;
static wstring target;
static bool initializing=false;
static unsigned eventCode=0,job=0,serial=0;
static ULONGLONG deadline,armed;
static bool waiting=false;
static bool official(const wstring& url){return url.starts_with(L"https://chatgpt.com/");}
static bool allowed(const wstring& url){
 for(auto host:{L"chatgpt.com",L"auth.openai.com",L"auth0.openai.com",L"accounts.google.com",L"login.microsoftonline.com",L"appleid.apple.com"})
 if(url.starts_with(wstring(L"https://")+host+L"/"))return true;
 return false;
}
static wstring source(){
 LPWSTR p=nullptr;if(!web||FAILED(web->get_Source(&p))||!p)return {};
 wstring s(p);CoTaskMemFree(p);return s;
}
static wstring bound;
static void finish(unsigned code){
 eventCode=code;job=0;waiting=false;++serial;
}
static void resize(){
 RECT r{};if(controller&&GetClientRect(frame,&r))controller->put_Bounds(r);
}
static bool economy=false;
static bool verified=false;
static bool hideAfterBind=false;
static bool guarded=true;
static bool inCall=false;
static bool hidden=false;
static void visibility(bool hide){
 hidden=hide;
 if(!controller||!web)return;
 controller->put_IsVisible(!hide);
 Ptr<ICoreWebView2_19> v19;
 if(SUCCEEDED(web.As(&v19)))v19->put_MemoryUsageTargetLevel(
   hide&&economy&&!guarded&&!job&&armed<=GetTickCount64()
   ?COREWEBVIEW2_MEMORY_USAGE_TARGET_LEVEL_LOW:COREWEBVIEW2_MEMORY_USAGE_TARGET_LEVEL_NORMAL);
}
API dot_memory(unsigned enabled) noexcept{
 if(economy!=(enabled==1)){economy=enabled==1;visibility(hidden);}
 return inCall ? 1 : 0;
}
static LRESULT CALLBACK windowProc(HWND w,UINT m,WPARAM a,LPARAM b){
 if(m==WM_SIZE){resize();visibility(a==SIZE_MINIMIZED);}
 if(m==WM_SHOWWINDOW)visibility(!a);
 if(m==WM_CLOSE){visibility(true);ShowWindow(w,SW_HIDE);armed=0;return 0;}
 return DefWindowProcW(w,m,a,b);
}
static const wchar_t* prefs=L"Software\\DottyBlood";
API dot_reading(unsigned op) noexcept{
 try{
    if(op==3){
        lock_guard<mutex> g(audioLock);++playbackTicket;
        if(player){player.Close();player=nullptr;}
        return 1;
    }
    if(op<2 && RegSetKeyValueW(HKEY_CURRENT_USER,prefs,L"ReadNewReplies",REG_DWORD,&op,sizeof op)!=ERROR_SUCCESS)return 2;
    DWORD enabled=0,n=sizeof enabled;
    return RegGetValueW(HKEY_CURRENT_USER,prefs,L"ReadNewReplies",RRF_RT_REG_DWORD,nullptr,&enabled,&n)==ERROR_SUCCESS&&enabled==1;
 }catch(...){return 2;}
}

static bool validId(const wstring& id){
 return id.size()>=8&&id.size()<=512&&
 id.find_first_not_of(L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._~-")==wstring::npos;
}
// Store only the validated ID and route form. No other query parameters or web data.
static wstring savedSelection(){
 wchar_t value[516]{};DWORD n=sizeof value;
 if(RegGetValueW(HKEY_CURRENT_USER,prefs,L"PersonalDot",RRF_RT_REG_SZ,nullptr,value,&n)!=ERROR_SUCCESS)return {};
 wstring s(value);
 if(s.empty()||(s[0]!=L'?'&&s[0]!=L'/')||!validId(s.substr(1)))return {};
 return s;
}
static wstring landing(){
 auto s=savedSelection();
 wstring url=L"https://chatgpt.com/dots";
 if(!s.empty())url+=(s[0]==L'?'?L"?id=":L"/")+s.substr(1);
 return url;
}
static bool saveSelection(){
 if(!validId(target)||!official(bound)||bound!=source())return false;
 wstring value=(bound.starts_with(L"https://chatgpt.com/dots?")||
   bound.starts_with(L"https://chatgpt.com/dots/?")?L"?":L"/")+target;
 if(savedSelection()==value)return true;
 return RegSetKeyValueW(HKEY_CURRENT_USER,prefs,L"PersonalDot",REG_SZ,value.c_str(),DWORD((value.size()+1)*2))==ERROR_SUCCESS;
}
API dot_target(unsigned action) noexcept{
 try{
    if(action==0)return !savedSelection().empty();
    if(action!=1||job||inCall||armed>GetTickCount64())return 0;
    auto rc=RegDeleteKeyValueW(HKEY_CURRENT_USER,prefs,L"PersonalDot");
    if(rc!=ERROR_SUCCESS&&rc!=ERROR_FILE_NOT_FOUND)return 0;
    verified=false;target.clear();bound.clear();resultText.clear();answerId.clear();eventCode=0;
    return 1;
 }catch(...){return 0;}
}

API dot_consent(unsigned action) noexcept{
 DWORD value=0,n=sizeof value;
 if(action<2){
 armed=0;
 if(RegSetKeyValueW(HKEY_CURRENT_USER,prefs,L"ChatGPTMicrophone",REG_DWORD,&action,n)!=ERROR_SUCCESS)return 2;
 if(!action&&controller){
 inCall=false;
 controller->Close();controller.Reset();web.Reset();target.clear();bound.clear();
 ShowWindow(frame,SW_HIDE);finish(9);
 }
 }
 if(RegGetValueW(HKEY_CURRENT_USER,prefs,L"ChatGPTMicrophone",RRF_RT_REG_DWORD,nullptr,&value,&n)!=ERROR_SUCCESS)return 0;
 return value==1;
}
// No host objects, web messaging or popup windows. Keep remote content unprivileged.
static void setup(){
 Ptr<ICoreWebView2Settings> opts;
 if(FAILED(web->get_Settings(&opts))||FAILED(opts->put_AreHostObjectsAllowed(FALSE))||
 FAILED(opts->put_IsWebMessageEnabled(FALSE))||FAILED(opts->put_AreDevToolsEnabled(FALSE))){finish(9);return;}
 EventRegistrationToken t{};
 auto nav=Callback<ICoreWebView2NavigationStartingEventHandler>([](auto*,ICoreWebView2NavigationStartingEventArgs* e)->HRESULT{
 LPWSTR p=nullptr;e->get_Uri(&p);bool ok=p&&allowed(p);CoTaskMemFree(p);
 armed=0;verified=false;guarded=true;if(job)finish(9);return e->put_Cancel(!ok);
 });
 auto pop=Callback<ICoreWebView2NewWindowRequestedEventHandler>([](auto*,ICoreWebView2NewWindowRequestedEventArgs* e)->HRESULT{return e->put_Handled(TRUE);});
 auto perm=Callback<ICoreWebView2PermissionRequestedEventHandler>([](auto*,ICoreWebView2PermissionRequestedEventArgs* e)->HRESULT{
 e->put_State(COREWEBVIEW2_PERMISSION_STATE_DENY);
 Ptr<ICoreWebView2PermissionRequestedEventArgs3> extra;
 if(FAILED(e->QueryInterface(IID_PPV_ARGS(&extra)))||FAILED(extra->put_SavesInProfile(FALSE)))return S_OK;
 COREWEBVIEW2_PERMISSION_KIND k{};BOOL gesture=FALSE;LPWSTR p=nullptr;
 e->get_Uri(&p);e->get_PermissionKind(&k);e->get_IsUserInitiated(&gesture);
 bool ok=p&&official(p)&&verified&&gesture&&k==COREWEBVIEW2_PERMISSION_KIND_MICROPHONE&&
 GetTickCount64()<armed&&!target.empty()&&source()==bound&&IsWindowVisible(frame)&&dot_consent(2)==1;
 CoTaskMemFree(p);
 if(ok){armed=0;e->put_State(COREWEBVIEW2_PERMISSION_STATE_ALLOW);}
 return S_OK;
 });
 if(FAILED(web->add_NavigationStarting(nav.Get(),&t))||FAILED(web->add_NewWindowRequested(pop.Get(),&t))||
 FAILED(web->add_PermissionRequested(perm.Get(),&t))){finish(9);return;}
 resize();web->Navigate(landing().c_str());
}
API dot_open() noexcept{
 try{
 const bool restoring=!frame && !savedSelection().empty();
 if(!frame){
 WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpfnWndProc=windowProc;wc.lpszClassName=L"DottyBloodWeb";
 wc.hCursor=LoadCursor(nullptr,IDC_ARROW);RegisterClassW(&wc);
 frame=CreateWindowW(wc.lpszClassName,L"Dotty / ChatGPT",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,960,720,nullptr,nullptr,wc.hInstance,nullptr);
 if(!frame)return 0;
 }
 if(!restoring){ShowWindow(frame,SW_RESTORE);SetForegroundWindow(frame);}
 if(controller||initializing)return 1;
 wchar_t path[MAX_PATH];auto n=GetEnvironmentVariableW(L"LOCALAPPDATA",path,MAX_PATH);
 if(!n||n>=MAX_PATH)return 0;
 auto init=Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>([](HRESULT hr,ICoreWebView2Environment* env)->HRESULT{
 if(FAILED(hr)||!env){initializing=false;finish(9);return S_OK;}
 auto ready=Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>([](HRESULT hr,ICoreWebView2Controller* c)->HRESULT{
 initializing=false;
 if(FAILED(hr)||!c||FAILED(c->get_CoreWebView2(&web))){finish(9);return S_OK;}
 controller=c;setup();visibility(false);return S_OK;});
 if(FAILED(env->CreateCoreWebView2Controller(frame,ready.Get()))){initializing=false;finish(9);}
 return S_OK;});
 initializing=SUCCEEDED(CreateCoreWebView2EnvironmentWithOptions(nullptr,(wstring(path)+L"\\DottyBlood\\WebView2").c_str(),nullptr,init.Get()));return initializing;
 }catch(...){return 0;}
}

static wstring slot;
// Accept data from one pending desktop operation at a time.
static void parse(const wchar_t* raw){
 auto v=JsonValue::Parse(raw);
 if(job==1){
 auto id=wstring(v.GetString());
 if(!validId(id))throw 1;
 verified=false;target=id;bound=source();inCall=false;answerId.clear();hideAfterBind=true;finish(1);return;
 }
 if(job==5){finish(v.GetBoolean()?5:6);return;}
 auto r=v.GetObject();
 if(job==9){
    if(!r.GetNamedBoolean(L"connected",false)){finish(11);return;}
    auto selection=savedSelection();
    if(selection.empty()||selection.substr(1)!=target)throw 1;
    answerId.clear();hideAfterBind=true;finish(1);return;
 }
 if(job==2){
 if(!r.GetNamedBoolean(L"connected",false)){verified=false;armed=0;throw 1;}
 inCall=r.HasKey(L"callActive")&&r.GetNamedValue(L"callActive").ValueType()==JsonValueType::Boolean&&r.GetNamedBoolean(L"callActive");
 bool protect=r.GetNamedBoolean(L"busy",true)||r.GetNamedBoolean(L"draftPresent",true)||
 r.GetNamedBoolean(L"attachmentsPresent",true)||!r.HasKey(L"callActive")||r.GetNamedValue(L"callActive").ValueType()!=JsonValueType::Boolean||r.GetNamedBoolean(L"callActive");
 bool changed=guarded!=protect;guarded=protect;
 resultText.clear();answerId.clear();
 if(r.GetNamedValue(L"latestAssistant").ValueType()==JsonValueType::Object){
 auto a=r.GetNamedObject(L"latestAssistant");
 answerId=utf(a.GetNamedString(L"id"));resultText=utf(a.GetNamedString(L"text"));
 }
 verified=true;
 if(!saveSelection()){finish(12);return;}
 if(hideAfterBind){
    hideAfterBind=false;
    if(!inCall && !r.GetNamedBoolean(L"draftPresent",true) &&
       !r.GetNamedBoolean(L"attachmentsPresent",true) && !r.GetNamedBoolean(L"busy",true)
       && armed<=GetTickCount64()){visibility(true);ShowWindow(frame,SW_HIDE);}
 }
 finish(r.GetNamedBoolean(L"busy",false)?7:2);if(changed)visibility(hidden);
 }else if(job==3){
 resultText.clear();auto list=r.GetNamedArray(L"messages");
 for(auto const& item:list){
 auto a=item.GetObject();auto line= utf(a.GetNamedString(L"text"))+"\n\n";
 if(line.size()>63000)continue;
 if(resultText.size()+line.size()>63900)resultText.clear();
 resultText+=a.GetNamedString(L"role")==L"user"?"Du: ":"Dot: ";
 resultText+=line;
 }
 finish(3);
 }else finish(r.GetNamedBoolean(L"confirmed",false)?4:8);
}
static void replace_token(wstring& code,const wchar_t* token,wstring const& value){
 auto pos=code.find(token);if(pos==wstring::npos)throw 1;
 code.replace(pos,wcslen(token),JsonValue::CreateStringValue(value).Stringify().c_str());
}
API dot_request(unsigned op,const char* p,size_t n) noexcept{
 try{
 auto page=source();
 if(op==9){
    auto selection=savedSelection();
    if(job||eventCode||selection.empty()||!official(page))return 0;
    verified=false;target=selection.substr(1);bound=page;
 }
 // A verified explicit action may supersede a read-only poll. Never retry a send.
 if(web && verified && page==bound && official(page) && op>=3 && op<=7 &&
    (job==2 || eventCode==2 || eventCode==7)){
    if(job==2){
        auto cleanup=L"delete "+slot;
        web->ExecuteScript(cleanup.c_str(),nullptr);
    }
    finish(0); // invalidate the old callback ticket
 }
 if(!web||((job||eventCode)&&op!=8)||!official(page)||(op!=1&&(page!=bound||target.empty())))return 0;
 if(!verified&&op!=1&&op!=2&&op!=9)return 0;
 if(op==7){
 ShowWindow(frame,SW_RESTORE);SetForegroundWindow(frame);
 wstring attach=js_attach;replace_token(attach,L"\"DOTTY_ID\"",target);
 return SUCCEEDED(web->ExecuteScript(attach.c_str(),nullptr));
 }
 if(op==6){
 if(dot_consent(2)!=1)return 0;
 armed=GetTickCount64()+15000;ShowWindow(frame,SW_RESTORE);SetForegroundWindow(frame);return 1;
 }
 if(op==8){
    wstring stop=js_stop;replace_token(stop,L"\"DOTTY_ID\"",target);
    return SUCCEEDED(web->ExecuteScript(stop.c_str(),nullptr));
 }
 if(op<1||(op>5&&op!=9)||n>120000)return 0;
 wstring code=op==1?js_bind:(op==2||op==9)?js_status:op==3?js_history:op==4?js_send:js_read;
 if(op!=1)replace_token(code,L"\"DOTTY_ID\"",target);
 if(op==4)replace_token(code,L"\"DOTTY_TEXT\"",wstring(to_hstring(string_view(p,n))));
 if(op==5 && (answerId.empty()||!n||string_view(p,n)!=answerId))return 0;
 if(op==5)replace_token(code,L"\"DOTTY_TEXT\"",wstring(to_hstring(answerId)));
 unsigned ticket=++serial;slot=L"window.__dotty_result_"+to_wstring(ticket);
 auto script=L"(()=>{Promise.resolve("+code+L").then(x=>"+slot+L"={x},()=>"+slot+L"={x:null});return true})()";
 job=op;waiting=true;deadline=GetTickCount64()+20000;
 auto cb=Callback<ICoreWebView2ExecuteScriptCompletedHandler>([ticket,page](HRESULT hr,LPCWSTR value)->HRESULT{
 if(ticket==serial){waiting=false;if(FAILED(hr)||!value||wcscmp(value,L"true")||source()!=page)finish(9);}
 return S_OK;});
 if(FAILED(web->ExecuteScript(script.c_str(),cb.Get()))){finish(9);return 0;}
 return 1;
 }catch(...){finish(9);return 0;}
}
API dot_poll() noexcept{
 try{
 if(eventCode){auto e=eventCode;eventCode=0;return e;}
 if(!job)return 0;
 if(GetTickCount64()>deadline){finish(9);return 0;}
 if(waiting)return 0;
 unsigned ticket=serial;waiting=true;
 auto page=source();
 auto script=L"(()=>{let a="+slot+L";if(!a)return 0;delete "+slot+L";return a.x})()";
 auto cb=Callback<ICoreWebView2ExecuteScriptCompletedHandler>([ticket,page](HRESULT hr,LPCWSTR raw)->HRESULT{
 if(ticket!=serial)return S_OK;
 waiting=false;
 try{
 if(FAILED(hr)||!raw||source()!=page||!official(page)||(job!=1&&page!=bound))throw 1;
 if(wcscmp(raw,L"0"))parse(raw);
 }catch(...){finish(9);}
 return S_OK;});
 if(FAILED(web->ExecuteScript(script.c_str(),cb.Get())))finish(9);
 }catch(...){finish(9);}
 return 0;
}
API dot_result(unsigned id,char* p,size_t n) noexcept{return copyout(id?answerId:resultText,p,n);}

#include <shellapi.h>
#include <UIAutomation.h>
#pragma comment(lib,"shell32.lib")
static HWND trayWindow;
static NOTIFYICONDATAW icon{};
static unsigned command;
static unsigned preset;
static const UINT restoreIcon=RegisterWindowMessageW(L"TaskbarCreated");
static LRESULT CALLBACK trayProc(HWND w,UINT msg,WPARAM a,LPARAM b){
 if(msg==restoreIcon){Shell_NotifyIconW(NIM_ADD,&icon);return 0;}
 if(msg==WM_HOTKEY){command=unsigned(a);return 0;}
 if(msg==WM_APP+20){
    if(b==WM_LBUTTONUP)command=1;
    if(b==WM_RBUTTONUP){
        HMENU menu=CreatePopupMenu();
        AppendMenuW(menu,MF_STRING,1,L"Chat");
        AppendMenuW(menu,MF_STRING,2,L"Dot ÃƒÂ¶ffnen");
        AppendMenuW(menu,MF_STRING,3,L"Optionen");
        POINT pt{};GetCursorPos(&pt);SetForegroundWindow(w);
        command=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,w,nullptr);
        DestroyMenu(menu);
    }
    return 0;
 }
 return DefWindowProcW(w,msg,a,b);
}
static unsigned keys(unsigned n){
 if(!trayWindow)return 3;
 UnregisterHotKey(trayWindow,1);UnregisterHotKey(trayWindow,2);
 preset=n;
 if(n==0)return 0;
 auto flags=MOD_CONTROL|MOD_ALT|MOD_SHIFT|MOD_NOREPEAT;
 if(!RegisterHotKey(trayWindow,1,flags,n==1?'D':'J')||
    !RegisterHotKey(trayWindow,2,flags,n==1?'V':'K')){
    UnregisterHotKey(trayWindow,1);UnregisterHotKey(trayWindow,2);return 3;
 }
 return n;
}
API dot_shell(unsigned op) noexcept{
 if(op==1){
    WNDCLASSW wc{};wc.lpfnWndProc=trayProc;wc.hInstance=GetModuleHandleW(nullptr);
    wc.lpszClassName=L"DottyBloodTray";RegisterClassW(&wc);
    trayWindow=CreateWindowW(wc.lpszClassName,L"",WS_POPUP,0,0,0,0,nullptr,nullptr,wc.hInstance,nullptr);
    if(!trayWindow)return 3;
    icon.cbSize=sizeof icon;icon.hWnd=trayWindow;icon.uID=1;icon.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP;
    icon.uCallbackMessage=WM_APP+20;icon.hIcon=LoadIconW(nullptr,MAKEINTRESOURCEW(32512));
    wcscpy_s(icon.szTip,L"Dotty Blood");
    Shell_NotifyIconW(NIM_ADD,&icon);
    DWORD n=0,len=sizeof n;
    RegGetValueW(HKEY_CURRENT_USER,prefs,L"ShortcutPair",RRF_RT_REG_DWORD,nullptr,&n,&len);
    return keys(n<=2?n:0);
 }
 if(op==2){
    DWORD n=(preset+1)%3;
    auto result=keys(n);
    if(result!=3)RegSetKeyValueW(HKEY_CURRENT_USER,prefs,L"ShortcutPair",REG_DWORD,&n,sizeof n);
    return result;
 }
 if(op==3){
    keys(0);Shell_NotifyIconW(NIM_DELETE,&icon);DestroyWindow(trayWindow);return 0;
 }
 if(op==4){
    HWND w=GetForegroundWindow();DWORD pid=0;GetWindowThreadProcessId(w,&pid);
    if(!w||w==frame||pid!=GetCurrentProcessId()||w==trayWindow)return 0;
    // Never inject a global voice-typing shortcut into an unrelated field.
    Ptr<IUIAutomation> automation;
    Ptr<IUIAutomationElement> focused;
    CONTROLTYPEID type=0;int owner=0;BOOL keyboard=FALSE;
    if(FAILED(CoCreateInstance(CLSID_CUIAutomation,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&automation)))||
       FAILED(automation->GetFocusedElement(&focused))||!focused||
       FAILED(focused->get_CurrentProcessId(&owner))||owner!=int(pid)||
       FAILED(focused->get_CurrentControlType(&type))||type!=UIA_EditControlTypeId||
       FAILED(focused->get_CurrentHasKeyboardFocus(&keyboard))||!keyboard||
       GetForegroundWindow()!=w)return 0;
    INPUT events[4]{};
    for(int i=0;i<4;i++){events[i].type=INPUT_KEYBOARD;events[i].ki.wVk=i==0||i==3?VK_LWIN:'H';if(i>=2)events[i].ki.dwFlags=KEYEVENTF_KEYUP;}
    return SendInput(4,events,sizeof(INPUT))==4;
 }
 unsigned ev=command;command=0;return ev;
}
API dot_voicepref(unsigned mode,unsigned index) noexcept{
 try{
    if(mode<4||mode==6||mode==7){
        if(index<voices.size()){
            auto id=voices[index].Id();
            RegSetKeyValueW(HKEY_CURRENT_USER,prefs,L"VoiceId",REG_SZ,id.c_str(),DWORD((id.size()+1)*sizeof(wchar_t)));
        }else RegDeleteKeyValueW(HKEY_CURRENT_USER,prefs,L"VoiceId");
        return RegSetKeyValueW(HKEY_CURRENT_USER,prefs,L"SpeechMode",REG_DWORD,&mode,sizeof mode)==ERROR_SUCCESS;
    }
    if(mode==4){
        DWORD value=0,n=sizeof value;
        if(RegGetValueW(HKEY_CURRENT_USER,prefs,L"SpeechMode",RRF_RT_REG_DWORD,nullptr,&value,&n)!=ERROR_SUCCESS)return 6;
        return (value<4||value==6||value==7)?value:6;
    }
    wchar_t id[2048]{};DWORD n=sizeof id;
    if(RegGetValueW(HKEY_CURRENT_USER,prefs,L"VoiceId",RRF_RT_REG_SZ,nullptr,id,&n)==ERROR_SUCCESS)
        for(unsigned i=0;i<voices.size();i++)if(voices[i].Id()==id)return i;
 }catch(...){}
 return unsigned(voices.size());
}

#pragma comment(lib,"gdi32.lib")
API dot_scale(unsigned value) noexcept{
 DWORD n=sizeof value;
 if(value>=50 && value<=150)RegSetKeyValueW(HKEY_CURRENT_USER,prefs,L"Scale",REG_DWORD,&value,n);
 if(RegGetValueW(HKEY_CURRENT_USER,prefs,L"Scale",RRF_RT_REG_DWORD,nullptr,&value,&n)!=ERROR_SUCCESS)return 100;
 return value>=50&&value<=150?value:100;
}
#include <commctrl.h>
#pragma comment(lib,"comctl32.lib")
// The Blood view owns the pixels. The host clips the native window to those pixels.
namespace {
HWND petWindow{};
std::string petGrid;
bool overPet=false, movingPet=false;
POINT downPet{}, originPet{};
unsigned petSize=0;
RECT lastPet{};
void clipPet(){
 RECT r{};
 if(!petWindow||!GetClientRect(petWindow,&r)||petGrid.size()!=676)return;
 int w=r.right,h=r.bottom;
 double dpi=GetDpiForWindow(petWindow)/96.;
 double scale=petSize/100.*dpi;
 int art=int(130.*134./136.*scale+.5);
 bool folded=w<300*dpi;
 int left=w-int(136.0441*scale+.5),top=folded?int(25.96*scale+.5):h-int(38.95*scale+.5)-art;
 HRGN region=CreateRectRgn(0,0,0,0);
 auto add=[&](int x,int y,int a,int b){
   HRGN row=CreateRectRgn(x,y,a,b);CombineRgn(region,region,row,RGN_OR);DeleteObject(row);
 };
 if(!folded){
    if(h>art+450*dpi){DeleteObject(region);SetWindowRgn(petWindow,nullptr,TRUE);return;}
    int edge=top-int(25.96*scale);
    add(6,0,w-6,edge);add(0,6,w,edge-6);
    for(int j=0;j<4;j++)add(w-int(72*scale)-22,edge+4*j,w-int(72*scale)+16-8*j,edge+4*j+4);
 }
 for(int y=0;y<26;y++){
   for(int x=0;x<26;){
     if(petGrid[y*26+x]=='0'){x++;continue;}
     int a=x;while(x<26&&petGrid[y*26+x]!='0')x++;
     add(left+(a*art+13)/26,top+(y*art+13)/26,left+(x*art+13)/26,top+((y+1)*art+13)/26);
   }
 }
 if(overPet)add(w-int(138*scale),h-int(39*scale),w-3,h);
 if(!SetWindowRgn(petWindow,region,TRUE))DeleteObject(region);
}
LRESULT CALLBACK petProc(HWND w,UINT msg,WPARAM a,LPARAM b,UINT_PTR,DWORD_PTR){
 if(msg==WM_WINDOWPOSCHANGING){
    auto pos=reinterpret_cast<WINDOWPOS*>(b);
    if(!(pos->flags&SWP_NOSIZE)){
        RECT r{},work{};GetWindowRect(w,&r);SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
        if(r.right>r.left && r.bottom>r.top){
            pos->flags&=~SWP_NOMOVE;
            pos->x=std::max(work.left,std::min(work.right-LONG(pos->cx),r.right-pos->cx));
            pos->y=std::max(work.top,std::min(work.bottom-LONG(pos->cy),r.bottom-pos->cy));
        }
    }
 }
 if(msg==WM_SIZE)clipPet();
 if(msg==WM_MOUSEMOVE){
   if(!overPet){overPet=true;clipPet();}
   TRACKMOUSEEVENT t{sizeof t,TME_LEAVE,w,0};TrackMouseEvent(&t);
   if(movingPet&&(a&MK_LBUTTON)){
      POINT pt;GetCursorPos(&pt);
      int dx=pt.x-downPet.x,dy=pt.y-downPet.y;
      if(abs(dx)+abs(dy)>5)SetWindowPos(w,nullptr,originPet.x+dx,originPet.y+dy,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
   }
 }
 if(msg==WM_LBUTTONDOWN){
   RECT r;GetWindowRect(w,&r);
   if(r.right-r.left<=int(230*GetDpiForWindow(w)/96.)&&HIWORD(b)<r.bottom-r.top-44){
     GetCursorPos(&downPet);originPet={r.left,r.top};movingPet=true;
   }
 }
 if(msg==WM_LBUTTONUP||msg==WM_CAPTURECHANGED)movingPet=false;
 if(msg==WM_MOUSELEAVE)SetTimer(w,7129,450,nullptr);
 if(msg==WM_TIMER&&a==7129){
   POINT pt;GetCursorPos(&pt);RECT r;GetWindowRect(w,&r);
   if(!PtInRect(&r,pt)){overPet=false;clipPet();KillTimer(w,7129);}
   return 0;
 }
 if(msg==WM_NCDESTROY){RemoveWindowSubclass(w,petProc,1);petWindow=nullptr;}
 return DefSubclassProc(w,msg,a,b);
}
}
API dot_shape(unsigned size,const char* bytes,size_t n) noexcept{
 if(n!=676||size<50||size>150)return 0;
 if(!petWindow){
    EnumThreadWindows(GetCurrentThreadId(),[](HWND w,LPARAM)->BOOL{
       wchar_t title[64]{};GetWindowTextW(w,title,64);
       if(wcscmp(title,L"Dotty Blood Preview"))return TRUE;
       petWindow=w;return FALSE;
    },0);
    if(!petWindow)return 0;
    SetWindowSubclass(petWindow,petProc,1,0);
    RECT r,work;GetWindowRect(petWindow,&r);SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
    SetWindowPos(petWindow,HWND_TOPMOST,work.right-(r.right-r.left)-38,work.bottom-(r.bottom-r.top)-38,0,0,SWP_NOSIZE|SWP_NOACTIVATE);
 }
 RECT r{};GetClientRect(petWindow,&r);
 if(size!=petSize||petGrid!=std::string_view(bytes,n)||!EqualRect(&r,&lastPet)){
    petSize=size;petGrid.assign(bytes,n);lastPet=r;clipPet();
 }
 return 1;
}
