#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include <optional>
#include <array>
#include <limits>
namespace dotty_preview::interaction {
enum class ShortcutStatus { disabled,pending,registered,conflict };
enum class ChordEvent { none,registered,chat,conflict };
// The legacy helper is the ONLY keyboard-hook process. The host sees fixed ASCII
// protocol only, never key codes or text. All mutating methods are owner STA-only.
class ChordWire {
 uint64_t generation_{};
 bool active_{},ready_{};
 std::string partial_;
public:
 uint64_t start(){
   if(generation_==UINT64_MAX)return 0;
   ++generation_;active_=true;ready_=false;partial_.clear();return generation_;
 }
 void stop()noexcept{active_=false;ready_=false;partial_.clear();}
 bool current(uint64_t gen)const noexcept{return active_&&gen&&gen==generation_;}
 ShortcutStatus status()const noexcept{return active_?(ready_?ShortcutStatus::registered:ShortcutStatus::pending):ShortcutStatus::disabled;}
 ChordEvent failure(uint64_t gen)noexcept{if(!current(gen))return ChordEvent::none;stop();return ChordEvent::conflict;}
 std::vector<ChordEvent> feed(uint64_t gen,std::string_view bytes){
   std::vector<ChordEvent> events;if(!current(gen))return events;
   // Bound pipe read framing as the original. No partial injection, overlong,
   // non-ASCII, unexpected lines, duplicate READY, or CHAT before READY.
   if(bytes.size()>128||partial_.size()+bytes.size()>128){events.push_back(failure(gen));return events;}
   partial_.append(bytes);
   for(;;){
     auto pos=partial_.find('\n');if(pos==std::string::npos)break;
     auto line=partial_.substr(0,pos);partial_.erase(0,pos+1);
     auto begin=line.find_first_not_of(" \t\r\n\v\f");
     auto end=line.find_last_not_of(" \t\r\n\v\f");
     line=begin==std::string::npos?"":line.substr(begin,end-begin+1);
     if(line=="READY"&&!ready_){ready_=true;events.push_back(ChordEvent::registered);}
     else if(line=="CHAT"&&ready_)events.push_back(ChordEvent::chat);
     else{events.push_back(failure(gen));break;}
   }
   return events;
 }
 bool ready(uint64_t gen)const noexcept{return current(gen)&&ready_;}
};
// Exact old normalization of modifiers/long key names. A host should read only
// sanitized persisted preference; do not activate any shortcuts in fixtures.
inline bool safeKey(unsigned modifiers,unsigned key)noexcept{
 // Win32 MOD_ALT=1, CONTROL=2, SHIFT=4, WIN=8. No NOREPEAT from preference.
 unsigned m=modifiers&15u;if(modifiers!=m||!(m&(2u|8u)))return false;
 unsigned n=0;for(unsigned i=m;i;i>>=1)n+=i&1u;
 return n>=2&&((key>=0x70&&key<=0x87)||(key>=65&&key<=90)||(key>=48&&key<=57));
}
enum class Panel { none,chat,reply,peek,brain,settings,coding,history };
struct FocusIntent {Panel target{Panel::none};uint64_t chatFocusEpoch{};bool open{},requestKeyboard{};};
class ChatToggle {
 uint64_t focus_epoch_{};
public:
 std::optional<FocusIntent> toggle(Panel panel,bool visible,bool exactOwner,bool modalOrReview,bool closing){
   if(!exactOwner||modalOrReview||closing)return {};
   // Old openShortcutChat: close only visible chat, otherwise focus/open chat.
   if(panel==Panel::chat&&visible)return FocusIntent{Panel::none,focus_epoch_,false,false};
   if(focus_epoch_>=9007199254740991ull)return {};
   ++focus_epoch_;
   return FocusIntent{Panel::chat,focus_epoch_,true,true};
 }
 uint64_t epoch()const noexcept{return focus_epoch_;}
};
// Native compositor owns actual pointer event and converts exact client
// point before storing. Local source api.menu() carries no coordinate or
// permission, only consumes one same-owner right-button-up stamp.
struct ContextPoint {int x{},y{};};
struct ContextStamp {uint64_t generation{},surfaceEpoch{},controller{},now{};ContextPoint point{};};
class ContextIntentGate {
 std::optional<ContextStamp> stamp_;
public:
 bool arm(ContextStamp st,bool realRightUp,bool exactOwner,bool bodyHit,bool visible,bool protectedState)noexcept{
  stamp_.reset();
  if(!st.generation||!st.surfaceEpoch||!st.controller||!realRightUp||!exactOwner||!bodyHit||!visible||protectedState)return false;
  stamp_=st;return true;
 }
 void cancel()noexcept{stamp_.reset();}
 std::optional<ContextPoint> take(uint64_t generation,uint64_t epoch,uint64_t controller,uint64_t now,bool exactOwner,bool visible,bool protectedState)noexcept{
  auto s=stamp_;stamp_.reset();
  if(!s||!exactOwner||!visible||protectedState||s->generation!=generation||s->surfaceEpoch!=epoch||s->controller!=controller||now<s->now||now-s->now>800)return {};
  return s->point;
 }
};
enum class MenuAction:uint8_t { header,separator,chat,last_reply,talk,coding,brain,vision,full_chat,choose_dot,local_files,preferences,preview,sleep,hide,quit,pin,pins,pdf,txt,pptx,xlsx,csv,image_preview,frame,recipe,image,png,workspace,workspace_reset };
struct MenuItem {MenuAction action;std::wstring_view en,de;};
inline constexpr auto mainItems=std::to_array<MenuItem>({
 {MenuAction::header,L"Dotty",L"Dotty"},{MenuAction::separator,L"",L""},{MenuAction::chat,L"Mini chat",L"Mini-Chat"},{MenuAction::last_reply,L"Last reply",L"Letzte Antwort"},{MenuAction::talk,L"Talk",L"Reden"},{MenuAction::coding,L"Coding studio",L"Coding-Studio"},{MenuAction::brain,L"Brain",L"Gehirn"},{MenuAction::vision,L"Share a still image…",L"Einzelbild teilen…"},{MenuAction::full_chat,L"Full official chat",L"Ganzer Original-Chat"},{MenuAction::choose_dot,L"Choose personal Dot",L"Persönlichen Dot auswählen"},{MenuAction::local_files,L"Local files",L"Lokale Dateien"},{MenuAction::preferences,L"Preferences…",L"Einstellungen…"},{MenuAction::preview,L"Preview speech bubble",L"Sprechblase testen"},{MenuAction::sleep,L"Sleep now (save memory)",L"Jetzt schlafen (RAM sparen)"},{MenuAction::separator,L"",L""},{MenuAction::hide,L"Hide",L"Ausblenden"},{MenuAction::quit,L"Quit Dotty",L"Dotty beenden"}
});
inline constexpr auto fileItems=std::to_array<MenuItem>({
 {MenuAction::pin,L"Pin reply…",L"Antwort anheften…"},{MenuAction::pins,L"Private pins…",L"Private Pinnwand…"},{MenuAction::separator,L"",L""},
 {MenuAction::pdf,L"Reply as PDF",L"Antwort als PDF"},{MenuAction::txt,L"Reply as text",L"Antwort als Text"},{MenuAction::pptx,L"Slides as PPTX",L"Folien als PPTX"},{MenuAction::xlsx,L"Table as XLSX",L"Tabelle als XLSX"},{MenuAction::csv,L"Table as CSV",L"Tabelle als CSV"},{MenuAction::image_preview,L"Preview reply image",L"Antwortbild anzeigen"},{MenuAction::frame,L"Film frame as PNG",L"Filmbild als PNG"},{MenuAction::recipe,L"Image recipes",L"Bildrezepte"},{MenuAction::image,L"Crop or convert image",L"Bild zuschneiden oder umwandeln"},{MenuAction::png,L"PNG copy · max 1280 px wide",L"PNG-Kopie · max. 1280 px breit"},{MenuAction::separator,L"",L""},{MenuAction::workspace,L"Choose workspace…",L"Arbeitsordner wählen…"},{MenuAction::workspace_reset,L"Use Downloads/Dotty",L"Downloads/Dotty verwenden"}
});
struct MenuFacts {bool reply{},available{},vision{},slides{},table{},previewImage{},frame{},outputRoot{};};
inline bool oldEnabled(MenuAction action,MenuFacts f)noexcept{
 switch(action){
 case MenuAction::header:case MenuAction::separator:return false;
 case MenuAction::last_reply:return f.reply;
 case MenuAction::vision:return f.vision;
 case MenuAction::pin:case MenuAction::pdf:case MenuAction::txt:return f.available;
 case MenuAction::pptx:return f.available&&f.slides;
 case MenuAction::xlsx:case MenuAction::csv:return f.available&&f.table;
 case MenuAction::image_preview:return f.available&&f.previewImage;
 case MenuAction::frame:return f.available&&f.frame;
 case MenuAction::workspace_reset:return f.outputRoot;
 default:return true;
 }
}
// Capability mask is populated from actual host service wiring. Unsupported
// operations remain disabled, never silently redirected or faked.
inline bool menuEnabled(MenuAction action,MenuFacts facts,uint64_t supported)noexcept{
 unsigned n=unsigned(action);return n<64&&((supported>>n)&1)&&oldEnabled(action,facts);
}
}