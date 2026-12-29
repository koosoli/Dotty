#pragma once
#include "appearance-hydration.hpp"
#include "preview_visual.hpp"
namespace dotty_appearance {
inline bool owner_window(HWND w){DWORD pid=0;return w&&IsWindow(w)&&GetWindowThreadProcessId(w,&pid)==GetCurrentThreadId()&&pid==GetCurrentProcessId()&&IsWindowVisible(w);}
// After exact actual successful native presentation only. The new
// PreviewVisualHost::presentedKey() reads back its committed pinned atlas key;
// DO NOT pass a requested key or panel JSON as actual visual evidence.
inline bool observe_native_idle(Hydration& h,Scope scope,dotty_preview::PreviewVisualHost const& visual){
 auto key=visual.presentedKey();auto a=visual.visualHwnd(),b=visual.inputHwnd();
 if(!key||!owner_window(a)||!owner_window(b)||a==b||key->phase||key->flags>1||key->source!=visual.sourceToken())return false;
 auto expected=visual.physicalBounds();RECT va{},vb{};
 if(!GetWindowRect(a,&va)||!GetWindowRect(b,&vb)||!EqualRect(&expected,&va)||!EqualRect(&va,&vb)||va.right<=va.left||va.bottom<=va.top||GetDpiForWindow(a)!=key->dpi||GetDpiForWindow(b)!=key->dpi)return false;
 if(GetForegroundWindow()==a||GetForegroundWindow()==b||GetFocus()==a||GetFocus()==b)return false;
 static constexpr std::array<std::wstring_view,7> avatars={L"bunny",L"blob",L"robot",L"cat",L"ghost",L"clippy",L"hal"};
 static constexpr std::array<std::wstring_view,6> themes={L"lilac",L"ocean",L"mint",L"rose",L"amber",L"slate"};
 if(key->avatar>=avatars.size()||key->theme>=themes.size()||key->size<50||key->size>150)return false;
 using winrt::Windows::Data::Json::JsonValue;
 auto obs=[&](Text name,EffectKind kind,IJsonValue v){return h.observe({scope,std::move(name),kind,v,true,true,false});};
 bool ok=true;ok&=obs(L"avatarStyle",EffectKind::native_visual,JsonValue::CreateStringValue(hstring(avatars[key->avatar])));
 ok&=obs(L"theme",EffectKind::native_visual,JsonValue::CreateStringValue(hstring(themes[key->theme])));
 ok&=obs(L"size",EffectKind::native_visual,JsonValue::CreateNumberValue(key->size));
 // This is idle-frame toolbar evidence only, not hover/button functionality.
 ok&=obs(L"hideToolsOnIdle",EffectKind::local_toolbar,JsonValue::CreateBooleanValue(key->flags==0));
 bool ta=(GetWindowLongPtrW(a,GWL_EXSTYLE)&WS_EX_TOPMOST)!=0,tb=(GetWindowLongPtrW(b,GWL_EXSTYLE)&WS_EX_TOPMOST)!=0;
 if(ta!=tb)return false;ok&=obs(L"avatarTop",EffectKind::native_topmost,JsonValue::CreateBooleanValue(ta));
 return ok;
}
}
