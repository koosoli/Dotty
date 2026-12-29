#include "shell.cpp"
#include <iostream>
using namespace dotty_shell;
static ShellLifecycle* shell=nullptr;
static unsigned panel_events=0;
static LRESULT CALLBACK fixture_proc(HWND w,UINT m,WPARAM a,LPARAM b){
 if(shell&&m==WM_HOTKEY&&HotkeyPort::matches(91,MOD_CONTROL|MOD_SHIFT,VK_F23,a,b,true)){
  auto r=shell->event(Intent::hotkey_toggle,{true,true});if(r==Effect::show_panel_noactivate||r==Effect::hide_panel)panel_events++;return 0;
 }
 if(shell&&m==TrayMessage&&TrayPort::classify(19,a,b,true)==PanelEvent::toggle_noactivate){
  auto r=shell->event(Intent::tray_toggle,{true,true});if(r==Effect::show_panel_noactivate||r==Effect::hide_panel)panel_events++;return 0;
 }
 return DefWindowProcW(w,m,a,b);
}
int wmain(int argc,wchar_t** argv){
 winrt::init_apartment();
 if(argc==3&&wstring_view(argv[1])==L"--secondary"){
  OwnerInstance secondary;if(secondary.acquire(argv[2],true)!=InstanceRole::secondary)return 2;
  if(secondary.request_primary(false)||!secondary.request_primary(true))return 3;
  return 0;
 }
 GUID guid{};assert(SUCCEEDED(CoCreateGuid(&guid)));wchar_t text[64]{};StringFromGUID2(guid,text,64);
 wstring scope=L"synthetic-shell-"+wstring(text).substr(1,36);
 // Same OS user, unique fixture mutex/event (not existing product instance).
 OwnerInstance primary;assert(primary.acquire(scope,false)==InstanceRole::blocked);
 assert(primary.acquire(scope,true)==InstanceRole::primary&&primary.wait_handle());
 OwnerInstance duplicate;assert(duplicate.acquire(scope,true)==InstanceRole::secondary);assert(!duplicate.request_primary(false));assert(!primary.consume_wake());
 wchar_t exe[32768]{};auto n=GetModuleFileNameW(nullptr,exe,32768);assert(n>0&&n<32768);
 wstring cmd=L"\""+wstring(exe)+L"\" --secondary "+scope;
 STARTUPINFOW si{};si.cb=sizeof si;PROCESS_INFORMATION pi{};
 assert(CreateProcessW(exe,cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi));
 Handle process(pi.hProcess),thread(pi.hThread);
 assert(WaitForSingleObject(process.h,10000)==WAIT_OBJECT_0);DWORD ec=0;assert(GetExitCodeProcess(process.h,&ec)&&ec==0);
 assert(primary.consume_wake()&&!primary.consume_wake());
 // Real Win32 hidden event loop, synthetic posted tray/hotkey messages only.
 // Never register a global shortcut or add a real notification icon in fixture.
 auto foreground=GetForegroundWindow();WNDCLASSW wc{};wc.lpfnWndProc=fixture_proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"DottyNativeShellHiddenFixture";
 assert(RegisterClassW(&wc));HWND hidden=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,wc.lpszClassName,L"Synthetic shell only",WS_POPUP,0,0,100,100,nullptr,nullptr,wc.hInstance,nullptr);
 assert(hidden&&!IsWindowVisible(hidden));
 Coordinator c;ShellLifecycle life(c);shell=&life;
 assert(!life.start(false,true));assert(life.start(true,true));assert(life.snapshot().state==State::dormant);
 assert(life.event(Intent::restore_opt_in,{true,false})==Effect::none);
 assert(life.event(Intent::owner_connect,{false,true})==Effect::none);
 assert(life.event(Intent::owner_connect,{true,false})==Effect::none);
 assert(life.event(Intent::owner_connect,{true,true})==Effect::show_original);
 const wstring id=L"0123456789abcdef~abcdef01234567",url=L"https://chatgpt.com/dots/"+id;
 assert(!life.select(id,false,false));assert(life.select(id,true,false));
 assert(life.event(Intent::restore_opt_in,{true,false})==Effect::none);
 assert(life.event(Intent::second_instance,{true,false})==Effect::show_panel_noactivate);
 assert(life.snapshot().state==State::dormant&&!c.snapshot().pending);
 assert(HotkeyPort::safe(MOD_CONTROL|MOD_SHIFT,VK_F23));assert(!HotkeyPort::safe(0,VK_F23));
 assert(!HotkeyPort::matches(91,MOD_CONTROL|MOD_SHIFT,VK_F23,92,MAKELPARAM(MOD_CONTROL|MOD_SHIFT,VK_F23),true));
 assert(TrayPort::classify(19,0,MAKELPARAM(NIN_SELECT,20),true)==PanelEvent::none);
 assert(TrayPort::classify(19,0,MAKELPARAM(NIN_SELECT,19),false)==PanelEvent::none);
 assert(PostMessageW(hidden,WM_HOTKEY,91,MAKELPARAM(MOD_CONTROL|MOD_SHIFT,VK_F23)));
 assert(PostMessageW(hidden,TrayMessage,0,MAKELPARAM(NIN_SELECT,19)));
 MSG m;while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}
 assert(panel_events==2&&life.snapshot().state==State::dormant&&!IsWindowVisible(hidden));
 assert(!life.controller_opened(10,L"owner_command_nonce_1234"));
 assert(life.event(Intent::owner_send,{true,true})==Effect::start_hidden_controller);
 assert(life.event(Intent::owner_send,{true,true})==Effect::none&&!c.snapshot().pending);
 assert(life.event(Intent::quit,{true,true})==Effect::review_required);
 assert(life.controller_opened(10,L"owner_command_nonce_1234"));
 Source src{10,url,true};assert(c.navigation_complete(src));
 // Until verified current status, do not release controller or quit quietly.
 assert(life.event(Intent::sleep,{true,true})==Effect::review_required);
 auto check=c.begin({Op::status},src,0);assert(check.command);assert(c.dispatch(check.command->stamp,src));
 const wchar_t* good=LR"({"connected":true,"ready":true,"busy":false,"draftPresent":false,"attachmentsPresent":false,"atLatest":true,"workingIndicator":false,"pendingUser":false,"callActive":false,"latestAssistant":null,"latestUser":null,"languageCard":null,"imageId":null})";
 assert(c.complete(check.command->stamp,src,good,1)==Finish::read);
 assert(life.event(Intent::sleep,{true,true,true})==Effect::review_required);
 assert(life.event(Intent::sleep,{true,true,false,true})==Effect::review_required);
 assert(life.event(Intent::sleep,{true,true})==Effect::close_controller);
 assert(life.controller_lost(10,false)&&life.snapshot().state==State::dormant);
 assert(life.event(Intent::owner_connect,{true,true})==Effect::start_hidden_controller);
 assert(life.controller_opened(11,L"owner_command_nonce_2345"));assert(c.navigation_complete({11,url,true}));
 assert(life.controller_lost(11,true)&&life.snapshot().state==State::failed);
 assert(life.event(Intent::restore_opt_in,{true,false})==Effect::none); // no crash auto-retry
 assert(life.event(Intent::quit,{true,true})==Effect::quit);
 // Saved owner opt-in can start once at launch, no implicit default.
 Coordinator restore;ShellLifecycle saved(restore);assert(saved.start(true,true));assert(saved.select(id,true,true));
 assert(saved.event(Intent::restore_opt_in,{true,false})==Effect::start_hidden_controller);assert(saved.event(Intent::restore_opt_in,{true,false})==Effect::none);
 saved.controller_failed();assert(saved.snapshot().state==State::failed);
 assert(saved.event(Intent::restore_opt_in,{true,false})==Effect::none);
 assert(!IsWindowVisible(hidden)&&GetAncestor(GetForegroundWindow(),GA_ROOT)!=hidden);
 shell=nullptr;DestroyWindow(hidden);UnregisterClassW(wc.lpszClassName,wc.hInstance);
 std::cout<<"Owner SID/session singleton (actual hidden secondary process), hidden shell events, lazy connection and safe lifecycle fixtures passed. Foreground unrelated change "<<(GetForegroundWindow()!=foreground)<<". No tray/hotkey registered or WebView started.\n";
}
