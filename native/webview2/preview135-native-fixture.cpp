#include "preview_visual.cpp"
#include <cassert>
#include <iostream>
using namespace dotty_preview;
int main(){assert(blood_thread_enter()==0);{
 Store atlas(std::filesystem::path(L"atlas"));assert(atlas.keys().size()==11);
 struct Case{unsigned dpi,w,h;size_t body,transparent;const char* sha;};Case tests[]={{96,194,261,14695,34438,"0751cce941f0aab9b7c22ad22855d1409177451202b367885506f64af7ed25f3"},{144,291,392,32955,77456,"25ac23e3edb4392070c0cd85bc65aad94a14f7bc350eeeb9215167917f9f142d"}};
 for(auto const& t:tests){PreviewKey k{0,0,135,t.dpi,0,0,0,dotty_preview_assets::sourceToken};assert(keep_exact_idle_on_passive_hover(k));auto f=atlas.render(k);assert(f&&f->prem.size()==t.w*t.h*4&&f->mask.size()==t.w*t.h);assert(hash(f->prem)==t.sha);size_t body=0,transparent=0;for(size_t i=0;i<f->mask.size();i++){body+=f->mask[i]!=0;transparent+=f->prem[i*4+3]==0;}assert(body==t.body&&transparent==t.transparent);
  auto wrong=k;wrong.flags=1;assert(!atlas.render(wrong)&&!keep_exact_idle_on_passive_hover(wrong));wrong=k;wrong.avatar=1;assert(!atlas.render(wrong));wrong=k;wrong.theme=1;assert(!atlas.render(wrong));wrong=k;wrong.dpi=120;assert(!atlas.render(wrong)&&!keep_exact_idle_on_passive_hover(wrong));wrong=k;wrong.elapsed=1;assert(!atlas.render(wrong));
  std::cout<<t.dpi<<" DPI: exact native source PBGRA SHA "<<t.sha<<", "<<body<<" body/hit pixels, "<<transparent<<" fully transparent pixels.\n";
 }
 }blood_thread_leave();std::cout<<"Native Store.render offscreen exact German 135% idle frames verified; no HWND presentation.\n";}
