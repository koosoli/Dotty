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
static void speak(VoiceInformation voice,hstring text,unsigned ticket){
 try{
 init_apartment();
 SpeechSynthesizer synth;
 synth.Voice(voice);
 auto stream=synth.SynthesizeTextToStreamAsync(text).get();
 lock_guard<mutex> g(audioLock);
 if(ticket!=playbackTicket)return;
 if(player)player.Close();
 player=MediaPlayer();
 player.Source(Windows::Media::Core::MediaSource::CreateFromStream(stream,stream.ContentType()));
 player.Play();
 }catch(...){}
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
API dot_speak(unsigned i,const char* p,size_t n) noexcept{
 try{
 if(i>=voices.size()||!n||n>64000)return 0;
 lock_guard<mutex> g(audioLock);
 thread(speak,voices[i],to_hstring(string_view(p,n)),++playbackTicket).detach();return 1;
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
 armed=0;guarded=true;if(job)finish(9);return e->put_Cancel(!ok);
 });
 auto pop=Callback<ICoreWebView2NewWindowRequestedEventHandler>([](auto*,ICoreWebView2NewWindowRequestedEventArgs* e)->HRESULT{return e->put_Handled(TRUE);});
 auto perm=Callback<ICoreWebView2PermissionRequestedEventHandler>([](auto*,ICoreWebView2PermissionRequestedEventArgs* e)->HRESULT{
 e->put_State(COREWEBVIEW2_PERMISSION_STATE_DENY);
 Ptr<ICoreWebView2PermissionRequestedEventArgs3> extra;
 if(FAILED(e->QueryInterface(IID_PPV_ARGS(&extra)))||FAILED(extra->put_SavesInProfile(FALSE)))return S_OK;
 COREWEBVIEW2_PERMISSION_KIND k{};BOOL gesture=FALSE;LPWSTR p=nullptr;
 e->get_Uri(&p);e->get_PermissionKind(&k);e->get_IsUserInitiated(&gesture);
 bool ok=p&&official(p)&&gesture&&k==COREWEBVIEW2_PERMISSION_KIND_MICROPHONE&&
 GetTickCount64()<armed&&!target.empty()&&source()==bound&&IsWindowVisible(frame)&&dot_consent(2)==1;
 CoTaskMemFree(p);
 if(ok){armed=0;e->put_State(COREWEBVIEW2_PERMISSION_STATE_ALLOW);}
 return S_OK;
 });
 if(FAILED(web->add_NavigationStarting(nav.Get(),&t))||FAILED(web->add_NewWindowRequested(pop.Get(),&t))||
 FAILED(web->add_PermissionRequested(perm.Get(),&t))){finish(9);return;}
 resize();web->Navigate(L"https://chatgpt.com/dots");
}
API dot_open() noexcept{
 try{
 if(!frame){
 WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpfnWndProc=windowProc;wc.lpszClassName=L"DottyBloodWeb";
 wc.hCursor=LoadCursor(nullptr,IDC_ARROW);RegisterClassW(&wc);
 frame=CreateWindowW(wc.lpszClassName,L"Dotty / ChatGPT",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,960,720,nullptr,nullptr,wc.hInstance,nullptr);
 if(!frame)return 0;
 }
 ShowWindow(frame,SW_RESTORE);SetForegroundWindow(frame);
 if(controller||initializing)return 1;
 wchar_t path[MAX_PATH];auto n=GetEnvironmentVariableW(L"LOCALAPPDATA",path,MAX_PATH);
 if(!n||n>=MAX_PATH)return 0;
 auto init=Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>([](HRESULT hr,ICoreWebView2Environment* env)->HRESULT{
 if(FAILED(hr)||!env){initializing=false;finish(9);return S_OK;}
 auto ready=Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>([](HRESULT hr,ICoreWebView2Controller* c)->HRESULT{
 initializing=false;
 if(FAILED(hr)||!c||FAILED(c->get_CoreWebView2(&web))){finish(9);return S_OK;}
 controller=c;setup();visibility(!IsWindowVisible(frame));return S_OK;});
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
 if(id.size()<8||id.size()>512||id.find_first_not_of(L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._~-")!=wstring::npos)throw 1;
 target=id;bound=source();inCall=false;answerId.clear();finish(1);return;
 }
 if(job==5){finish(v.GetBoolean()?5:6);return;}
 auto r=v.GetObject();
 if(job==2){
 if(!r.GetNamedBoolean(L"connected",false))throw 1;
 inCall=r.HasKey(L"callActive")&&r.GetNamedValue(L"callActive").ValueType()==JsonValueType::Boolean&&r.GetNamedBoolean(L"callActive");
 bool protect=r.GetNamedBoolean(L"busy",true)||r.GetNamedBoolean(L"draftPresent",true)||
 r.GetNamedBoolean(L"attachmentsPresent",true)||!r.HasKey(L"callActive")||r.GetNamedValue(L"callActive").ValueType()!=JsonValueType::Boolean||r.GetNamedBoolean(L"callActive");
 bool changed=guarded!=protect;guarded=protect;
 resultText.clear();answerId.clear();
 if(r.GetNamedValue(L"latestAssistant").ValueType()==JsonValueType::Object){
 auto a=r.GetNamedObject(L"latestAssistant");
 answerId=utf(a.GetNamedString(L"id"));resultText=utf(a.GetNamedString(L"text"));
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
 if(!web||((job||eventCode)&&op!=8)||!official(page)||(op!=1&&(page!=bound||target.empty())))return 0;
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
 if(op<1||op>5||n>120000)return 0;
 wstring code=op==1?js_bind:op==2?js_status:op==3?js_history:op==4?js_send:js_read;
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
        AppendMenuW(menu,MF_STRING,2,L"Dot öffnen");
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
    if(mode<4){
        if(index<voices.size()){
            auto id=voices[index].Id();
            RegSetKeyValueW(HKEY_CURRENT_USER,prefs,L"VoiceId",REG_SZ,id.c_str(),DWORD((id.size()+1)*sizeof(wchar_t)));
        }else RegDeleteKeyValueW(HKEY_CURRENT_USER,prefs,L"VoiceId");
        return RegSetKeyValueW(HKEY_CURRENT_USER,prefs,L"SpeechMode",REG_DWORD,&mode,sizeof mode)==ERROR_SUCCESS;
    }
    if(mode==4){
        DWORD value=0,n=sizeof value;
        RegGetValueW(HKEY_CURRENT_USER,prefs,L"SpeechMode",RRF_RT_REG_DWORD,nullptr,&value,&n);
        return value<4?value:0;
    }
    wchar_t id[2048]{};DWORD n=sizeof id;
    if(RegGetValueW(HKEY_CURRENT_USER,prefs,L"VoiceId",RRF_RT_REG_SZ,nullptr,id,&n)==ERROR_SUCCESS)
        for(unsigned i=0;i<voices.size();i++)if(voices[i].Id()==id)return i;
 }catch(...){}
 return unsigned(voices.size());
}