#include "shell.cpp"
#include "preview-policy.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_preview;
int main(){const std::wstring id=L"0123456789abcdef~abcdef01234567";auto u=L"https://chatgpt.com/dots/"+id;
 assert(selected_route(u)->id==id);assert(selected_route(u+L"/")->id==id);assert(selected_route(L"https://chatgpt.com/dots?id="+id)->id==id);assert(selected_route(L"https://chatgpt.com/dots/?id="+id)->id==id);
 assert(!selected_route(L"https://chatgpt.com/dots/overview"));assert(!selected_route(u+L"?other=x"));assert(!selected_route(L"https://chatgpt.com.evil/dots/"+id));assert(!selected_route(L"about:blank"));assert(!selected_route(L"https://chatgpt.com/dots/%31abc"));
 assert(allowed_official_navigation(u));assert(allowed_official_navigation(L"https://auth.openai.com/login"));assert(!allowed_official_navigation(L"https://chatgpt.com.evil/"));assert(!allowed_official_navigation(L"https://chatgpt.com@evil/"));assert(!allowed_official_navigation(L"https://chatgpt.com\\evil/"));assert(!allowed_official_navigation(L"file:///"));assert(!allowed_official_navigation(L"about:blank"));std::cout<<"Native preview exact route and official navigation policy passed (no browser/profile).\n";}
