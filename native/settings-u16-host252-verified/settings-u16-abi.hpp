#pragma once
#include "runtime-core.h"
#include <array>
#include <vector>
#include <optional>
#include <string>
#include <string_view>
#include <stdexcept>
#include <cstdint>
#include <algorithm>
#include <utility>
namespace dotty_settings_u16 {
static_assert(sizeof(wchar_t)==2,"Windows host UTF16 adapter; non-Windows requires explicit code-unit DTO");
enum class Mode:uint32_t { name=0,brain=1,voice=2,chatShortcut=3,voiceShortcut=4 };
inline constexpr size_t inputBound=262144;
// Called only from already-entered Blood owner thread. Explicit code-unit
// conversions avoid wchar_t/uint16_t aliasing and retain lone surrogate units.
// No route, file, microphone or other authority; no allocation beyond bounds.
template<size_t Cap>
inline std::optional<std::wstring> transform(std::wstring_view raw,Mode mode){
 if(raw.size()>inputBound)throw std::runtime_error("local settings input bound");
 std::array<uint16_t,256> inlineInput;
 std::vector<uint16_t> large;
 auto* input=inlineInput.data();
 if(raw.size()>inlineInput.size()){large.resize(raw.size());input=large.data();}
 std::transform(raw.begin(),raw.end(),input,[](wchar_t c){return static_cast<uint16_t>(c);});
 std::array<uint16_t,Cap> out;
 auto n=dotty_local_settings_text(input,raw.size(),static_cast<uint32_t>(mode),out.data(),out.size());
 // Zero means syntax refusal or rejected capacity; guaranteed valid capacity
 // for the selected mode. A runtime trap is never silently downgraded.
 if(blood_last_trap_code()!=0||n>Cap+1)throw std::runtime_error("local settings native transform");
 if(!n)return {};
 std::wstring result(n-1,L'\0');
 std::transform(out.begin(),out.begin()+n-1,result.begin(),[](uint16_t c){return static_cast<wchar_t>(c);});
 return result;
}
inline std::wstring required(std::wstring_view raw,Mode mode){
 std::optional<std::wstring> v;
 switch(mode){
 case Mode::name:v=transform<20>(raw,mode);break;
 case Mode::brain:v=transform<8000>(raw,mode);break;
 case Mode::voice:v=transform<160>(raw,mode);break;
 default:throw std::runtime_error("local settings mode");
 }
 if(!v)throw std::runtime_error("local settings native refusal");
 return std::move(*v);
}
inline std::optional<std::wstring> shortcut(std::wstring_view raw,bool chord){
 return transform<40>(raw,chord?Mode::chatShortcut:Mode::voiceShortcut);
}
}