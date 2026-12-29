#include "win-recognizer-catalog.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_win_dictation;
static U16 u(std::string_view s){U16 v;for(auto c:s)v.push_back(static_cast<unsigned char>(c));return v;}
int main(){Catalog c{{u("fixture-en"),u("en-US"),u("{fixture-engine-a}")},{u("fixture-de"),u("de-DE"),u("{fixture-engine-b}")},{u("fixture-de-at"),u("de-AT"),u("{fixture-engine-b}")}};ReferenceCatalog ref{{c[0].token,c[0].locale},{c[1].token,c[1].locale},{c[2].token,c[2].locale}};assert(compare_catalog(c,ref));auto a=select_language(c,1);assert(a&&*a==c[1]);a=select_language(c,1,c[2].token);assert(a&&*a==c[2]);assert(!select_language(c,1,c[0].token));assert(!select_language(Catalog{c[0]},1));assert(!select_language(c,2));auto bad=ref;std::swap(bad[0],bad[1]);assert(!compare_catalog(c,bad));auto duplicate=c;duplicate.push_back(c[1]);ref.push_back(ref[1]);assert(!compare_catalog(duplicate,ref)&&!select_language(duplicate,1));std::cout<<"OK: exact synthetic native/reference token order, selected language only, explicit token and duplicate refusal; no actual catalog\n";}
