#pragma once
#include <cstdint>
#include <string_view>
// Fixed redacted classifiers; NEVER used to admit or allow navigation.
// No URL/host/query/fragment/user/account value leaves these functions.
namespace dotty_nav_diagnostic {
enum class Destination:uint8_t{none,uri_missing,length,scheme,authority,invalid_chars,google_aux_check,google_aux_other,known_official_scope,unknown_host};
enum class Origin:uint8_t{none,main,popup};
enum class Provider:uint8_t{none,chatgpt,openai,google,microsoft,apple};
struct UriParts{std::wstring_view authority,path;Destination error=Destination::none;};
inline UriParts parts(std::wstring_view u){
 if(u.empty())return {{},{},Destination::uri_missing};if(u.size()>8192)return {{},{},Destination::length};
 for(auto c:u)if(c<=0x20||c==0x7f||c==L'\\')return {{},{},Destination::invalid_chars};
 if(!u.starts_with(L"https://"))return {{},{},Destination::scheme};
 auto tail=u.substr(8);auto sep=tail.find_first_of(L"/?#");auto authority=tail.substr(0,sep);if(authority.ends_with(L":443"))authority.remove_suffix(4);
 if(authority.empty()||authority.find_first_of(L"@%:")!=std::wstring_view::npos)return {{},{},Destination::authority};
 for(auto c:authority)if(!((c>=L'a'&&c<=L'z')||(c>=L'A'&&c<=L'Z')||(c>=L'0'&&c<=L'9')||c==L'.'||c==L'-'))return {{},{},Destination::authority};
 if(authority.front()==L'.'||authority.back()==L'.'||authority.find(L"..")!=std::wstring_view::npos)return {{},{},Destination::authority};
 std::wstring_view path{};if(sep!=std::wstring_view::npos&&tail[sep]==L'/'){auto rest=tail.substr(sep);path=rest.substr(0,rest.find_first_of(L"?#"));}
 return {authority,path,Destination::none};
}
inline bool ascii_host(std::wstring_view a,std::wstring_view b){if(a.size()!=b.size())return false;for(size_t i=0;i<a.size();++i){auto c=a[i];if(c>=L'A'&&c<=L'Z')c+=L'a'-L'A';if(c!=b[i])return false;}return true;}
inline Provider provider(std::wstring_view u){auto p=parts(u);if(p.error!=Destination::none)return Provider::none;
 if(ascii_host(p.authority,L"accounts.google.com"))return Provider::google;
 if(ascii_host(p.authority,L"auth.openai.com")||ascii_host(p.authority,L"auth0.openai.com"))return Provider::openai;
 if(ascii_host(p.authority,L"login.microsoftonline.com"))return Provider::microsoft;
 if(ascii_host(p.authority,L"appleid.apple.com"))return Provider::apple;
 if(ascii_host(p.authority,L"chatgpt.com")&&(p.path==L"/auth/login"||p.path==L"/auth/login/"))return Provider::chatgpt;
 return Provider::none;
}
inline Destination blocked(std::wstring_view u){auto p=parts(u);if(p.error!=Destination::none)return p.error;
 if(ascii_host(p.authority,L"accounts.youtube.com"))return p.path==L"/accounts/CheckConnection"?Destination::google_aux_check:Destination::google_aux_other;
 if(ascii_host(p.authority,L"chatgpt.com")||provider(u)!=Provider::none)return Destination::known_official_scope;
 return Destination::unknown_host;
}
inline constexpr unsigned destination_max=unsigned(Destination::unknown_host),origin_max=unsigned(Origin::popup),provider_max=unsigned(Provider::apple);
}