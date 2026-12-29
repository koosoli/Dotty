#include "layered_transport.hpp"
#include <algorithm>
#include <cstring>
#include <limits>

namespace dotty {
static bool overlaps(const void* a,std::size_t n,const void* b,std::size_t m) noexcept {
    if(!n||!m)return false;
    const auto av=reinterpret_cast<std::uintptr_t>(a),bv=reinterpret_cast<std::uintptr_t>(b);
    return av<=bv?bv-av<n:av-bv<m;
}
static bool ownedLayeredPet(HWND hwnd) noexcept {
    if(!hwnd)return false;
    DWORD pid=0;GetWindowThreadProcessId(hwnd,&pid);
    if(pid!=GetCurrentProcessId())return false;
    const auto ex=GetWindowLongPtrW(hwnd,GWL_EXSTYLE);
    return (ex&WS_EX_LAYERED)!=0&&(ex&WS_EX_NOACTIVATE)!=0;
}
static std::uint8_t mulAlpha(std::uint8_t c,std::uint8_t a) noexcept {
    return static_cast<std::uint8_t>((unsigned(c)*unsigned(a)+127u)/255u);
}
bool layoutBytes(Size size,std::size_t& out) noexcept {
    out=0;
    if(size.w<=0||size.h<=0||size.w>MaxSide||size.h>MaxSide)return false;
    out=static_cast<std::size_t>(size.w)*static_cast<std::size_t>(size.h)*4;
    return true;
}
bool premultiplyRGBA(std::span<const std::uint8_t> in,std::span<std::uint8_t> out) noexcept {
    if(in.empty()||in.size()!=out.size()||in.size()%4||in.size()>std::size_t(MaxSide)*MaxSide*4||overlaps(in.data(),in.size(),out.data(),out.size()))return false;
    for(std::size_t i=0;i<in.size();i+=4){
        const auto r=in[i],g=in[i+1],b=in[i+2],a=in[i+3];
        out[i]=mulAlpha(b,a);out[i+1]=mulAlpha(g,a);out[i+2]=mulAlpha(r,a);out[i+3]=a;
    }
    return true;
}
bool splitPremultiplied(std::span<const std::uint8_t> pbgra,std::span<const std::uint8_t> mask,
                       std::span<std::uint8_t> visual,std::span<std::uint8_t> interactive) noexcept {
    if(pbgra.empty()||pbgra.size()%4||mask.size()!=pbgra.size()/4||visual.size()!=pbgra.size()||interactive.size()!=pbgra.size()
       ||pbgra.size()>std::size_t(MaxSide)*MaxSide*4
       ||overlaps(pbgra.data(),pbgra.size(),visual.data(),visual.size())||overlaps(pbgra.data(),pbgra.size(),interactive.data(),interactive.size())
       ||overlaps(mask.data(),mask.size(),visual.data(),visual.size())||overlaps(mask.data(),mask.size(),interactive.data(),interactive.size())
       ||overlaps(visual.data(),visual.size(),interactive.data(),interactive.size()))return false;
    for(std::size_t j=0;j<mask.size();++j){
        const auto i=j*4;const auto a=pbgra[i+3];
        if(mask[j]>static_cast<std::uint8_t>(Hit::Reply)||pbgra[i]>a||pbgra[i+1]>a||pbgra[i+2]>a)return false;
    }
    for(std::size_t j=0;j<mask.size();++j){
        const auto i=j*4;const bool hit=mask[j]!=0&&pbgra[i+3]!=0;
        for(std::size_t c=0;c<4;++c){visual[i+c]=hit?0:pbgra[i+c];interactive[i+c]=hit?pbgra[i+c]:0;}
    }
    return true;
}
Hit hitAt(Size size,std::span<const std::uint8_t> mask,std::span<const std::uint8_t> interactive,Point p) noexcept {
    std::size_t n=0;if(!layoutBytes(size,n)||mask.size()!=n/4||interactive.size()!=n||
        p.x<0||p.y<0||p.x>=size.w||p.y>=size.h)return Hit::None;
    const auto at=static_cast<std::size_t>(p.y)*size.w+p.x;
    return interactive[at*4+3]!=0&&mask[at]<=static_cast<std::uint8_t>(Hit::Reply)?static_cast<Hit>(mask[at]):Hit::None;
}
Size footprint(unsigned percent) noexcept {
    if(percent<50||percent>150)return {};
    return {int((144u*percent+50u)/100u),int((193u*percent+50u)/100u)};
}
Size dpiPixels(Size dip,unsigned dpi) noexcept {
    if(dip.w<=0||dip.h<=0||dip.w>MaxSide||dip.h>MaxSide||dpi<48||dpi>768)return {};
    const auto w=(std::int64_t(dip.w)*dpi+48)/96,h=(std::int64_t(dip.h)*dpi+48)/96;
    if(w>MaxSide||h>MaxSide)return {};
    return {int(w),int(h)};
}
Rect anchoredBounds(Point anchor,Size avatar,Size expanded,Rect work) noexcept {
    const auto ww=std::int64_t(work.right)-work.left,hh=std::int64_t(work.bottom)-work.top;
    if(ww<=0||hh<=0||avatar.w<=0||avatar.h<=0||expanded.w<=0||expanded.h<=0)return {};
    const auto w=(std::min)(std::int64_t(expanded.w),ww),h=(std::min)(std::int64_t(expanded.h),hh);
    const auto x=std::clamp(std::int64_t(anchor.x)+avatar.w-w,std::int64_t(work.left),std::int64_t(work.right)-w);
    const auto y=std::clamp(std::int64_t(anchor.y)+avatar.h-h,std::int64_t(work.top),std::int64_t(work.bottom)-h);
    return {int(x),int(y),int(x+w),int(y+h)};
}
void MemoryDib::reset() noexcept {
    if(dc_&&old_&&old_!=HGDI_ERROR)SelectObject(dc_,old_);
    if(bitmap_)DeleteObject(bitmap_);
    if(dc_)DeleteDC(dc_);
    dc_=nullptr;bitmap_=nullptr;old_=nullptr;pixels_=nullptr;length_=0;size_={};
}
bool MemoryDib::create(Size physical) noexcept {
    reset();std::size_t n=0;if(!layoutBytes(physical,n))return false;
    BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=physical.w;info.bmiHeader.biHeight=-physical.h; // top-down
    info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
    // Memory DC and DIB only. No screen/window capture, HWND creation or exposure.
    dc_=CreateCompatibleDC(nullptr);if(!dc_)return false;
    void* bits=nullptr;bitmap_=CreateDIBSection(dc_,&info,DIB_RGB_COLORS,&bits,nullptr,0);
    if(!bitmap_||!bits){reset();return false;}
    old_=SelectObject(dc_,bitmap_);if(!old_||old_==HGDI_ERROR){reset();return false;}
    pixels_=static_cast<std::uint8_t*>(bits);length_=n;size_=physical;std::memset(pixels_,0,n);return true;
}
bool MemoryDib::uploadPremultiplied(std::span<const std::uint8_t> pbgra) noexcept {
    if(!pixels_||pbgra.size()!=length_)return false;
    for(std::size_t i=0;i<pbgra.size();i+=4)
        if(pbgra[i]>pbgra[i+3]||pbgra[i+1]>pbgra[i+3]||pbgra[i+2]>pbgra[i+3])return false;
    std::memmove(pixels_,pbgra.data(),length_);return true;
}
bool MemoryDib::present(HWND hwnd,Point p) const noexcept {
    if(!ownedLayeredPet(hwnd)||!dc_||!pixels_)return false;
    POINT dest{p.x,p.y},source{0,0};SIZE shape{size_.w,size_.h};
    BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
    return UpdateLayeredWindow(hwnd,nullptr,&dest,&shape,dc_,&source,0,&blend,ULW_ALPHA)!=FALSE;
}
bool setTopmost(HWND hwnd,bool enabled) noexcept {
    return ownedLayeredPet(hwnd)&&SetWindowPos(hwnd,enabled?HWND_TOPMOST:HWND_NOTOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE)!=FALSE;
}
bool moveWithoutActivation(HWND hwnd,Point p) noexcept {
    return ownedLayeredPet(hwnd)&&SetWindowPos(hwnd,nullptr,p.x,p.y,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE)!=FALSE;
}
}

