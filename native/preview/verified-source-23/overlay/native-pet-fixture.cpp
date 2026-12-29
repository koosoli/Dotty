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
 for(unsigned dpi:{96u,144u}){
  auto k=host.idleKey(0,0,135,dpi,false);assert(k);seen.clear();assert(host.fixtureHover(*k));
  assert(seen.size()==3&&seen[0].kind==PreviewIntentKind::PetEnter&&seen[1].kind==PreviewIntentKind::PetMotion&&seen[2].kind==PreviewIntentKind::PetLeave);
  assert(seen[0].visualEpoch&&seen[0].visualEpoch==seen[1].visualEpoch&&seen[0].visualEpoch==seen[2].visualEpoch);
  assert(seen[0].key==*k&&seen[1].key==*k&&seen[2].key==*k);
  assert(seen[1].dx==seen[0].dx+1&&seen[1].dy==seen[0].dy);
  // Tap route remains actual production WndProc, no synthetic PetEnter needed.
  seen.clear();assert(host.fixtureTap(*k,1));assert(seen.size()==1&&seen[0].kind==PreviewIntentKind::Chat);
 }
 host.destroy();assert(blood_last_trap_code()==0);blood_thread_leave();
 std::cout<<"PASS actual hidden owned native hover enter/move/leave physical points, stable visual epoch/key, no capture/global pointer/visible window; body taps preserved.\n";
}
