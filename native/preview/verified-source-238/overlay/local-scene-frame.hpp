#pragma once
#include "runtime-core.h"
#include <array>
#include <cmath>
namespace dotty_local {
// Single fixed-size pure frame, no file/device/remote request, labels or code.
// LocalBoundary authenticates owner, exact top-frame source, generation, replay.
struct SceneFrameRequest {
 std::array<double,25> p{};size_t n=0;
 static std::optional<SceneFrameRequest> parse(JsonObject const& args){
  try{
   if(args.Size()!=1)return {};auto ar=args.GetNamedArray(L"params");SceneFrameRequest out;out.n=ar.Size();
   if(out.n<10||out.n>25||(out.n-5)%5)return {};
   for(size_t i=0;i<out.n;++i){auto q=ar.GetAt(uint32_t(i));if(q.ValueType()!=JsonValueType::Number)return {};auto x=q.GetNumber();if(!std::isfinite(x))return {};out.p[i]=x;}
   auto& p=out.p;auto unit=[](double s,double c){return std::abs(s)<=1&&std::abs(c)<=1&&std::abs(s*s+c*c-1)<=1e-6;};
   if(!unit(p[0],p[1])||!unit(p[2],p[3])||p[3]<std::cos(1.35)-1e-12||p[4]<=0||p[4]>.1)return {};
   double extent=0;for(size_t i=5;i<out.n;i+=5){
    if(p[i]!=0&&p[i]!=1&&p[i]!=2)return {};for(size_t k=1;k<=3;++k)if(std::abs(p[i+k])>3)return {};
    if(p[i+4]<.25||p[i+4]>1.5)return {};
    extent=std::max(extent,std::hypot(p[i+1],p[i+2],p[i+3])+p[i+4]*1.74);
   }
   if(std::abs(p[4]-2.12*extent/200)>1e-12)return {};
   return out;
  }catch(...){return {};}
 }
 IJsonValue render()const{
  constexpr size_t length=360*200*4;static_assert(length%3==0);
  std::vector<uint8_t> rgb(length);
  if(dotty_scene_raster(p.data(),n,rgb.data(),rgb.size())!=length)return JsonValue::CreateNullValue();
  constexpr wchar_t alphabet[]=L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::wstring wire;wire.resize(length/3*4);
  for(size_t i=0,j=0;i<length;i+=3,j+=4){uint32_t x=uint32_t(rgb[i])<<16|uint32_t(rgb[i+1])<<8|rgb[i+2];for(size_t k=0;k<4;++k)wire[j+k]=alphabet[(x>>(18-k*6))&63];}
  return JsonValue::CreateStringValue(hstring(wire));
 }
};
}
