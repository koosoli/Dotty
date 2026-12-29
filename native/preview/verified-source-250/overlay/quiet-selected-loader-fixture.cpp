#define DOTTY_VISUAL_TAP_FIXTURE 1
#include "preview_visual.hpp"
#include "runtime-core.h"
#include <winrt/base.h>
#include <filesystem>
#include <string_view>
int wmain(int argc,wchar_t**argv){if(argc!=2||std::wstring_view(argv[1])!=L"--selected-corrupt")return 1;winrt::init_apartment(winrt::apartment_type::single_threaded);if(blood_thread_enter()!=0)return 2;int result=0;{
 wchar_t path[32768]{};auto n=GetModuleFileNameW(nullptr,path,32768);if(!n||n>=32768)result=3;else{auto dir=std::filesystem::path(path).parent_path();dotty_preview::PreviewVisualHost visual;auto fg=GetForegroundWindow();auto safe=[&]{return GetForegroundWindow()==fg&&(!visual.visualHwnd()||(!IsWindowVisible(visual.visualHwnd())&&GetFocus()!=visual.visualHwnd()))&&(!visual.inputHwnd()||(!IsWindowVisible(visual.inputHwnd())&&GetFocus()!=visual.inputHwnd()));};
  if(!visual.init(GetModuleHandleW(nullptr),dir/L"atlas",[](auto const&){} )||!safe())result=4;else{auto corrupt=visual.quietIdleKey(135,true,96,false),other=visual.quietIdleKey(135,true,96,true);if(!corrupt||!other||!safe())result=5;else if(visual.fixtureColdFrame(*corrupt)||!safe())result=6;else if(!visual.fixtureColdFrame(*other)||!safe())result=7;else{visual.hideAndRelease();if(!safe())result=8;}}
 visual.destroy();}}
 blood_thread_leave();return result;}