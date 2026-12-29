#pragma once
// Compile-only native preview route and UI intent policy. No synthetic source
// remapping is present in this translation unit.
namespace dotty_preview {
using namespace dotty_bridge;
struct SelectedRoute{std::wstring id,url;};
std::optional<SelectedRoute> selected_route(std::wstring_view url){
 const std::wstring_view base=L"https://chatgpt.com/dots";if(!url.starts_with(base)||url.size()>550)return{};
 auto tail=url.substr(base.size());std::wstring id;
 if(tail.starts_with(L"/?id="))id=tail.substr(5);else if(tail.starts_with(L"?id="))id=tail.substr(4);
 else if(tail.starts_with(L"/")){tail.remove_prefix(1);if(tail.ends_with(L"/"))tail.remove_suffix(1);id=tail;}else return{};
 if(!exact_route(url,id))return{};return SelectedRoute{id,std::wstring(url)};
}
// Exact legacy sign-in host inventory, restored only in explicitly visible,
// user-initiated setup scope. No credentials, non-default ports or lookalikes.
enum class OfficialHost {none,chatgpt,openai_auth,openai_auth0,google,microsoft,apple};
inline OfficialHost official_host(std::wstring_view url){
 if(url.size()>8192||url.size()<8||!url.starts_with(L"https://"))return OfficialHost::none;
 for(auto c:url)if(c<=0x20||c==0x7f||c==L'\\')return OfficialHost::none;
 auto tail=url.substr(8);auto authority=tail.substr(0,tail.find_first_of(L"/?#"));if(authority.ends_with(L":443"))authority.remove_suffix(4);
 if(authority.empty()||authority.find_first_of(L"@%:")!=std::wstring_view::npos)return OfficialHost::none;
 std::wstring host;for(auto c:authority){if(c>=L'A'&&c<=L'Z')c+=L'a'-L'A';if(!((c>=L'a'&&c<=L'z')||(c>=L'0'&&c<=L'9')||c==L'.'||c==L'-'))return OfficialHost::none;host.push_back(c);}
 if(host==L"chatgpt.com")return OfficialHost::chatgpt;if(host==L"auth.openai.com")return OfficialHost::openai_auth;if(host==L"auth0.openai.com")return OfficialHost::openai_auth0;
 if(host==L"accounts.google.com")return OfficialHost::google;if(host==L"login.microsoftonline.com")return OfficialHost::microsoft;if(host==L"appleid.apple.com")return OfficialHost::apple;return OfficialHost::none;
}
// Only exact canonical sign-in path aliases on the already validated ChatGPT host.
// This narrows hidden admission and classifies visible guidance; never grants a host.
inline bool chatgpt_signin_path(std::wstring_view url){
 if(official_host(url)!=OfficialHost::chatgpt)return false;auto tail=url.substr(8);auto sep=tail.find_first_of(L"/?#");if(sep==std::wstring_view::npos||tail[sep]!=L'/')return false;
 auto path=tail.substr(sep);path=path.substr(0,path.find_first_of(L"?#"));return path==L"/auth/login"||path==L"/auth/login/";
}
inline bool allowed_official_navigation(std::wstring_view url,bool explicitVisibleSetup=false){auto h=official_host(url);return h==OfficialHost::chatgpt||(explicitVisibleSetup&&h!=OfficialHost::none);}
// Inert about:blank is a bootstrap used by user-clicked OAuth popup flows;
// it grants no navigation authority: each later top-level URL is rechecked.
// A setup authorization is local and bounded, never conferred by navigation.
inline bool setup_scope_active(bool authorized,bool visible,bool closing,uint64_t now,uint64_t deadline){return authorized&&visible&&!closing&&deadline&&now<deadline;}
inline std::optional<SelectedRoute> setup_route(std::wstring_view current,std::wstring_view pasted,bool visible,std::wstring_view previous){
 if(visible){if(auto r=selected_route(current))return r;if(pasted==previous&&!previous.empty())return{};}
 return selected_route(pasted);
}
inline bool allowed_auth_popup(std::wstring_view url,bool explicitVisibleSetup,bool userInitiated){return explicitVisibleSetup&&userInitiated&&(url==L"about:blank"||allowed_official_navigation(url,true));}

}