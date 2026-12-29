#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "legacy-interaction.hpp"
namespace dotty_preview::interaction {
class OwnedMenu {
 HMENU h_{};
public:
 explicit OwnedMenu(HMENU h=nullptr):h_(h){}
 ~OwnedMenu(){if(h_)DestroyMenu(h_);}
 OwnedMenu(OwnedMenu const&)=delete;OwnedMenu& operator=(OwnedMenu const&)=delete;
 HMENU get()const noexcept{return h_;}
 HMENU release()noexcept{auto h=h_;h_=nullptr;return h;}
};
inline constexpr UINT MenuBase=0x5000;
inline std::optional<MenuAction> decodeMenu(UINT id)noexcept{
 if(id<MenuBase||id>MenuBase+unsigned(MenuAction::workspace_reset))return {};
 return MenuAction(id-MenuBase);
}
inline bool appendMenuItem(HMENU h,MenuItem item,bool german,MenuFacts facts,uint64_t supported,std::wstring_view version={}){
 if(item.action==MenuAction::separator)return AppendMenuW(h,MF_SEPARATOR,0,nullptr)!=FALSE;
 if(item.action==MenuAction::local_files)return false; // appended by builder
 std::wstring name(german?item.de:item.en);
 if(item.action==MenuAction::header&&!version.empty()){name+=L" ";name+=version;}
 return AppendMenuW(h,MF_STRING|(menuEnabled(item.action,facts,supported)?MF_ENABLED:MF_GRAYED),MenuBase+unsigned(item.action),name.c_str())!=FALSE;
}
inline HMENU buildMenu(bool german,MenuFacts facts,uint64_t supported,std::wstring_view version){
 OwnedMenu parent(CreatePopupMenu());if(!parent.get())return nullptr;
 for(auto item:mainItems){
   if(item.action==MenuAction::local_files){
     OwnedMenu files(CreatePopupMenu());if(!files.get())return nullptr;
     for(auto f:fileItems)if(!appendMenuItem(files.get(),f,german,facts,supported))return nullptr;
     std::wstring label(german?item.de:item.en);
     if(!AppendMenuW(parent.get(),MF_POPUP|MF_STRING,reinterpret_cast<UINT_PTR>(files.get()),label.c_str()))return nullptr;
     files.release(); // Windows parent owns the submenu now.
   }else if(!appendMenuItem(parent.get(),item,german,facts,supported,version))return nullptr;
 }
 return parent.release();
}
struct MenuOwner {
 uint64_t generation{},surfaceEpoch{};
 HWND hwnd{};
 bool exactOwner{},visible{},explicitRightClick{},review{},closing{};
};
inline bool allowedMenu(MenuOwner o)noexcept{
 return o.generation&&o.surfaceEpoch&&o.hwnd&&o.exactOwner&&o.visible&&o.explicitRightClick&&!o.review&&!o.closing;
}
// Only call for exact actual owned native/DComp pointer right-click. Host
// supplies physical point from that event, never global cursor polling.
// Scope generation/surface epoch MUST be checked again after modal returns,
// since TrackPopupMenuEx pumps messages and host can change while open.
inline std::optional<MenuAction> showMenu(MenuOwner before,POINT physical,bool german,MenuFacts facts,uint64_t supported,std::wstring_view version,bool fixture){
 if(fixture||!allowedMenu(before)||!IsWindow(before.hwnd)||!IsWindowVisible(before.hwnd))return {};
 OwnedMenu menu(buildMenu(german,facts,supported,version));if(!menu.get())return {};
 // Explicit menu only; no remote focus, no hidden/background request.
 UINT id=TrackPopupMenuEx(menu.get(),TPM_RETURNCMD|TPM_RIGHTBUTTON|TPM_NONOTIFY,physical.x,physical.y,before.hwnd,nullptr);
 auto a=decodeMenu(id);if(!a||!menuEnabled(*a,facts,supported))return {};return a;
}
inline bool confirmMenuSelection(MenuOwner before,MenuOwner after,MenuAction action,MenuFacts current,uint64_t supported)noexcept{
 return allowedMenu(before)&&allowedMenu(after)&&before.generation==after.generation&&before.surfaceEpoch==after.surfaceEpoch&&before.hwnd==after.hwnd&&menuEnabled(action,current,supported);
}
}