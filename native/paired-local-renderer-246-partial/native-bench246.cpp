#define _WIN32_WINNT 0x0A00
#define DOTTY_PREVIEW_FIXTURE 1
#include "local-preview-port.hpp"
#include "preview-placement.hpp"
#include <cassert>
#include <iostream>
#include <functional>
using namespace dotty_preview;
static bool wait(std::function<bool()> done,DWORD timeout=25000){auto end=GetTickCount64()+timeout;while(!done()&&GetTickCount64()<end){MSG m;while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){if(m.message==WM_QUIT)return false;TranslateMessage(&m);DispatchMessageW(&m);}MsgWaitForMultipleObjectsEx(0,nullptr,20,QS_ALLINPUT,MWMO_INPUTAVAILABLE);}return done();}
int wmain(int argc,wchar_t**argv){
 if(argc!=2||GetFileAttributesW(argv[1])!=INVALID_FILE_ATTRIBUTES)return 2;
 winrt::init_apartment(winrt::apartment_type::single_threaded);assert(blood_thread_enter()==0);
 {
 auto root=std::filesystem::path(argv[0]).parent_path();assert(root.filename().wstring().starts_with(L"dotty-bench246-"));auto assets=root/L"preview-ui-assets";assert(local_assets_ok(assets));
 std::ifstream in(root/L"paired-state.json",std::ios::binary);assert(in);std::string bytes((std::istreambuf_iterator<char>(in)),{});auto state=JsonObject::Parse(to_hstring(bytes));auto prefs=state.GetNamedObject(L"preferences");assert(!state.GetNamedBoolean(L"connected")&&state.GetNamedString(L"panel")==L"none"&&prefs.GetNamedNumber(L"size")==135);
 auto base=launch::logicalPanel(L"none",135);
 HWND h=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_NOREDIRECTIONBITMAP,L"STATIC",L"Hidden local benchmark",WS_POPUP,0,0,base.w,base.h,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);assert(h&&!IsWindowVisible(h)&&GetDpiForWindow(h)==96);
 auto p=std::make_shared<LocalPreviewPort>();bool ready=false,completed=false;p->bounds({0,0,base.w,base.h});
 assert(p->open(h,assets,argv[1],L"native_benchmark_fixture_nonce_135", [&](bool ok){ready=ok;completed=true;}));assert(wait([&]{p->poll();return completed;})&&ready&&p->hidden()&&p->compositionReady());
 std::optional<LocalRequest> initial;assert(wait([&]{if(!initial)initial=p->pop();return initial.has_value();}));assert(initial->op==LocalOp::state&&p->respond(*initial,state,p->boundary().generation())&&p->publish(state));
 std::wstring probe;bool done=false;assert(p->fixtureBenchProbe([&](auto v){probe=v;done=true;}));assert(wait([&]{return done;},5000)&&!probe.empty());
 auto v=JsonObject::Parse(probe);assert(v.GetNamedString(L"panel")==L"none"&&!v.GetNamedBoolean(L"focus")&&!v.GetNamedBoolean(L"hover")&&v.GetNamedBoolean(L"drafts")&&v.GetNamedNumber(L"dpr")==1);
 std::vector<DWORD> ids;assert(p->fixtureBenchProcesses(ids));std::cout<<"PROBE "<<winrt::to_string(probe)<<"\nREADY";for(auto id:ids)std::cout<<" "<<id;std::cout<<std::endl;
 auto end=GetTickCount64()+18000;
 while(GetTickCount64()<end){assert(!IsWindowVisible(h)&&GetForegroundWindow()!=h&&!IsChild(h,GetForegroundWindow())&&p->hidden());p->poll();wait([]{return false;},100);}
 p->close();assert(!p->ready());DestroyWindow(h);std::cout<<"PASS hidden local source benchmark"<<std::endl;
 }
 blood_thread_leave();winrt::uninit_apartment();return 0;
}
