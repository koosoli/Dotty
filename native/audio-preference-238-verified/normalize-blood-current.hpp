#pragma once
#include "letter-ranges.hpp"
#include "voice-host.hpp"
#include <algorithm>
extern "C" uint32_t dotty_speech_segments(const uint16_t*,size_t,uint32_t*,size_t);
#ifdef DOTTY_BLOOD_NORMALIZE
extern "C" uint32_t dotty_speech_normalize_utf16(const uint16_t*,size_t,uint16_t*,size_t);
extern "C" int32_t blood_last_trap_code(void);
#endif
namespace dotty_reply_audio {
using dotty_voice_host::U16;
inline bool space(uint16_t c){return (c>=9&&c<=13)||c==32||c==160||c==5760||(c>=8192&&c<=8202)||c==8232||c==8233||c==8239||c==8287||c==12288||c==65279;}
inline bool line(uint16_t c){return c==10||c==13||c==8232||c==8233;}
inline bool letter(uint32_t c){auto it=std::upper_bound(letter_ranges.begin(),letter_ranges.end(),c,[](uint32_t x,const auto& r){return x<r.first;});return it!=letter_ranges.begin()&&c<=(--it)->second;}
inline std::pair<uint32_t,size_t> cp(U16 const& s,size_t i){const auto c=s[i];if(c>=0xd800&&c<=0xdbff&&i+1<s.size()&&s[i+1]>=0xdc00&&s[i+1]<=0xdfff)return {0x10000u+((static_cast<uint32_t>(c)-0xd800u)<<10)+(s[i+1]-0xdc00u),2};return {c,1};}
inline void append(U16& out,U16 const& s,size_t a,size_t b){out.insert(out.end(),s.begin()+static_cast<std::ptrdiff_t>(a),s.begin()+static_cast<std::ptrdiff_t>(b));}
// Exact old preprocessing order. Text is already bounded UTF16 (legacy slice
// 12000). No arbitrary code execution, encoder, language change or content I/O.
inline U16 normalized(U16 const& text){U16 a,b;const auto n=text.size();a.reserve(n);
 // **([^*\n]+)** global; failed candidate advances one code unit.
 for(size_t i=0;i<n;){if(i+3<n&&text[i]==42&&text[i+1]==42){size_t j=i+2;while(j<n&&text[j]!=42&&text[j]!=10)++j;if(j>i+2&&j+1<n&&text[j]==42&&text[j+1]==42){append(a,text,i+2,j);i=j+2;continue;}}a.push_back(text[i++]);}
 // /^#{1,6}\s+/gm and /^\s*[-*]\s+/gm, in order; match starts refer to input
 // not output after previous removals. ECMAScript line terminators explicit.
 b.reserve(a.size());for(size_t i=0;i<a.size();){if(i==0||line(a[i-1])){size_t j=i;while(j<a.size()&&j-i<6&&a[j]==35)++j;if(j>i&&j<a.size()&&space(a[j])){while(j<a.size()&&space(a[j]))++j;i=j;continue;}}b.push_back(a[i++]);}a.swap(b);b.clear();
 for(size_t i=0;i<a.size();){if(i==0||line(a[i-1])){size_t j=i;while(j<a.size()&&space(a[j]))++j;if(j+1<a.size()&&(a[j]==45||a[j]==42)&&space(a[j+1])){j+=2;while(j<a.size()&&space(a[j]))++j;i=j;continue;}}b.push_back(a[i++]);}a.swap(b);b.clear();
 // Unicode `\p{L}` and UTF16 supplementary characters, lone surrogates not L.
 for(size_t i=0;i<a.size();){auto [c,count]=cp(a,i);append(b,a,i,i+count);i+=count;if(letter(c)&&i+1<a.size()&&a[i]==45&&letter(cp(a,i+1).first)){b.push_back(32);++i;}}a.swap(b);b.clear();
 // Greedy whitespace/dash/whitespace, preserve unmatched whitespace until
 // final collapse. No quadratic scan across a whitespace run.
 for(size_t i=0;i<a.size();){if(space(a[i])){size_t j=i;while(j<a.size()&&space(a[j]))++j;if(j+1<a.size()&&(a[j]==8211||a[j]==8212)&&space(a[j+1])){j+=2;while(j<a.size()&&space(a[j]))++j;b.push_back(44);b.push_back(32);i=j;continue;}append(b,a,i,j);i=j;continue;}b.push_back(a[i++]);}a.swap(b);b.clear();
 // Ellipsis expansion, quote removal, collapse and trim. Collapse after
 // removing quotes exactly as JS, whitespace never crosses a marked quote
 // before earlier substitution stages.
 bool gap=false;for(auto c:a){if(c==8222||c==8220||c==8221||c==171||c==187||c==34)continue;if(space(c)){gap=!b.empty();continue;}if(gap){b.push_back(32);gap=false;}if(c==8230){b.push_back(46);b.push_back(46);b.push_back(46);}else b.push_back(c);}return b;
}
#ifdef DOTTY_BLOOD_NORMALIZE
inline std::optional<U16> normalized_blood(U16 const& text){if(text.size()>12000)return {};U16 out(text.size()*3);const auto n=dotty_speech_normalize_utf16(text.data(),text.size(),out.data(),out.size());if(!n||n>out.size()+1||blood_last_trap_code()!=0)return {};out.resize(n-1);return out;}
#endif
inline std::optional<std::vector<U16>> canonical_parts(std::wstring_view raw,const dotty_voice_host::VoiceSettings& prefs){if(raw.empty()||raw.size()>12000||prefs.engine>3||prefs.language>1)return {};
 U16 text; text.reserve(raw.size());for(auto c:raw)text.push_back(static_cast<uint16_t>(c));std::vector<U16> parts;
 // Only legacy German auto/Nano normalized before synthesis. Other local
 // providers retain exact raw text; don't silently change long prosody.
 if(prefs.language!=1||prefs.engine>1){if(text.size()>512)return {};parts.push_back(std::move(text));return parts;}
#ifdef DOTTY_BLOOD_NORMALIZE
 auto converted=normalized_blood(text);if(!converted)return {};auto clean=std::move(*converted);
#else
 auto clean=normalized(text);
#endif
 if(clean.empty()){if(text.size()>512)return {};parts.push_back(std::move(text));return parts;}
 if(clean.size()>36000)return {};std::vector<uint32_t> ends(std::min<size_t>(1024,(clean.size()+1)/2));auto count=dotty_speech_segments(clean.data(),clean.size(),ends.data(),ends.size());if(!count||count>ends.size())return {};
 size_t at=0;for(size_t i=0;i<count;++i){auto end=ends[i];if(end<=at||end>clean.size()||end-at>512||(i+1<count&&(end==clean.size()||clean[end]!=32)))return {};parts.emplace_back(clean.begin()+static_cast<std::ptrdiff_t>(at),clean.begin()+static_cast<std::ptrdiff_t>(end));at=end+1;}if(at!=clean.size()+1)return {};return parts;
}
}
