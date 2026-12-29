#pragma once
#include <string>
#include <vector>
#include <array>
#include <optional>
namespace oracle { using Text=std::wstring; static_assert(sizeof(wchar_t)==2);
inline bool js_space(wchar_t c){
 return (c>=9&&c<=13)||c==32||c==0xa0||c==0x1680||(c>=0x2000&&c<=0x200a)||c==0x2028||c==0x2029||c==0x202f||c==0x205f||c==0x3000||c==0xfeff;
}
inline Text trim(Text s){size_t a=0,b=s.size();while(a<b&&js_space(s[a]))++a;while(b>a&&js_space(s[b-1]))--b;return s.substr(a,b-a);}
inline Text slice(Text s,size_t max){if(s.size()>max)s.resize(max);return s;}
inline Text lower_ascii_relevant(Text s){for(auto&c:s)if(c>=L'A'&&c<=L'Z')c+=32;else if(c==0x212a)c=L'k';return s;}
inline std::optional<Text> shortcut(Text raw,bool chord){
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
}