#include <cassert>
#include <iostream>
#include "legacy-chord-port.hpp"
#include "legacy-menu-port.hpp"
using namespace dotty_preview::interaction;
int main(){
 ChordWire wire;auto generation=wire.start();assert(generation);
 assert(wire.status()==ShortcutStatus::pending);
 assert(wire.feed(generation,"RE").empty());
 assert((wire.feed(generation,"ADY\nCH")==std::vector{ChordEvent::registered}));
 assert((wire.feed(generation,"AT\nCHAT\n")==std::vector{ChordEvent::chat,ChordEvent::chat}));
 assert(wire.ready(generation));assert(wire.status()==ShortcutStatus::registered);
 assert((wire.feed(generation,"READY\n")==std::vector{ChordEvent::conflict}));
 assert(wire.feed(generation,"CHAT\n").empty());
 auto next=wire.start();assert(next>generation);
 assert(wire.feed(generation,"READY\nCHAT\n").empty());
 assert((wire.feed(next,"CHAT\n")==std::vector{ChordEvent::conflict}));
 next=wire.start();assert((wire.feed(next,std::string(129,'x'))==std::vector{ChordEvent::conflict}));
 next=wire.start();assert(wire.feed(next,"READY\n").size()==1);wire.stop();assert(!wire.ready(next));
 for(unsigned m=0;m<16;++m)for(unsigned key=0;key<256;++key){
  unsigned n=!!(m&1)+!!(m&2)+!!(m&4)+!!(m&8);
  assert(safeKey(m,key)==(n>=2&&(m&10)&&((key>=112&&key<=135)||(key>=65&&key<=90)||(key>=48&&key<=57))));
 }
 ChatToggle chat;auto open=chat.toggle(Panel::none,false,true,false,false);assert(open&&open->target==Panel::chat&&open->requestKeyboard&&open->chatFocusEpoch==1);
 auto close=chat.toggle(Panel::chat,true,true,false,false);assert(close&&close->target==Panel::none&&!close->requestKeyboard&&close->chatFocusEpoch==1);
 auto reopen=chat.toggle(Panel::chat,false,true,false,false);assert(reopen&&reopen->target==Panel::chat&&reopen->chatFocusEpoch==2);
 assert(!chat.toggle(Panel::chat,true,false,false,false));assert(!chat.toggle(Panel::chat,true,true,true,false));assert(!chat.toggle(Panel::chat,true,true,false,true));
 ContextIntentGate context;ContextStamp st{1,2,3,100,{7,9}};
 assert(!context.arm(st,false,true,true,true,false));assert(!context.arm(st,true,true,false,true,false));
 assert(context.arm(st,true,true,true,true,false));assert(!context.take(1,3,3,101,true,true,false));
 assert(context.arm(st,true,true,true,true,false));auto point=context.take(1,2,3,101,true,true,false);assert(point&&point->x==7&&point->y==9);
 assert(!context.take(1,2,3,102,true,true,false));assert(context.arm(st,true,true,true,true,false));assert(!context.take(1,2,3,901,true,true,false));
 LegacyChordPort port;assert(!port.start(L"X:\\not-used",true,true,true,true));
 constexpr auto all=UINT64_MAX;MenuFacts facts{};assert(!menuEnabled(MenuAction::last_reply,facts,all));assert(menuEnabled(MenuAction::quit,facts,all));assert(!menuEnabled(MenuAction::quit,facts,0));
 facts.available=true;facts.reply=true;assert(menuEnabled(MenuAction::pdf,facts,all));assert(!menuEnabled(MenuAction::xlsx,facts,all));facts.table=true;assert(menuEnabled(MenuAction::xlsx,facts,all));
 OwnedMenu menu(buildMenu(true,facts,all,L"test"));assert(menu.get());assert(GetMenuItemCount(menu.get())==int(mainItems.size()));
 wchar_t label[128]{};assert(GetMenuStringW(menu.get(),MenuBase+unsigned(MenuAction::quit),label,128,MF_BYCOMMAND)>0);assert(std::wstring_view(label)==L"Dotty beenden");
 auto files=GetSubMenu(menu.get(),9); // index 9 is choose_dot; submenu index10.
 files=GetSubMenu(menu.get(),10);assert(files&&GetMenuItemCount(files)==int(fileItems.size()));
 auto dummy=reinterpret_cast<HWND>(uintptr_t(1));MenuOwner owner{1,1,dummy,true,true,true,false,false};
 assert(allowedMenu(owner));assert(!showMenu(owner,POINT{},true,facts,all,L"test",true));
 auto changed=owner;changed.surfaceEpoch++;assert(!confirmMenuSelection(owner,changed,MenuAction::quit,facts,all));
 assert(confirmMenuSelection(owner,owner,MenuAction::quit,facts,all));
 std::cout<<"legacy interaction pure + hidden menu structure PASS (no hook/window/input)\n";
}