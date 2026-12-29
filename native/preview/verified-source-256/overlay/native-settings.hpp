#pragma once
#define NOMINMAX
#include <windows.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Data.Json.h>
#include "runtime-core.h"
#if defined(DOTTY_SETTINGS_U16_VERIFIED117) && DOTTY_SETTINGS_U16_VERIFIED117
#include "settings-u16-abi.hpp"
#endif
#include <array>
#include <vector>
#include <string>
#include <string_view>
#include <optional>
#include <charconv>
#include <cmath>
#include <algorithm>
#include <stdexcept>
#include <cstdint>
#include <cstring>
#include <limits>
namespace dotty_settings {
using namespace winrt;
using namespace winrt::Windows::Data::Json;
using Bytes=std::vector<uint8_t>;
using Text=std::wstring;
static_assert(sizeof(wchar_t)==2);
// Field ordering matches current settings-frame.cjs DPS1, not JSON order.
inline constexpr std::array<std::wstring_view,25> bool_keys={L"animations",L"hideToolsOnIdle",L"greeting",L"avatarTop",L"chatTop",L"replyBubbles",L"adaptiveBubbles",L"autoPopup",L"showWhileOpen",L"showText",L"badge",L"sound",L"clippySound",L"ecoMode",L"alwaysExternal",L"showVoice",L"showWrite",L"enableVision",L"attachScreenshot",L"showBrain",L"readAloudButton",L"micApproved",L"rememberMic",L"autoReadAloud",L"showCoding"};
inline constexpr std::array<std::wstring_view,7> number_keys={L"size",L"replyVolume",L"timeout",L"peekTimeout",L"chatTimeout",L"pollSeconds",L"captureMax"};
inline constexpr std::array<std::wstring_view,9> enum_keys={L"language",L"uiStyle",L"avatarStyle",L"theme",L"chatSize",L"bubbleTone",L"soundStyle",L"selectionHelp",L"speechEngine"};
inline const std::array<std::vector<std::wstring_view>,9> choices={
 std::vector<std::wstring_view>{L"en",L"de"},{L"pixel",L"soft",L"ink",L"mono",L"terminal"},{L"bunny",L"blob",L"robot",L"cat",L"ghost",L"clippy",L"hal"},{L"lilac",L"ocean",L"mint",L"rose",L"amber",L"slate"},{L"small",L"medium",L"large"},{L"system",L"dark",L"light"},{L"pop",L"bubble",L"tap"},{L"",L"E",L"Q"},{L"auto",L"nano",L"windows",L"official"}};
inline constexpr std::array<std::wstring_view,7> panel_keys={L"chat",L"reply",L"peek",L"brain",L"coding",L"history",L"settings"};
inline constexpr std::array<std::pair<uint16_t,uint16_t>,7> panel_min={{{320,350},{350,420},{280,300},{340,420},{350,430},{350,400},{360,470}}};
inline constexpr std::array<std::wstring_view,7> text_keys={L"shortcutChat",L"shortcutVoice",L"url",L"name",L"brainText",L"localVoice",L"outputRoot"};
inline constexpr std::array<size_t,7> text_max={40,40,32768,20,8000,160,1024};
inline constexpr std::wstring_view DOT_HOME=L"https://chatgpt.com/dots";
struct Snapshot{
 std::array<bool,25> boolean={true,true,true,true,true,true,true,true,true,true,true,true,true,false,false,true,true,true,true,true,true,false,false,false,true};
 std::array<uint16_t,7> number={75,30,30,18,0,5,1440};
 std::array<uint8_t,9> enums={0,0,0,0,1,0,0,0,0};
 std::array<std::optional<std::pair<uint16_t,uint16_t>>,7> panels{};
 std::array<std::optional<double>,2> coordinates{};
 std::array<Text,7> text={L"Control+Alt+Shift+D",L"Control+Alt+Shift+V",Text(DOT_HOME),L"Dotty",L"",L"",L""};
};
inline bool js_space(wchar_t c){
 return (c>=9&&c<=13)||c==32||c==0xa0||c==0x1680||(c>=0x2000&&c<=0x200a)||c==0x2028||c==0x2029||c==0x202f||c==0x205f||c==0x3000||c==0xfeff;
}
inline Text trim(Text s){size_t a=0,b=s.size();while(a<b&&js_space(s[a]))++a;while(b>a&&js_space(s[b-1]))--b;return s.substr(a,b-a);}
inline Text slice(Text s,size_t max){if(s.size()>max)s.resize(max);return s;}
inline Text lower_ascii_relevant(Text s){for(auto&c:s)if(c>=L'A'&&c<=L'Z')c+=32;else if(c==0x212a)c=L'k';return s;}
inline std::optional<Text> shortcut_reference(Text raw,bool chord){
 raw=trim(std::move(raw));if(raw.empty())return Text{};
 std::vector<Text> parts;
 for(size_t p=0;;){auto end=raw.find(L'+',p);parts.push_back(lower_ascii_relevant(trim(raw.substr(p,end==Text::npos?end:end-p))));if(end==Text::npos)break;p=end+1;}
 auto modifier=[](Text const&s)->int{
  if(s==L"ctrl"||s==L"control"||s==L"strg")return 0;
  if(s==L"alt")return 1;
  if(s==L"shift"||s==L"umschalt")return 2;
  if(s==L"super"||s==L"win"||s==L"meta"||s==L"cmd")return 3;
  return -1;
 };
 std::array<bool,4> found{};
 if(chord&&parts.size()==3){
  for(const auto& part:parts){auto m=modifier(part);if(m>=0)found[m]=true;}
  if(found[0]&&found[1]&&found[2])return L"Control+Alt+Shift";
 }
 found={};Text key=parts.back();parts.pop_back();
 if(parts.size()<2||parts.size()>4)return {};
 for(const auto& part:parts){int m=modifier(part);if(m<0||found[m])return {};found[m]=true;}
 if(!found[0]&&!found[3])return {};
 bool keyok=key.size()==1&&((key[0]>=L'a'&&key[0]<=L'z')||(key[0]>=L'0'&&key[0]<=L'9'));
 if(key.size()>=2&&key.size()<=3&&key[0]==L'f'){
  int n=0;bool digits=key[1]>=L'1'&&key[1]<=L'9';
  for(size_t i=1;i<key.size();i++){if(key[i]<L'0'||key[i]>L'9')digits=false;else n=n*10+(key[i]-L'0');}
  keyok=digits&&n>=1&&n<=24;
 }
 if(!keyok)return {};
 std::array<std::wstring_view,4> labels={L"Control",L"Alt",L"Shift",L"Super"};
 Text out;for(size_t i=0;i<4;i++)if(found[i])out.append(labels[i]).append(L"+");
 for(auto&c:key)if(c>=L'a'&&c<=L'z')c-=32;
 return out+key;
}
inline std::optional<Text> shortcut(Text raw,bool chord){
#if defined(DOTTY_SETTINGS_U16_VERIFIED117) && DOTTY_SETTINGS_U16_VERIFIED117
 return dotty_settings_u16::shortcut(raw,chord);
#else
 return shortcut_reference(std::move(raw),chord);
#endif
}
inline Text local_name(Text raw){
#if defined(DOTTY_SETTINGS_U16_VERIFIED117) && DOTTY_SETTINGS_U16_VERIFIED117
 return dotty_settings_u16::required(raw,dotty_settings_u16::Mode::name);
#else
 return slice(trim(std::move(raw)),20);
#endif
}
inline Text local_brain(Text raw){
#if defined(DOTTY_SETTINGS_U16_VERIFIED117) && DOTTY_SETTINGS_U16_VERIFIED117
 return dotty_settings_u16::required(raw,dotty_settings_u16::Mode::brain);
#else
 return slice(trim(std::move(raw)),8000);
#endif
}
inline Text local_voice(Text raw){
#if defined(DOTTY_SETTINGS_U16_VERIFIED117) && DOTTY_SETTINGS_U16_VERIFIED117
 return dotty_settings_u16::required(raw,dotty_settings_u16::Mode::voice);
#else
 return slice(std::move(raw),160);
#endif
}
// Bounded JSON numeric edge compatibility: WinRT refuses out-of-range values
// that JSON.parse accepts as +/-Infinity (or underflow signed zero).
// Scan outside quoted strings, and only valid JSON number grammar tokens.
// Replace overflow with {} (non-null, wrong type for all cleaned fields),
// underflow with signed zero. Leave all invalid grammar untouched for vetted
// parser to reject. No independent recursive JSON parser.
inline bool numeric_token(std::string_view t,int& order){
 size_t i=0;if(i<t.size()&&t[i]=='-')i++;if(i>=t.size())return false;
 size_t integer=0,first=size_t(-1),digits=0;
 auto digit=[&](char c){return c>='0'&&c<='9';};
 if(t[i]=='0'){if(t[i]!='0')first=0;i++;digits++;integer=1;}
 else if(t[i]>='1'&&t[i]<='9'){
  first=0;while(i<t.size()&&digit(t[i])){i++;digits++;}integer=digits;
 }else return false;
 if(i<t.size()&&t[i]=='.'){i++;size_t begin=i;while(i<t.size()&&digit(t[i])){if(first==size_t(-1)&&t[i]!='0')first=digits;digits++;i++;}if(i==begin)return false;}
 int exponent=0,sign=1;
 if(i<t.size()&&(t[i]=='e'||t[i]=='E')){i++;if(i<t.size()&&(t[i]=='+'||t[i]=='-')){if(t[i]=='-')sign=-1;i++;}size_t begin=i;while(i<t.size()&&digit(t[i])){exponent=std::min(1000000,exponent*10+(t[i]-'0'));i++;}if(i==begin)return false;}
 if(i!=t.size())return false;order=first==size_t(-1)?-1000000:int(integer)-int(first)-1+sign*exponent;
 return true;
}
inline Text preparse(Text const& input){
 if(input.size()>262144)throw std::runtime_error("legacy size");Text out;out.reserve(input.size());bool quoted=false,escaped=false;unsigned depth=0;
 for(size_t i=0;i<input.size();){wchar_t c=input[i];
  if(quoted){out.push_back(c);i++;if(escaped)escaped=false;else if(c==L'\\')escaped=true;else if(c==L'"')quoted=false;continue;}
  if(c==L'"'){quoted=true;out.push_back(c);i++;continue;}
  if(c==L'{'||c==L'['){if(++depth>64)throw std::runtime_error("legacy nesting bound");}else if((c==L'}'||c==L']')&&depth)depth--;
  if(c==L'-'||(c>=L'0'&&c<=L'9')){
   size_t start=i;while(i<input.size()&&((input[i]>=L'0'&&input[i]<=L'9')||input[i]==L'-'||input[i]==L'+'||input[i]==L'.'||input[i]==L'e'||input[i]==L'E'))i++;
   auto token=input.substr(start,i-start);std::string ascii(token.begin(),token.end());int order=0;double number=0;
   if(numeric_token(ascii,order)){
    auto r=std::from_chars(ascii.data(),ascii.data()+ascii.size(),number,std::chars_format::general);
    if(r.ec==std::errc::result_out_of_range&&r.ptr==ascii.data()+ascii.size()){if(order<0)out+=ascii[0]=='-'?L"-0":L"0";else out+=L"{}";continue;}
   }
   out+=token;continue;
  }
  out.push_back(c);i++;
 }
 return out;
}
inline IJsonValue field(JsonObject const& o,std::wstring_view k){
 if(!o)return nullptr;
 try{return o.GetNamedValue(hstring(k),nullptr);}catch(...){return nullptr;}
}
inline bool is(IJsonValue const& v,JsonValueType type){return v&&v.ValueType()==type;}
inline bool nullish(IJsonValue const& v){return !v||v.ValueType()==JsonValueType::Null;}
inline std::optional<Text> as_text(IJsonValue const& v){if(!is(v,JsonValueType::String))return {};auto h=v.GetString();return Text(h.c_str(),h.size());}
inline std::optional<double> as_number(IJsonValue const& v){if(!is(v,JsonValueType::Number))return {};auto n=v.GetNumber();return std::isfinite(n)?std::optional<double>(n):std::nullopt;}
inline bool true_value(IJsonValue const& v){return is(v,JsonValueType::Boolean)&&v.GetBoolean();}
inline uint16_t bounded(IJsonValue const& v,uint16_t lo,uint16_t hi,uint16_t fallback){
 auto n=as_number(v);auto x=dotty_preference_number(n.value_or(0),lo,hi,fallback,n?1:0);
 if(blood_last_trap_code()!=0||x<lo||x>hi)throw std::runtime_error("native numeric validation");
 return uint16_t(x);
}
inline std::optional<uint8_t> choose(IJsonValue const& v,size_t group){
 auto s=as_text(v);if(!s)return {};
 for(size_t i=0;i<choices[group].size();i++)if(*s==choices[group][i])return uint8_t(i);return {};
}
inline Snapshot normalized(JsonObject const& raw,bool legacy,std::wstring_view trusted_route=DOT_HOME){
 Snapshot s;auto get=[&](std::wstring_view key){return field(raw,key);};
 for(size_t i=0;i<s.boolean.size();i++){auto v=get(bool_keys[i]);if(legacy&&i==4&&nullish(v))v=get(L"top");if(is(v,JsonValueType::Boolean))s.boolean[i]=v.GetBoolean();}
 s.boolean[21]=s.boolean[22]&&true_value(get(L"micApproved"));
 for(size_t i=0;i<s.enums.size();i++){
  auto v=get(enum_keys[i]);if(i==0&&legacy&&nullish(v)){s.enums[0]=1;continue;}
  auto n=choose(v,i);if(n)s.enums[i]=*n;else if(i==8)s.enums[i]=true_value(get(L"autoReadAloud"))?3:0;
 }
 auto size=get(L"size");if(legacy&&!get(L"language")&&as_number(size).value_or(0)==100)s.number[0]=75;else s.number[0]=bounded(size,50,150,75);
 for(size_t i=1;i<6;i++)s.number[i]=bounded(get(number_keys[i]),i==5?2:0,i==1?100:i==5?5:180,s.number[i]);
 auto cap=as_number(get(L"captureMax"));if(cap&&(*cap==720||*cap==1080||*cap==1440||*cap==2160))s.number[6]=uint16_t(*cap);
 auto panels=get(L"panelSizes");if(is(panels,JsonValueType::Object)){auto obj=panels.GetObject();for(size_t i=0;i<7;i++){
  auto v=field(obj,panel_keys[i]);if(!is(v,JsonValueType::Array))continue;auto a=v.GetArray();if(a.Size()!=2||!as_number(a.GetAt(0))||!as_number(a.GetAt(1)))continue;
  auto [w,h]=panel_min[i];s.panels[i]=std::pair{bounded(a.GetAt(0),w,1100,w),bounded(a.GetAt(1),h,1100,h)};
 }}
 for(size_t i=0;i<2;i++){auto n=as_number(get(i?L"y":L"x"));if(n)s.coordinates[i]=std::trunc(*n);}
 for(size_t i=0;i<2;i++)if(auto raw_short=as_text(get(text_keys[i]))){auto v=shortcut(*raw_short,i==0);if(v)s.text[i]=*v;}
 // URL is supplied by independently validated native bridge, not raw JSON.
 s.text[2]=trusted_route.empty()?Text(DOT_HOME):Text(trusted_route);
 if(auto name=as_text(get(L"name"))){auto v=local_name(*name);if(!v.empty())s.text[3]=v;}
 if(auto brain=as_text(get(L"brainText")))s.text[4]=local_brain(*brain);
 if(auto voice=as_text(get(L"localVoice")))s.text[5]=local_voice(*voice);
 if(auto output=as_text(get(L"outputRoot"));output&&output->size()<=1024)s.text[6]=*output;
 return s;
}
inline Snapshot normalize(Text input,bool legacy,std::wstring_view trusted_route=DOT_HOME){
 if(input.size()>262144)throw std::runtime_error("legacy bounds");
 if(!input.empty()&&input[0]==0xfeff)input.erase(input.begin());
 try{
  auto value=JsonValue::Parse(preparse(input));
  if(is(value,JsonValueType::Object))return normalized(value.GetObject(),legacy,trusted_route);
  if(is(value,JsonValueType::Null))return normalized(nullptr,false,trusted_route); // old null property access throws
  return normalized(nullptr,legacy,trusted_route); // primitive/array spread with no named settings
 }catch(hresult_error const&){return normalized(nullptr,false,trusted_route);}
}
inline Snapshot preview_safe(Snapshot s,std::wstring_view trusted_route=DOT_HOME,Text selected_root={}){
 // Disk never grants mic nor selects filesystem or official Dot authority.
 s.boolean[21]=false;s.text[2]=trusted_route.empty()?Text(DOT_HOME):Text(trusted_route);s.text[6]=std::move(selected_root);return s;
}
inline void put16(Bytes& b,uint16_t n){b.push_back(uint8_t(n));b.push_back(uint8_t(n>>8));}
inline Bytes frame_reference(Snapshot const& s){
 Bytes b{'D','P','S','1'};for(auto v:s.boolean)b.push_back(uint8_t(v));for(auto v:s.number)put16(b,v);for(auto v:s.enums)b.push_back(v);
 for(auto const& p:s.panels){b.push_back(p?1:0);put16(b,p?p->first:0);put16(b,p?p->second:0);}
 for(auto const& p:s.coordinates){b.push_back(p?1:0);uint64_t bits=0;if(p){double n=*p;std::memcpy(&bits,&n,8);}for(unsigned i=0;i<8;i++)b.push_back(uint8_t(bits>>(8*i)));}
 for(size_t i=0;i<7;i++){auto const& text=s.text[i];if(text.size()>text_max[i])throw std::runtime_error("text size");put16(b,uint16_t(text.size()));for(auto c:text)put16(b,uint16_t(c));}
 if(settings_snapshot_valid(b.data(),b.size())!=1||blood_last_trap_code()!=0)throw std::runtime_error("typed settings invalid");return b;
}
#if defined(DOTTY_SETTINGS_DPS1_VERIFIED118) && DOTTY_SETTINGS_DPS1_VERIFIED118
// Already-normalized, already-authorized host DTO. Neither serialization nor
// validation provides route, permission or filesystem authority. All buffers
// are disjoint, live and bounded; no model/renderer raw pointers.
inline Bytes frame_blood(Snapshot const& s){
 static_assert(sizeof(wchar_t)==2&&sizeof(double)==8&&std::numeric_limits<double>::is_iec559);
 size_t units=0;for(size_t i=0;i<7;++i){if(s.text[i].size()>text_max[i])throw std::runtime_error("text size");units+=s.text[i].size();}
 std::array<uint8_t,25> flags;for(size_t i=0;i<25;++i)flags[i]=uint8_t(s.boolean[i]);
 std::array<uint16_t,21> panels{};for(size_t i=0;i<7;++i)if(auto p=s.panels[i]){panels[i*3]=1;panels[i*3+1]=p->first;panels[i*3+2]=p->second;}
 std::array<uint64_t,4> coords{};for(size_t i=0;i<2;++i)if(auto p=s.coordinates[i]){coords[i*2]=1;double n=*p;std::memcpy(&coords[i*2+1],&n,8);}
 std::array<uint16_t,7> lengths;
 std::vector<uint16_t> text;text.reserve(units);for(size_t i=0;i<7;++i){lengths[i]=uint16_t(s.text[i].size());for(auto c:s.text[i])text.push_back(uint16_t(c));}
 const uint16_t dummy=0;Bytes out(119+units*2);
 auto n=dotty_settings_snapshot_encode(flags.data(),flags.size(),s.number.data(),s.number.size(),s.enums.data(),s.enums.size(),panels.data(),panels.size(),coords.data(),coords.size(),lengths.data(),lengths.size(),text.empty()?&dummy:text.data(),text.size(),out.data(),out.size());
 // Refusal/trap discards scratch result; never fall back silently.
 if(n!=out.size()||blood_last_trap_code()!=0)throw std::runtime_error("typed settings encode invalid");
 return out;
}
#endif
inline Bytes frame(Snapshot const& s){
#if defined(DOTTY_SETTINGS_DPS1_VERIFIED118) && DOTTY_SETTINGS_DPS1_VERIFIED118
 return frame_blood(s);
#else
 return frame_reference(s);
#endif
}
}

// Exact existing JSON.stringify(prefs,null,2) field order and UTF16 string
// escaping (including isolated surrogate units). Numbers are finite integral
// normalized values, including large coordinates and signed zero.
namespace dotty_settings {
inline void utf8_scalar(std::string& out,uint32_t c){
 if(c<0x80)out.push_back(char(c));
 else if(c<0x800){out.push_back(char(0xc0|(c>>6)));out.push_back(char(0x80|(c&63)));}
 else if(c<0x10000){out.push_back(char(0xe0|(c>>12)));out.push_back(char(0x80|((c>>6)&63)));out.push_back(char(0x80|(c&63)));}
 else{out.push_back(char(0xf0|(c>>18)));out.push_back(char(0x80|((c>>12)&63)));out.push_back(char(0x80|((c>>6)&63)));out.push_back(char(0x80|(c&63)));}
}
inline std::string quote_json(std::wstring_view s){
 std::string out="\"";const char* hex="0123456789abcdef";
 auto escape=[&](uint16_t c){out+="\\u";for(int i=12;i>=0;i-=4)out.push_back(hex[(c>>i)&15]);};
 for(size_t i=0;i<s.size();i++){uint32_t c=uint16_t(s[i]);
 switch(c){case 34:out+="\\\"";continue;case 92:out+="\\\\";continue;case 8:out+="\\b";continue;case 9:out+="\\t";continue;case 10:out+="\\n";continue;case 12:out+="\\f";continue;case 13:out+="\\r";continue;}
 if(c<32){escape(uint16_t(c));continue;}
 if(c>=0xd800&&c<=0xdbff&&i+1<s.size()&&s[i+1]>=0xdc00&&s[i+1]<=0xdfff){c=0x10000+((c-0xd800)<<10)+(s[++i]-0xdc00);}
 else if(c>=0xd800&&c<=0xdfff){escape(uint16_t(c));continue;}
 utf8_scalar(out,c);
 }out+='"';return out;
}
inline std::string js_number(double n){
 if(!std::isfinite(n))throw std::runtime_error("nonfinite coordinate");
 if(n==0)return "0";
 bool negative=n<0;if(negative)n=-n;
 char buf[64];auto result=std::to_chars(buf,buf+sizeof buf,n,std::chars_format::general);
 if(result.ec!=std::errc{})throw std::runtime_error("coordinate conversion");
 std::string s(buf,result.ptr);auto ep=s.find_first_of("eE");int exp=0;
 if(ep!=std::string::npos){auto p=s.data()+ep+1;if(*p=='+')++p;auto r=std::from_chars(p,s.data()+s.size(),exp);if(r.ec!=std::errc{})throw std::runtime_error("coordinate exponent");s.resize(ep);}
 auto point=s.find('.');int decimal=point==std::string::npos?int(s.size()):int(point);
 if(point!=std::string::npos)s.erase(point,1);
 decimal+=exp;
 while(s.size()>1&&s[0]=='0'){s.erase(0,1);decimal--;}
 while(s.size()>1&&s.back()=='0')s.pop_back();
 std::string out=negative?"-":"";
 int order=decimal-1;
 if(order>=-6&&order<21){
  if(decimal<=0){out+="0.";out.append(size_t(-decimal),'0');out+=s;}
  else if(size_t(decimal)>=s.size()){out+=s;out.append(size_t(decimal)-s.size(),'0');}
  else{out+=s.substr(0,decimal);out+='.';out+=s.substr(decimal);}
 }else{
  out+=s[0];if(s.size()>1){out+='.';out+=s.substr(1);}out+='e';if(order>=0)out+='+';out+=std::to_string(order);
 }
 return out;
}
inline constexpr std::array<std::wstring_view,51> json_order={L"shortcutChat",L"shortcutVoice",L"url",L"x",L"y",L"name",L"language",L"uiStyle",L"avatarStyle",L"panelSizes",L"theme",L"size",L"animations",L"hideToolsOnIdle",L"greeting",L"avatarTop",L"chatTop",L"chatSize",L"replyBubbles",L"adaptiveBubbles",L"bubbleTone",L"autoPopup",L"showWhileOpen",L"showText",L"badge",L"sound",L"clippySound",L"soundStyle",L"replyVolume",L"timeout",L"peekTimeout",L"chatTimeout",L"pollSeconds",L"ecoMode",L"alwaysExternal",L"showVoice",L"showWrite",L"enableVision",L"captureMax",L"attachScreenshot",L"brainText",L"showBrain",L"readAloudButton",L"selectionHelp",L"outputRoot",L"micApproved",L"rememberMic",L"autoReadAloud",L"speechEngine",L"localVoice",L"showCoding"};
template<class A> inline size_t index(A const& a,std::wstring_view key){return size_t(std::find(a.begin(),a.end(),key)-a.begin());}
inline std::string value_json(Snapshot const& s,std::wstring_view k){
 if(k==L"x"||k==L"y"){auto n=s.coordinates[k==L"y"];return n?js_number(*n):"null";}
 if(k==L"panelSizes"){
  std::string out="{";bool first=true;
  for(size_t i=0;i<7;i++)if(auto p=s.panels[i]){if(!first)out+=",";first=false;out+="\n    "+quote_json(panel_keys[i])+": [\n      "+std::to_string(p->first)+",\n      "+std::to_string(p->second)+"\n    ]";}
  if(!first)out+="\n  ";out+="}";return out;
 }
 auto i=index(bool_keys,k);if(i<bool_keys.size())return s.boolean[i]?"true":"false";
 i=index(number_keys,k);if(i<number_keys.size())return std::to_string(s.number[i]);
 i=index(enum_keys,k);if(i<enum_keys.size())return quote_json(choices[i].at(s.enums[i]));
 i=index(text_keys,k);if(i<text_keys.size())return quote_json(s.text[i]);
 throw std::runtime_error("schema");
}
inline std::string json_bytes(Snapshot const& s){
 frame(s);std::string out="{";
 for(size_t i=0;i<json_order.size();i++){if(i)out+=",";out+="\n  "+quote_json(json_order[i])+": "+value_json(s,json_order[i]);}
 out+="\n}";if(out.size()>262144)throw std::runtime_error("legacy size");return out;
}
inline Text utf8_strict(std::string_view s){
 if(s.empty())return {};
 if(s.size()>262144)throw std::runtime_error("UTF8 size");
 int needed=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),nullptr,0);
 if(!needed)throw std::runtime_error("UTF8 rejected");
 Text out(size_t(needed),L'\0');if(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),out.data(),needed)!=needed)throw std::runtime_error("UTF8 failed");return out;
}
// Generic settings form exactly retains protected fields/permission state.
// Raw input merge handled by trusted native settings form; no renderer route,
// brain, workspace, geometry or microphone grant mutation through this method.
inline Snapshot protected_form(Snapshot candidate,Snapshot const& current){
 candidate.text[2]=current.text[2];candidate.text[4]=current.text[4];candidate.text[6]=current.text[6];
 candidate.coordinates=current.coordinates;candidate.panels=current.panels;
 candidate.boolean[21]=current.boolean[21]&&candidate.boolean[22];
 if(!candidate.text[0].empty()&&candidate.text[0]==candidate.text[1])throw std::runtime_error("shortcut conflict");
 frame(candidate);return candidate;
}
}

namespace dotty_settings {
inline Snapshot form_update(Snapshot const& current,Text const& form){
 if(form.size()>262144)throw std::runtime_error("form size");
 auto changes=JsonObject::Parse(preparse(form));
 for(size_t i=0;i<2;i++)if(changes.HasKey(hstring(text_keys[i]))){
  auto v=as_text(field(changes,text_keys[i]));
  if(!v||!shortcut(*v,i==0))throw std::runtime_error("shortcut");
 }
 auto merged=JsonObject::Parse(utf8_strict(json_bytes(current)));
 for(auto kv:changes){if(kv.Key()!=L"startup")merged.Insert(kv.Key(),kv.Value());}
 return protected_form(normalized(merged,false,current.text[2]),current);
}
}
