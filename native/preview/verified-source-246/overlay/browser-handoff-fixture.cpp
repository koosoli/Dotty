#include "browser-handoff.hpp"
#include <cassert>
#include <string_view>
int main(){using namespace dotty_setup_browser;assert(primary(false,false)&&!primary(true,false)&&!primary(false,true)&&!primary(true,true));int calls=0;auto good=[&](wchar_t const* url){++calls;assert(std::wstring_view(url)==L"https://chatgpt.com/dots");return true;};assert(open(false,good)==Result::denied&&calls==0);assert(open(true,good)==Result::opened&&calls==1);assert(open(true,[](auto){return false;})==Result::failed);assert(open(true,[](auto)->bool{throw 1;})==Result::failed);return 0;}