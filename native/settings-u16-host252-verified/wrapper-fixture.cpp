#include "oracle.hpp"
#include "settings-u16-abi.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
#include <random>
#include <algorithm>
#include <cstdint>

struct Case{std::wstring raw;std::vector<uint16_t> units;uint32_t mode;};
std::optional<std::wstring> reference(Case const& c){
 if(c.mode==0)return oracle::slice(oracle::trim(c.raw),20);
 if(c.mode==1)return oracle::slice(oracle::trim(c.raw),8000);
 if(c.mode==2)return oracle::slice(c.raw,160);
 return oracle::shortcut(c.raw,c.mode==3);
}
int main(){assert(blood_thread_enter()==0);std::vector<Case> cases;unsigned checks=0;
 auto add=[&](std::wstring s,uint32_t m){Case c{std::move(s),{},m};c.units.assign(c.raw.begin(),c.raw.end());cases.push_back(std::move(c));};
 std::vector<std::wstring> tokens={L"",L"ctrl",L"CTRL",L"control",L"Strg",L"alt",L"shift",L"umschalt",L"Super",L"win",L"meta",L"cmd",L"F1",L"f24",L"F25",L"F00",L"f01",L"9",L"Z",L"\u212a",L"\u00df",L"\ufeff Ctrl \u3000",L"\tAlt\n",L"\u00a0shift",L"++",L"x\u0001"};
 for(auto const&a:tokens)for(auto const&b:tokens)for(auto const&c:tokens)for(uint32_t m:{3u,4u})add(a+L"+"+b+L"+"+c,m);
 std::mt19937_64 rng(20261229);
 for(unsigned i=0;i<20000;++i){std::wstring s;if(i%2==0){auto count=rng()%7;for(unsigned j=0;j<count;++j){if(j)s+=L"+";s+=tokens[rng()%tokens.size()];}}else{auto count=rng()%180;for(unsigned j=0;j<count;++j)s+=wchar_t(rng()&65535);}
  add(s,3+i%2);for(uint32_t m=0;m<3;++m)add(s,m);
 }
 for(auto len:{0u,1u,19u,20u,21u,159u,160u,161u,7999u,8000u,8001u,262144u})for(uint32_t m=0;m<5;++m){std::wstring s(len,L' ');if(len>2){s[len/2]=wchar_t(0xd800);s[len/2+1]=wchar_t(0xdc00);}add(s,m);}
 auto actual=[](Case const& c)->std::optional<std::wstring>{
  using namespace dotty_settings_u16;
  if(c.mode==0)return required(c.raw,Mode::name);
  if(c.mode==1)return required(c.raw,Mode::brain);
  if(c.mode==2)return required(c.raw,Mode::voice);
  return shortcut(c.raw,c.mode==3);
 }; for(auto const& c:cases){assert(actual(c)==reference(c));++checks;}
 bool threw=false;try{dotty_settings_u16::required(std::wstring(262145,L'x'),dotty_settings_u16::Mode::name);}catch(std::runtime_error const&){threw=true;}assert(threw);++checks;
 // Matched hot corpus only, avoid huge synthetic outliers in benchmark.
 auto run=[&](bool blood){uint64_t sum=0;for(unsigned repeat=0;repeat<3;++repeat)for(size_t i=0;i<cases.size()-60;++i){auto const& c=cases[i];{auto w=blood?actual(c):reference(c);if(w){sum+=w->size()+1;if(!w->empty())sum+=uint16_t(w->back());}}}return sum;};
 assert(run(false)==run(true));for(unsigned i=0;i<5;++i)for(bool b:{bool(i%2),!bool(i%2)}){auto start=std::chrono::steady_clock::now();volatile auto sink=run(b);auto ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/(3*(cases.size()-60));std::cout<<(b?"blood":"cpp")<<" ns/case "<<ns<<" checksum "<<sink<<"\n";}
 blood_thread_leave();std::cout<<"PASS exact local settings host conversion "<<checks<<" cases\n";
}
