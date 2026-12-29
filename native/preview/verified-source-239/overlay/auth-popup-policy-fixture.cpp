#include "auth-popup-policy.hpp"
#include <cassert>
#include <iostream>
#include <string>
using dotty_auth_popup::allowed;
int main(){for(auto h:{L"chatgpt.com",L"auth.openai.com",L"auth0.openai.com",L"login.microsoftonline.com",L"appleid.apple.com"}){std::wstring x=L"https://";x+=h;assert(allowed(x));assert(allowed(x+L"/login?synthetic=1"));assert(allowed(x+L":443/path"));for(auto suffix:{L".invalid",L"@evil.invalid",L":444",L"%00",L"\\evil.invalid",L"\r",L" "})assert(!allowed(x+suffix));}
for(auto x:{L"http://chatgpt.com",L"https://",L"https://evil.invalid/chatgpt.com",L"https://chatgpt.com.evil.invalid",L"https://chatgpt.com:443.evil.invalid",L"https://user@chatgpt.com",L"https://chatgpt.com:0443",L"https://chatgpt.com\\@evil.invalid",L"about:blank",L"javascript:void(0)",L"file:///a",L"data:text/html,test"})assert(!allowed(x));
assert(!allowed(L"https://accounts.google.com/")&&!dotty_auth_popup::allowed_initial(L"https://accounts.google.com/v3/signin/identifier"));assert(dotty_auth_popup::allowed_initial(L"about:blank")&&!dotty_auth_popup::allowed_initial(L"about:blank?evil")&&!dotty_auth_popup::allowed_initial(L"javascript:void(0)"));for(unsigned n=0;n<128;++n){dotty_auth_popup::Admission f{bool(n&1),bool(n&2),bool(n&4),bool(n&8),bool(n&16),bool(n&32),bool(n&64)};assert(dotty_auth_popup::accept(f)==(n==127));}std::cout<<"OK:auth-popup allowlist and 128 admission vectors\n";}
