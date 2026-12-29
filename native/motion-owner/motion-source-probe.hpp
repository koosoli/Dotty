#pragma once
#include <winrt/Windows.Data.Json.h>
#include <cmath>
#include <optional>
#include <string_view>
namespace dotty_preview::motion {
using winrt::Windows::Data::Json::JsonObject;
using winrt::hstring;
// Fixed app-owned local source telemetry only. No account DOM, remote JS,
// input injection, profile read, arbitrary script, or permission authority.
// The owner additionally validates controller source/generation/visual epoch
// before interpreting this result.
inline constexpr wchar_t SourceProbeScript[]=LR"((()=>{const b=document.body,d=b.dataset;const hopConsumed=typeof lastHop==='number'?lastHop:0;const hopActive=typeof activeHop!=='undefined'&&activeHop!==null;const running=document.getAnimations().some(a=>a.playState==='running'||a.pending);const hovered=!!document.querySelector('.mascot-wrap:hover');const draft=['chat-input','reply-input','code-input'].some(id=>!!document.getElementById(id)?.value?.length);return {panel:d.panel||'',pose:Number(d.pose),busy:d.busy==='true',calling:d.calling==='true',unread:d.unread==='true',seeing:d.seeing==='true',sleeping:d.sleeping==='true',fading:d.fading==='true',activity:d.activity||'',running,hovered,draft,hopConsumed,hopActive};})())";
struct SourceProbe {
 uint64_t consumedHop{};unsigned pose{};bool activeHop{},idleSettled{},hovered{},draft{};
};
inline std::optional<SourceProbe> parseSourceProbe(std::wstring_view raw){
 if(raw.empty()||raw.size()>4096)return {};
 try{
  auto o=JsonObject::Parse(hstring(raw));if(o.Size()!=14)return {};
  auto pose=o.GetNamedNumber(L"pose"),hop=o.GetNamedNumber(L"hopConsumed");
  if(!std::isfinite(pose)||pose<0||pose>5||std::floor(pose)!=pose||!std::isfinite(hop)||hop<0||hop>9007199254740991.0||std::floor(hop)!=hop)return {};
  bool active=o.GetNamedBoolean(L"hopActive"),hovered=o.GetNamedBoolean(L"hovered"),draft=o.GetNamedBoolean(L"draft"),running=o.GetNamedBoolean(L"running");
  bool idle=o.GetNamedString(L"panel")==L"none"&&o.GetNamedString(L"activity")==L"idle"&&!o.GetNamedBoolean(L"busy")&&!o.GetNamedBoolean(L"calling")&&!o.GetNamedBoolean(L"unread")&&!o.GetNamedBoolean(L"seeing")&&!o.GetNamedBoolean(L"sleeping")&&!o.GetNamedBoolean(L"fading")&&!running&&!hovered&&!draft&&!active;
  return SourceProbe{uint64_t(hop),unsigned(pose),active,idle,hovered,draft};
 }catch(...){return {};}
}
}

