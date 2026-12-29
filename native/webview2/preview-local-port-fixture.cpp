#define _WIN32_WINNT 0x0A00
#include "local-preview-port.hpp"
#include <cassert>
#include <iostream>
#include <functional>
using namespace dotty_preview;
static bool wait(std::function<bool()> done,DWORD timeout=25000){auto end=GetTickCount64()+timeout;while(!done()&&GetTickCount64()<end){MSG m;while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){if(m.message==WM_QUIT)return false;TranslateMessage(&m);DispatchMessageW(&m);}MsgWaitForMultipleObjectsEx(0,nullptr,20,QS_ALLINPUT,MWMO_INPUTAVAILABLE);}return done();}
int wmain(int argc,wchar_t**argv){
 if(argc!=2||GetFileAttributesW(argv[1])!=INVALID_FILE_ATTRIBUTES)return 2;winrt::init_apartment(winrt::apartment_type::single_threaded);
 auto root=std::filesystem::path(argv[0]).parent_path();if(root.empty())root=std::filesystem::current_path();auto assets=root/L"preview-ui-assets";
 assert(local_assets_ok(assets));assert(!local_resource(L"https://dotty-ui.invalid/private.json"));assert(!local_resource(L"https://chatgpt.com/dots/test"));assert(local_resource(L"https://dotty-ui.invalid/avatar.html"));
 HWND h=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,L"STATIC",L"Hidden isolated local preview port test",WS_POPUP,0,0,550,750,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);assert(h&&!IsWindowVisible(h));
 HWND foreground=GetForegroundWindow();auto p=std::make_shared<LocalPreviewPort>();bool ready=false,completed=false;p->bounds({0,0,550,750});
 assert(p->open(h,assets,argv[1],L"native_local_preview_fixture_nonce_1234",[&](bool ok){ready=ok;completed=true;}));assert(wait([&]{return completed;}));if(!ready){std::cerr<<"Native local actual controller did not initialize\n";return 3;}
 assert(p->ready()&&p->hidden());std::optional<LocalRequest> initial;
 assert(wait([&]{if(!initial)initial=p->pop();return initial.has_value();}));assert(initial->op==LocalOp::state);
 std::ifstream in(root/L"preview-state.json",std::ios::binary);assert(in);std::string bytes((std::istreambuf_iterator<char>(in)),{});auto state=JsonObject::Parse(to_hstring(bytes));assert(p->respond(*initial,state,p->boundary().generation()));assert(p->publish(state));
 assert(!p->boundary().receive({2,L"https://dotty-ui.invalid/avatar.html",L"https://dotty-ui.invalid/avatar.html",false},L"{}"));assert(!p->respond(*initial,state,p->boundary().generation()+1));
 assert(p->hidden()&&!IsWindowVisible(h)&&GetForegroundWindow()!=h&&!IsChild(h,GetForegroundWindow()));p->close();assert(!p->ready());DestroyWindow(h);
 std::cout<<"Actual hidden production-shaped local system WebView port initialized, original UI state IPC received, exact source and stale response denied, no focus/visible/account.\n";return 0;
}
