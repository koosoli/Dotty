#include "adapter.cpp"
#include "preview-policy.hpp"
#include "setup-selection-lease.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_preview;
int main(){const std::wstring chooser=L"https://chatgpt.com/dots",a=L"https://chatgpt.com/dots/0123456789abcdef~abcdef01234567",av=L"https://chatgpt.com/dots?id=0123456789abcdef~abcdef01234567",b=L"https://chatgpt.com/dots/abcdef0123456789",auth=L"https://auth.openai.com/synthetic",evil=L"https://chatgpt.com.evil.example/dots/0123456789abcdef";
 SetupSelectionLease s;auto arm=[&](bool visible=true,bool initiated=true,bool redirected=false,bool safe=true,std::wstring_view current=L"https://chatgpt.com/dots",std::wstring_view incoming=L"https://chatgpt.com/dots/0123456789abcdef~abcdef01234567"){return s.consider(1,2,3,1000,100,visible,initiated,redirected,safe,current,incoming);};auto take=[&](std::wstring_view actual=L"https://chatgpt.com/dots/0123456789abcdef~abcdef01234567"){return s.take(1,2,3,1000,200,true,true,actual);};
 assert(!arm(false));assert(!arm(true,false));assert(!arm(true,true,true));assert(!arm(true,true,false,false));assert(!arm(true,true,false,true,auth,a));assert(!arm(true,true,false,true,evil,a));assert(!arm(true,true,false,true,chooser,evil));assert(!arm(true,true,false,true,chooser,chooser));
 assert(arm());auto route=take(av);assert(route&&route->id==selected_route(a)->id);assert(!take());
 assert(arm());assert(!s.take(2,2,3,1000,200,true,true,a));assert(arm());assert(!s.take(1,3,3,1000,200,true,true,a));assert(arm());assert(!s.take(1,2,4,1000,200,true,true,a));assert(arm());assert(!s.take(1,2,3,1000,1000,true,true,a));assert(arm());assert(!s.take(1,2,3,1000,200,false,true,a));assert(arm());assert(!s.take(1,2,3,1000,200,true,false,a));assert(arm());assert(!take(b));assert(arm());s.clear();assert(!take());
 assert(arm());assert(s.consider(1,2,3,1000,250,true,false,true,true,a,auth));assert(s.consider(1,2,3,1000,300,true,false,true,true,auth,av));assert(take(av));
 assert(arm());assert(!s.consider(1,2,4,1000,250,true,false,true,true,a,auth));assert(!take());assert(arm());assert(!s.consider(1,2,4,1000,250,true,false,false,true,a,b));assert(!take());
 std::cout<<"PASS visible setup selection lease: deliberate exact same-Dot selection only; redirect, scope, stale, ambiguous, replay, review, expiry and malformed routes denied. No browser/account.\n";
}