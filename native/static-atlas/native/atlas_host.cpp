#include "atlas_host.hpp"
#include "build/avatar.h"
namespace dotty {
bool composeStaticFixture(unsigned avatar,unsigned theme,unsigned size,
  std::span<const std::uint8_t> base,std::vector<std::uint8_t>& straight,
  MemoryDib& visual,MemoryDib& interactive) noexcept {
 try {
  if(avatar>6||theme>6||size<50||size>150)return false;
  auto dim=footprint(size);std::size_t n=0;if(!layoutBytes(dim,n)||base.size()!=n)return false;
  std::vector<std::uint8_t> body(n),prem(n),v(n),i(n),mask(n/4);
  if(dotty_avatar_idle_raster(avatar,theme,size,body.data(),n)!=n||blood_last_trap_code()!=0)return false;
  straight.assign(base.begin(),base.end());
  for(std::size_t j=0;j<n;j+=4){
    if(body[j+3]==0)continue;
    if(body[j+3]!=255)return false; // exact opaque art only
    for(unsigned ch=0;ch<4;++ch)straight[j+ch]=body[j+ch];
    mask[j/4]=static_cast<std::uint8_t>(Hit::Body);
  }
  if(!premultiplyRGBA(straight,prem)||!splitPremultiplied(prem,mask,v,i)||
     !visual.create(dim)||!interactive.create(dim)||!visual.uploadPremultiplied(v)||!interactive.uploadPremultiplied(i))return false;
  return true;
 }catch(...){return false;}
}
}
