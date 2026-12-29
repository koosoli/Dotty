#pragma once
#include <string_view>
#include <array>
#include <cstdint>
namespace dotty_auth_popup {
// Conservative exact canonical HTTPS host check, no userinfo, nondefault port,
// trailing dot, percent-encoded host, backslash, controls or whitespace. Browser
// supplies canonical URI; don't store/log path/query/hash or credential fields.
inline bool allowed(std::wstring_view url){
 if(url.size()>8192||url.size()<9)return false;
 for(auto c:url)if(c<=0x20||c==0x7f||c==L'\\')return false;
 constexpr std::wstring_view scheme=L"https://";if(url.substr(0,8)!=scheme)return false;
 const auto rest=url.substr(8);const auto end=rest.find_first_of(L"/?#");auto authority=rest.substr(0,end);
 if(authority.size()>4&&authority.substr(authority.size()-4)==L":443")authority.remove_suffix(4);
 constexpr std::array<std::wstring_view,6> hosts={L"chatgpt.com",L"auth.openai.com",L"auth0.openai.com",L"accounts.google.com",L"login.microsoftonline.com",L"appleid.apple.com"};
 for(auto h:hosts)if(authority==h)return true;return false;
}
inline bool allowed_initial(std::wstring_view url){return url==L"about:blank"||allowed(url);}
struct Admission {bool visible_setup{},native_setup_authorized{},user_initiated{},exact_opener{},main_frame{},same_source{},destination_allowed{};};
inline bool accept(Admission f){return f.visible_setup&&f.native_setup_authorized&&f.user_initiated&&f.exact_opener&&f.main_frame&&f.same_source&&f.destination_allowed;}
}
