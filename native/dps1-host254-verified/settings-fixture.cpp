#include "native-settings.hpp"
#include <iostream>
#include <fstream>
#include <cassert>
#include <span>
using namespace dotty_settings;
std::string hex_bytes(std::span<const uint8_t> b){const char* h="0123456789abcdef";std::string s;for(auto n:b){s.push_back(h[n>>4]);s.push_back(h[n&15]);}return s;}
int main(){
 winrt::init_apartment(winrt::apartment_type::multi_threaded);assert(blood_thread_enter()==0);
 std::ifstream f("oracle.json",std::ios::binary);assert(f);std::string src{std::istreambuf_iterator<char>(f),{}};
 // Oracle file is synthetic generated test-only, not production input.
 int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,src.data(),int(src.size()),nullptr,0);assert(n>0);
 Text w(size_t(n),0);assert(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,src.data(),int(src.size()),w.data(),n)==n);
 auto cases=JsonArray::Parse(w);size_t i=0;
 for(auto v:cases){auto o=v.GetObject();auto raw=o.GetNamedString(L"raw"),route=o.GetNamedString(L"route");
  auto s=normalize(Text(raw.c_str(),raw.size()),o.GetNamedBoolean(L"legacy"),std::wstring_view(route.c_str(),route.size()));
  auto b=frame(s);auto json=json_bytes(s);
  auto expected=o.GetNamedString(L"frame"),expectedjson=o.GetNamedString(L"json");auto actual=hex_bytes(b),actualjson=hex_bytes(std::span<const uint8_t>(reinterpret_cast<uint8_t const*>(json.data()),json.size()));
  if(std::string(expected.begin(),expected.end())!=actual||std::string(expectedjson.begin(),expectedjson.end())!=actualjson){
   std::cerr<<"mismatch case "<<i<<" raw "<<winrt::to_string(raw)<<"\n";
   auto exp=std::string(expected.begin(),expected.end()),ej=std::string(expectedjson.begin(),expectedjson.end());
   auto mm=std::mismatch(exp.begin(),exp.end(),actual.begin(),actual.end());auto jj=std::mismatch(ej.begin(),ej.end(),actualjson.begin(),actualjson.end());
   std::cerr<<"frame offset "<<(mm.first-exp.begin())<<" JSON offset "<<(jj.first-ej.begin())<<"\n"<<json<<"\n";return 2;
  }
  ++i;
 }
 auto s=normalize(L"{\"url\":\"https://evil.invalid\",\"micApproved\":true,\"rememberMic\":true,\"outputRoot\":\"fake\"}",true);
 auto safe=preview_safe(s);assert(s.boolean[21]&&safe.boolean[22]&&!safe.boolean[21]&&safe.text[2]==DOT_HOME&&safe.text[6].empty());
 auto candidate=safe;candidate.text[2]=L"https://evil.invalid";candidate.text[4]=L"injected";candidate.text[6]=L"fake";candidate.boolean[21]=true;
 auto applied=protected_form(candidate,safe);assert(applied.text[2]==DOT_HOME&&applied.text[4].empty()&&applied.text[6].empty()&&!applied.boolean[21]);
 cases=nullptr;assert(blood_last_trap_code()==0);blood_thread_leave();winrt::uninit_apartment();
 std::cout<<"PASS: "<<i<<" native C++ WinRT normalization, exact DPS1 and JSON bytes vs offline JS oracle; protected route/grant/form gates\n";
}
