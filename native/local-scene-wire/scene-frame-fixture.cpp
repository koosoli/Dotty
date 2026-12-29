#define NOMINMAX
#include <windows.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Data.Json.h>
#include <algorithm>
#include <chrono>
#include <iostream>
#include <optional>
#include <string>
#include <vector>
using namespace winrt;using namespace Windows::Data::Json;
#include "local-scene-frame.hpp"
static unsigned count=0;
void req(bool v){++count;if(!v)throw std::runtime_error("scene test "+std::to_string(count));}
JsonObject args(std::vector<double> const& p){JsonObject o;JsonArray a;for(auto x:p)a.Append(JsonValue::CreateNumberValue(x));o.Insert(L"params",a);return o;}
int main(){winrt::init_apartment();blood_thread_enter();try{
 double sum_ms=0;for(int k=0;k<25;k++){
  const auto yaw=k*.177,pitch=(k-12)*.11;std::vector<double> p={std::sin(yaw),std::cos(yaw),std::sin(pitch),std::cos(pitch),0};double e=0;
  for(int j=0;j<1+k%4;j++){double x=std::sin(k+j)*3,y=std::cos(k-j)*3,z=k%7-3,sz=.5+(k%11)*.25;e=std::max(e,std::hypot(x,y,z)+sz*.87);p.insert(p.end(),{double((k+j)%3),x,y,z,sz/2});}p[4]=2.12*e/200;
  auto in=dotty_local::SceneFrameRequest::parse(args(p));req(bool(in));auto begin=std::chrono::steady_clock::now();auto v=in->render();sum_ms+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();req(v.ValueType()==JsonValueType::String);
  auto w=v.GetString();req(w.size()==384000);std::vector<uint8_t> expected(288000);req(dotty_scene_raster(p.data(),p.size(),expected.data(),expected.size())==expected.size());
  std::wstring_view chars=L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";for(size_t i=0,j=0;i<w.size();i+=4,j+=3){auto a=chars.find(w[i]),b=chars.find(w[i+1]),c=chars.find(w[i+2]),d=chars.find(w[i+3]);if(a>63||b>63||c>63||d>63)throw 1;uint32_t x=uint32_t(a<<18|b<<12|c<<6|d);if(uint8_t(x>>16)!=expected[j]||uint8_t(x>>8)!=expected[j+1]||uint8_t(x)!=expected[j+2])throw 2;}req(true);
 }
 std::vector<double> p={0,1,0,1,2.12*.87/200,0,0,0,0,.5};req(bool(dotty_local::SceneFrameRequest::parse(args(p))));
 for(auto [i,x]:std::vector<std::pair<size_t,double>>{{0,2},{3,.1},{4,.1},{5,3},{6,3.01},{9,0}}){auto q=p;q[i]=x;req(!dotty_local::SceneFrameRequest::parse(args(q)));}
 p.push_back(1);req(!dotty_local::SceneFrameRequest::parse(args(p)));req(!dotty_local::SceneFrameRequest::parse(JsonObject::Parse(L"{\"params\":[0,1,0,1,0.01,0,0,0,0,\".5\"]}")));
 blood_thread_leave();std::cout<<"PASS "<<count<<" guards/full byte frames; 25-frame mean render+encode "<<sum_ms/25<<" ms\n";return 0;
 }catch(...){blood_thread_leave();return 1;}}
