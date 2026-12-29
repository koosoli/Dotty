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
bool allowed_official_navigation(std::wstring_view url){
 if(url.size()>8192||url.find_first_of(L"\r\n\t\\")!=std::wstring_view::npos)return false;
 // Allow direct user-operated official sign-in in this separate preview profile;
 // third-party identity popups, external destinations and custom schemes denied.
 for(auto host:{L"https://chatgpt.com",L"https://auth.openai.com"}){
  std::wstring_view prefix(host);if(url==prefix||url.starts_with(std::wstring(prefix)+L"/"))return true;
 }
 return false;
}
}
