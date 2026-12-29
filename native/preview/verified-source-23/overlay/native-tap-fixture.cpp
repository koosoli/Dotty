#define _WIN32_WINNT 0x0A00
#define DOTTY_VISUAL_TAP_FIXTURE 1
#include "preview_visual.hpp"
#include "build/hit.h"
#include <cassert>
#include <iostream>
using namespace dotty_preview;
int wmain(int argc,wchar_t**argv){
 if(argc!=2)return 2;assert(blood_thread_enter()==0);
 PreviewVisualHost host;std::vector<PreviewIntent> seen;
 assert(host.init(GetModuleHandleW(nullptr),argv[1],[&](auto const& i){seen.push_back(i);}));
 for(unsigned dpi: {96u,144u}){
  auto k=host.idleKey(0,0,135,dpi,false);assert(k);
  // Actual production window procedure, hidden: no capture/no activation.
  seen.clear();assert(host.fixtureTap(*k,1));assert(seen.size()==1&&seen[0].kind==PreviewIntentKind::Chat);
  seen.clear();assert(host.fixtureTap(*k,1,true));assert(seen.empty());
  k->phase=1;k->elapsed=300;
  struct Expected{unsigned hit;PreviewIntentKind intent;};
  for(auto e:{Expected{2,PreviewIntentKind::Chat},Expected{3,PreviewIntentKind::Voice},Expected{4,PreviewIntentKind::Vision},Expected{5,PreviewIntentKind::Brain},Expected{6,PreviewIntentKind::Coding},Expected{7,PreviewIntentKind::Settings}}){
   seen.clear();assert(host.fixtureTap(*k,e.hit));assert(seen.size()==1&&seen[0].kind==e.intent);
  }
 }
 host.destroy();assert(blood_last_trap_code()==0);blood_thread_leave();
 std::cout<<"PASS actual hidden production native WndProc: 14 body/tool taps and 2 leave-before-up cancels; no foreground capture, no live pointer or visible window.\n";
}
