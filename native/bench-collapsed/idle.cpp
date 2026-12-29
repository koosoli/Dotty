// Synthetic native collapsed host only, never shows or activates a window.
#include "../webview2/shell.cpp"
#include "../static-atlas/native/atlas_host.hpp"
#include "avatar.h"
#include <fstream>
#include <filesystem>
#include <iterator>
#include <iostream>
using namespace dotty_shell;
static std::vector<std::uint8_t> read(const wchar_t* name){
 std::ifstream f(std::filesystem::path(name),std::ios::binary);
 if(!f.good())return {};
 return {std::istreambuf_iterator<char>(f),{}};
}
static LRESULT CALLBACK idle_proc(HWND w,UINT m,WPARAM a,LPARAM b){
 if(m==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
 return DefWindowProcW(w,m,a,b);
}
int wmain(int argc,wchar_t**argv){
 if(argc!=4)return 2;
 winrt::init_apartment();if(blood_thread_enter()!=0)return 3;
 GUID guid{};if(FAILED(CoCreateGuid(&guid)))return 4;
 wchar_t key[64]{};StringFromGUID2(guid,key,64);
 OwnerInstance instance;if(instance.acquire(L"synthetic-idle-"+std::wstring(key).substr(1,36),true)!=InstanceRole::primary)return 5;
 Coordinator coordinator;ShellLifecycle life(coordinator);
 if(!life.start(true,true)||life.snapshot().state!=State::dormant)return 6;
 auto base=read(argv[1]),reference=read(argv[2]);std::vector<std::uint8_t> rgba;
 dotty::MemoryDib visual,interactive;
 if(!dotty::composeStaticFixture(0,0,75,base,rgba,visual,interactive)||rgba!=reference)return 7;
 WNDCLASSW c{};c.lpfnWndProc=idle_proc;c.hInstance=GetModuleHandleW(nullptr);c.lpszClassName=L"DottyNativeIdleMeasurement";
 if(!RegisterClassW(&c))return 8;
 HWND a=CreateWindowExW(dotty::VisualExStyle,c.lpszClassName,L"Synthetic native visual",dotty::PetStyle,0,0,108,145,nullptr,nullptr,c.hInstance,nullptr);
 HWND b=CreateWindowExW(dotty::InteractiveExStyle,c.lpszClassName,L"Synthetic native body",dotty::PetStyle,0,0,108,145,nullptr,nullptr,c.hInstance,nullptr);
 auto safe=[&]{return a&&b&&!IsWindowVisible(a)&&!IsWindowVisible(b)&&GetForegroundWindow()!=a&&GetForegroundWindow()!=b;};
 if(!safe()||!visual.present(a,{0,0})||!interactive.present(b,{0,0})||!safe())return 9;
 unsigned seconds=unsigned(_wtoi(argv[3]));if(seconds<3||seconds>30)return 10;
 std::cout<<"READY native pixels "<<rgba.size()/4<<std::endl;
 auto deadline=GetTickCount64()+seconds*1000ull;
 while(GetTickCount64()<deadline){
  if(!safe()||life.snapshot().state!=State::dormant)return 11;
  MsgWaitForMultipleObjectsEx(0,nullptr,100,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
  MSG m;while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}
 }
 DestroyWindow(b);DestroyWindow(a);blood_thread_leave();
 std::cout<<"PASS hidden and exact, no WebView, tray/hotkey/account"<<std::endl;return 0;
}
