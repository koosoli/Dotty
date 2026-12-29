#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wincodec.h>
#include <objidl.h>
#include <wrl/client.h>
#include <cstdint>
#include <cstring>
#include <vector>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <bcrypt.h>
#include <array>
#include <string_view>
#include "runtime-core.h"
using Microsoft::WRL::ComPtr;
namespace {
constexpr size_t InputMax=12000000,OutputMax=16*1024*1024,PixelMax=12000000;
bool dimensions(UINT w,UINT h){return w&&h&&w<=8192&&h<=8192&&uint64_t(w)*h<=PixelMax;}
class BoundedStream final:public IStream{
 std::atomic<ULONG> refs{1};std::vector<uint8_t> data_;size_t pos_=0,cap_;
 public:
 explicit BoundedStream(size_t cap):cap_(cap){data_.reserve(cap);}
 const auto& bytes()const{return data_;}
 HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid,void** pp)override{
  if(!pp)return E_POINTER;*pp=nullptr;if(riid==IID_IUnknown||riid==IID_ISequentialStream||riid==IID_IStream){*pp=static_cast<IStream*>(this);AddRef();return S_OK;}return E_NOINTERFACE;
 }
 ULONG STDMETHODCALLTYPE AddRef()override{return ++refs;}
 ULONG STDMETHODCALLTYPE Release()override{auto n=--refs;if(!n)delete this;return n;}
 HRESULT STDMETHODCALLTYPE Read(void* pv,ULONG cb,ULONG* got)override{
  if(got)*got=0;if(!pv&&cb)return STG_E_INVALIDPOINTER;auto n=pos_>=data_.size()?0:std::min(size_t(cb),data_.size()-pos_);if(n)std::memcpy(pv,data_.data()+pos_,n);pos_+=n;if(got)*got=ULONG(n);return n==cb?S_OK:S_FALSE;
 }
 HRESULT STDMETHODCALLTYPE Write(const void* pv,ULONG cb,ULONG* written)override{
  if(written)*written=0;if(!pv&&cb)return STG_E_INVALIDPOINTER;if(pos_>cap_||cb>cap_-pos_)return STG_E_MEDIUMFULL;
  try{if(pos_+cb>data_.size())data_.resize(pos_+cb);if(cb)std::memcpy(data_.data()+pos_,pv,cb);pos_+=cb;if(written)*written=cb;return S_OK;}catch(...){return E_OUTOFMEMORY;}
 }
 HRESULT STDMETHODCALLTYPE Seek(LARGE_INTEGER move,DWORD origin,ULARGE_INTEGER* at)override{
  int64_t base=origin==STREAM_SEEK_SET?0:origin==STREAM_SEEK_CUR?int64_t(pos_):origin==STREAM_SEEK_END?int64_t(data_.size()):-1;
  if(base<0||move.QuadPart<-base||move.QuadPart>int64_t(cap_)-base)return STG_E_INVALIDFUNCTION;pos_=size_t(base+move.QuadPart);if(at)at->QuadPart=pos_;return S_OK;
 }
 HRESULT STDMETHODCALLTYPE SetSize(ULARGE_INTEGER n)override{if(n.QuadPart>cap_)return STG_E_MEDIUMFULL;try{data_.resize(size_t(n.QuadPart));return S_OK;}catch(...){return E_OUTOFMEMORY;}}
 HRESULT STDMETHODCALLTYPE CopyTo(IStream*,ULARGE_INTEGER,ULARGE_INTEGER*,ULARGE_INTEGER*)override{return E_NOTIMPL;}
 HRESULT STDMETHODCALLTYPE Commit(DWORD)override{return S_OK;}
 HRESULT STDMETHODCALLTYPE Revert()override{return STG_E_REVERTED;}
 HRESULT STDMETHODCALLTYPE LockRegion(ULARGE_INTEGER,ULARGE_INTEGER,DWORD)override{return STG_E_INVALIDFUNCTION;}
 HRESULT STDMETHODCALLTYPE UnlockRegion(ULARGE_INTEGER,ULARGE_INTEGER,DWORD)override{return STG_E_INVALIDFUNCTION;}
 HRESULT STDMETHODCALLTYPE Stat(STATSTG* s,DWORD)override{if(!s)return E_POINTER;std::memset(s,0,sizeof(*s));s->type=STGTY_STREAM;s->cbSize.QuadPart=data_.size();s->grfMode=STGM_READWRITE;return S_OK;}
 HRESULT STDMETHODCALLTYPE Clone(IStream**)override{return E_NOTIMPL;}
};
constexpr std::string_view StandardSHA="2b3aa1645779a9e634744faf9b01e9102b0c9b88fd6deced7934df86b949af7e";
bool sha_matches(const uint8_t* src,size_t size,std::string_view wanted){
 if(size>8192||wanted.size()!=64)return false;
 BCRYPT_ALG_HANDLE alg=nullptr;BCRYPT_HASH_HANDLE hash=nullptr;std::array<uint8_t,32> digest{};
 bool good=BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)>=0&&BCryptCreateHash(alg,&hash,nullptr,0,nullptr,0,0)>=0&&BCryptHashData(hash,const_cast<PUCHAR>(src),ULONG(size),0)>=0&&BCryptFinishHash(hash,digest.data(),ULONG(digest.size()),0)>=0;
 if(hash)BCryptDestroyHash(hash);if(alg)BCryptCloseAlgorithmProvider(alg,0);
 if(!good)return false;constexpr char hex[]="0123456789abcdef";for(size_t i=0;i<32;i++)if(wanted[i*2]!=hex[digest[i]>>4]||wanted[i*2+1]!=hex[digest[i]&15])return false;return true;
}
uint32_t be(const uint8_t* p){return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3];}
bool pinned_png_profile(const uint8_t* src,size_t size){
 if(size<4||size>8192)return false;auto end=std::find(src,src+size,0);if(end==src||end-src>79||end>=src+size-2||end[1]!=0)return false;
 auto data=end+2;auto n=size_t(src+size-data);
 constexpr std::string_view pins[]={"6f6e7b7fb3b79f344f8535a50bd182c73aa71c7b3cc21e8baf630e673adbd280","80e79ecf6f2fbcc7641c08a003c5a2331c0e703281d8d934be5643eaa558bbdb","01590d709133d4af9445482d2e7ce1a07c2acf8dac43dd00fe8829192f2bd0e0","30fe9f5c8687e85321936a68a6d7787317e9912b2057b0fc384ce0f2ba3ae22f","c5fe728e34150b1927911e6c0fbc02ff931f688bd50914d659b10563d9a3cd55","fcae84f6566b1c9e866901749268b286bcf802e0114173c963a46d6a9f559fd4","2655b360c4e631ce3a60695533e7fc02e690b53b625da38f5e74eda3635ca943","1105f0087faeb6760ec2af22f800489daba0de1aff7a6c40cd13c4cbe5fe5050"};
 for(auto pin:pins)if(sha_matches(data,n,pin))return true;return false;
}
// Authorize only one exact pinned standard profile, before WIC has any
// opportunity to decompress it. The original, unchanged parser then checks
// all remaining framing and metadata, not a more permissive alternate parser.
uint32_t standard_icc_policy(const uint8_t* data,size_t n){
 size_t start=0,stop=0;
 if(data[0]==137){
  bool idat=false;size_t at=8,count=0;
  while(at+12<=n&&count++<4096){auto len=be(data+at),tag=be(data+at+4);if(len>n-at-12)return 0;
   if(tag==0x49444154)idat=true;
   if(tag==0x69434350){if(start||idat||!pinned_png_profile(data+at+8,len)||dotty_zip_crc32(data+at+4,len+4)!=be(data+at+8+len)||blood_last_trap_code()!=0)return 0;start=at;stop=at+12+len;}
   if(tag==0x73524742)return 0; // do not accept contradictory declaration
   at+=12+len;
  }
  if(at!=n)return 0;
 }else if(data[0]==255&&data[1]==216){
  size_t at=2,count=0;while(at+4<=n&&count++<4096){size_t mark=at;if(data[at++]!=255)return 0;while(at<n&&data[at]==255)at++;if(at>=n)return 0;auto m=data[at++];if(m==218)break;
   if(at+2>n)return 0;size_t len=(size_t(data[at])<<8)|data[at+1];if(len<2||len>n-at)return 0;
   if(m==226){if(start||len!=2+14+3144||std::memcmp(data+at+2,"ICC_PROFILE\0",12)||data[at+14]!=1||data[at+15]!=1||!sha_matches(data+at+16,3144,StandardSHA))return 0;start=mark;stop=at+len;}
   at+=len;
  }
 }else return 0;
 if(!start||stop<=start)return 0;std::vector<uint8_t> stripped;stripped.reserve(n-(stop-start));stripped.insert(stripped.end(),data,data+start);stripped.insert(stripped.end(),data+stop,data+n);
 auto policy=dotty_wic_source_policy(stripped.data(),stripped.size());return blood_last_trap_code()==0?policy:0;
}
struct Image {ComPtr<IWICImagingFactory> factory;ComPtr<IWICBitmapDecoder> decoder;ComPtr<IWICBitmapFrameDecode> frame;ComPtr<IWICStream> stream;ComPtr<IWICColorTransform> transform;ComPtr<IWICColorContext> source_context,target_context;ComPtr<IWICBitmapSource> source;UINT w=0,h=0;};
bool open_image(const uint8_t* input,size_t n,UINT w,UINT h,Image& image,bool profile=false){
 if(!input||n<33||n>InputMax||!dimensions(w,h))return false;
 bool png=input[0]==137&&input[1]==80&&input[2]==78&&input[3]==71;
 bool jpg=input[0]==255&&input[1]==216;
 if(!png&&!jpg)return false;
 if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&image.factory)))||
    FAILED(image.factory->CreateStream(&image.stream))||
    FAILED(image.stream->InitializeFromMemory(const_cast<BYTE*>(input),DWORD(n))))return false;
 const CLSID& cls=png?CLSID_WICPngDecoder:CLSID_WICJpegDecoder;
 if(FAILED(CoCreateInstance(cls,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&image.decoder)))||
    FAILED(image.decoder->Initialize(image.stream.Get(),WICDecodeMetadataCacheOnLoad)))return false;
 UINT count=0;if(FAILED(image.decoder->GetFrameCount(&count))||count!=1||
    FAILED(image.decoder->GetFrame(0,&image.frame))||
    FAILED(image.frame->GetSize(&image.w,&image.h))||image.w!=w||image.h!=h)return false;
 image.source=image.frame;
 if(profile){
  UINT nctx=0;if(FAILED(image.frame->GetColorContexts(0,nullptr,&nctx))||nctx!=1||FAILED(image.factory->CreateColorContext(&image.source_context)))return false;
  IWICColorContext* ctx=image.source_context.Get();if(FAILED(image.frame->GetColorContexts(1,&ctx,&nctx))||nctx!=1)return false;
  UINT len=0;if(FAILED(ctx->GetProfileBytes(0,nullptr,&len))||len!=3144)return false;
  std::array<BYTE,3144> bytes{};if(FAILED(ctx->GetProfileBytes(UINT(bytes.size()),bytes.data(),&len))||len!=bytes.size()||!sha_matches(bytes.data(),bytes.size(),StandardSHA))return false;
  if(FAILED(image.factory->CreateColorContext(&image.target_context))||FAILED(image.target_context->InitializeFromExifColorSpace(1))||FAILED(image.factory->CreateColorTransformer(&image.transform))||FAILED(image.transform->Initialize(image.frame.Get(),ctx,image.target_context.Get(),GUID_WICPixelFormat32bppBGRA)))return false;
  image.source=image.transform;
 }
 return true;
}
bool convert_source(IWICImagingFactory* f,IWICBitmapSource* src,REFWICPixelFormatGUID fmt,ComPtr<IWICBitmapSource>& out){
 WICPixelFormatGUID original{};if(FAILED(src->GetPixelFormat(&original)))return false;
 if(original==fmt){out=src;return true;}
 ComPtr<IWICFormatConverter> c;BOOL can=FALSE;
 if(FAILED(f->CreateFormatConverter(&c))||FAILED(c->CanConvert(original,fmt,&can))||!can||
    FAILED(c->Initialize(src,fmt,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom)))return false;
 out=c;return true;
}
}
static uint64_t pixels_impl(const uint8_t* input,size_t n,uint32_t w,uint32_t h,
 uint32_t premul,uint8_t* output,size_t cap,bool profile=false) noexcept{
 try{
  if(premul>1||!output||!dimensions(w,h)||cap!=uint64_t(w)*h*4)return 0;
  Image image;if(!open_image(input,n,w,h,image,profile))return 0;
  ComPtr<IWICBitmapSource> source;if(!convert_source(image.factory.Get(),image.source.Get(),premul?GUID_WICPixelFormat32bppPBGRA:GUID_WICPixelFormat32bppBGRA,source))return 0;
  std::vector<uint8_t> scratch(cap);
  if(FAILED(source->CopyPixels(nullptr,w*4,UINT(cap),scratch.data())))return 0;
  std::memcpy(output,scratch.data(),cap);return cap;
 }catch(...){return 0;}
}
// Separable Lanczos3 on premultiplied BGRA, independent of straight RGB.
// This finite normalized kernel is bounded by the validated source dimensions.
namespace {
struct Filter { unsigned offset; std::vector<int> weights; };
std::vector<Filter> filters(UINT src,UINT dst){
 std::vector<Filter> result;result.reserve(dst);
 constexpr int ONE=1<<14;
 const double scale=double(dst)/src,support=3.0/scale;
 auto lanczos=[](double x){constexpr double pi=3.14159265358979323846;x=std::abs(x);if(x<1e-8)return 1.0;if(x>=3)return 0.0;return std::sin(pi*x)*std::sin(pi*x/3)*3/(pi*pi*x*x);};
 for(UINT i=0;i<dst;i++){
  const double center=(i+0.5)/scale;
  int lo=std::max(0,int(std::floor(center-support))),hi=std::min(int(src)-1,int(std::ceil(center+support)));
  std::vector<double> vals;double sum=0;for(int j=lo;j<=hi;j++){double v=lanczos((j+0.5-center)*scale);vals.push_back(v);sum+=v;}
  Filter f{unsigned(lo),{}};int fixed=0;for(auto v:vals){auto k=int(v/sum*ONE);f.weights.push_back(k);fixed+=k;}
  f.weights[f.weights.size()/2]+=ONE-fixed;result.push_back(std::move(f));
 }
 return result;
}
uint8_t channel(int n){return uint8_t(std::clamp(n>>14,0,255));}
void accumulate(const uint8_t* src,size_t stride,const Filter& f,uint8_t* dest,bool alpha){
 int v[4]{};for(size_t k=0;k<f.weights.size();k++){auto p=src+(f.offset+k)*stride;auto w=f.weights[k];for(int c=0;c<4;c++)v[c]+=int(p[c])*w;}
 for(int c=0;c<4;c++)dest[c]=channel(v[c]);
 if(alpha)dest[3]=std::max({dest[0],dest[1],dest[2],dest[3]});
}
bool resample(IWICImagingFactory* factory,IWICBitmapSource* source,UINT w,UINT h,UINT ow,UINT oh,std::vector<uint8_t>& output){
 ComPtr<IWICBitmapSource> pbgra;if(!convert_source(factory,source,GUID_WICPixelFormat32bppPBGRA,pbgra))return false;
 auto fx=filters(w,ow),fy=filters(h,oh);
 std::vector<uint8_t> row(size_t(w)*4),mid(size_t(ow)*h*4);output.resize(size_t(ow)*oh*4);
 for(UINT y=0;y<h;y++){
  WICRect r{0,INT(y),INT(w),1};if(FAILED(pbgra->CopyPixels(&r,w*4,w*4,row.data())))return false;
  for(UINT x=0;x<ow;x++)accumulate(row.data(),4,fx[x],mid.data()+(size_t(y)*ow+x)*4,false);
 }
 for(UINT y=0;y<oh;y++)for(UINT x=0;x<ow;x++)accumulate(mid.data()+x*4,ow*4,fy[y],output.data()+(size_t(y)*ow+x)*4,true);
 return true;
}
}
// Experimental bounded native codec; caller validates source policy and
// chooses output mode. Exact geometry, no file path, no metadata writes from
// source. format 0 PNG, 1 JPEG. premul 0 straight BGRA, 1 WIC premul pipeline.
// interpolation retained only in test ABI; all resize uses the bounded Lanczos3 kernel.
static uint64_t convert_impl(const uint8_t* input,size_t n,uint32_t w,uint32_t h,
 uint32_t x,uint32_t y,uint32_t cw,uint32_t ch,uint32_t ow,uint32_t oh,uint32_t format,uint32_t premul,uint32_t interpolation,
 uint8_t* output,size_t cap,bool profile=false) noexcept{
 try{
  if(!output||!cap||cap>OutputMax||format>1||premul>2||interpolation>4||!dimensions(w,h)||!dimensions(ow,oh)||
     !cw||!ch||x>w||y>h||cw>w-x||ch>h-y||ow>cw||oh>ch)return 0;
  Image image;if(!open_image(input,n,w,h,image,profile))return 0;
  ComPtr<IWICBitmapSource> source;if(!convert_source(image.factory.Get(),image.source.Get(),premul?GUID_WICPixelFormat32bppPBGRA:GUID_WICPixelFormat32bppBGRA,source))return 0;
  ComPtr<IWICBitmapClipper> clip;
  if(x||y||cw!=w||ch!=h){
   WICRect r{INT(x),INT(y),INT(cw),INT(ch)};
   if(FAILED(image.factory->CreateBitmapClipper(&clip))||FAILED(clip->Initialize(source.Get(),&r)))return 0;source=clip;
  }
  std::vector<uint8_t> resized_pixels;
  ComPtr<IWICBitmap> resized_bitmap;
  if(ow!=cw||oh!=ch){
   {
    if(!resample(image.factory.Get(),source.Get(),cw,ch,ow,oh,resized_pixels)||FAILED(image.factory->CreateBitmapFromMemory(ow,oh,GUID_WICPixelFormat32bppPBGRA,ow*4,UINT(resized_pixels.size()),resized_pixels.data(),&resized_bitmap)))return 0;source=resized_bitmap;
   }
  }
  // Encode the composited PBGRA channels over black for JPEG, as the
  // original Skia alpha conversion does. For PNG mode2 explicitly
  // unpremultiply with rounded integer channels rather than WIC's converter.
  std::vector<uint8_t> pixels,packed;
  ComPtr<IWICBitmap> memory_bitmap;
  if(format||premul==2){
   ComPtr<IWICBitmapSource> pbgra;if(!convert_source(image.factory.Get(),source.Get(),GUID_WICPixelFormat32bppPBGRA,pbgra))return 0;
   pixels.resize(size_t(ow)*oh*4);
   if(FAILED(pbgra->CopyPixels(nullptr,ow*4,UINT(pixels.size()),pixels.data())))return 0;
   if(format){
    packed.resize(size_t(ow)*oh*3);
    for(size_t i=0;i<size_t(ow)*oh;i++){packed[i*3]=pixels[i*4];packed[i*3+1]=pixels[i*4+1];packed[i*3+2]=pixels[i*4+2];}
    if(FAILED(image.factory->CreateBitmapFromMemory(ow,oh,GUID_WICPixelFormat24bppBGR,ow*3,UINT(packed.size()),packed.data(),&memory_bitmap)))return 0;
   }else{
    for(size_t i=0;i<pixels.size();i+=4){uint32_t a=pixels[i+3];for(size_t c=0;c<3;c++)pixels[i+c]=a?uint8_t(std::min(255u,(uint32_t(pixels[i+c])*255+a/2)/a)):0;}
    if(FAILED(image.factory->CreateBitmapFromMemory(ow,oh,GUID_WICPixelFormat32bppBGRA,ow*4,UINT(pixels.size()),pixels.data(),&memory_bitmap)))return 0;
   }
   source=memory_bitmap;
  }else{
   ComPtr<IWICBitmapSource> straight;if(!convert_source(image.factory.Get(),source.Get(),GUID_WICPixelFormat32bppBGRA,straight))return 0;source=straight;
  }
  ComPtr<IWICBitmapEncoder> encoder;
  const CLSID& cls=format?CLSID_WICJpegEncoder:CLSID_WICPngEncoder;
  if(FAILED(CoCreateInstance(cls,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&encoder))))return 0;
  auto raw=new BoundedStream(cap);ComPtr<IStream> stream;stream.Attach(raw);
  if(FAILED(encoder->Initialize(stream.Get(),WICBitmapEncoderNoCache)))return 0;
  ComPtr<IWICBitmapFrameEncode> frame;ComPtr<IPropertyBag2> opts;
  if(FAILED(encoder->CreateNewFrame(&frame,&opts)))return 0;
  if(format){
   PROPBAG2 p{};p.pstrName=const_cast<LPOLESTR>(L"ImageQuality");VARIANT quality;VariantInit(&quality);quality.vt=VT_R4;quality.fltVal=0.9f;
   if(!opts||FAILED(opts->Write(1,&p,&quality)))return 0;
  }
  if(FAILED(frame->Initialize(opts.Get()))||FAILED(frame->SetSize(ow,oh)))return 0;
  WICPixelFormatGUID fmt=format?GUID_WICPixelFormat24bppBGR:GUID_WICPixelFormat32bppBGRA;
  if(FAILED(frame->SetPixelFormat(&fmt))||fmt!=(format?GUID_WICPixelFormat24bppBGR:GUID_WICPixelFormat32bppBGRA)||
     FAILED(frame->WriteSource(source.Get(),nullptr))||FAILED(frame->Commit())||FAILED(encoder->Commit()))return 0;
  const auto& bytes=raw->bytes();if(bytes.empty()||bytes.size()>cap)return 0;
  std::memcpy(output,bytes.data(),bytes.size());return bytes.size();
 }catch(...){return 0;}
}

// Test-only raw exploratory ABI, not part of guarded native service.
#ifdef DOTTY_WIC_AUDIT
extern "C" __declspec(dllexport) uint64_t dotty_wic_pixels(const uint8_t* input,size_t n,uint32_t w,uint32_t h,uint32_t premul,uint8_t* out,size_t cap) noexcept{
 return pixels_impl(input,n,w,h,premul,out,cap);
}
extern "C" __declspec(dllexport) uint64_t dotty_wic_convert(const uint8_t* input,size_t n,uint32_t w,uint32_t h,uint32_t x,uint32_t y,uint32_t cw,uint32_t ch,uint32_t ow,uint32_t oh,uint32_t format,uint32_t premul,uint32_t interpolation,uint8_t* out,size_t cap) noexcept{
 return convert_impl(input,n,w,h,x,y,cw,ch,ow,oh,format,premul,interpolation,out,cap);
}
#endif
namespace {
struct Info{uint32_t policy,w,h;bool profile;};
Info info(const uint8_t* data,size_t n){
 if(!data||n<33||n>InputMax)return {};
 auto p=dotty_wic_source_policy(data,n);
 if(blood_last_trap_code()!=0)return {};bool profile=false;if(!p){p=standard_icc_policy(data,n);profile=p!=0;}if(p!=1&&p!=2)return {};
 auto dims=dotty_image_dimensions(data,data[0]==137?33:n);
 if(!dims||blood_last_trap_code()!=0)return {};
 Info out{p,uint32_t(dims>>32),uint32_t(dims),profile};
 return dimensions(out.w,out.h)?out:Info{};
}
uint32_t round_positive(double v){auto low=uint32_t(v);return low+uint32_t(v-low>=0.5);}
}
// Stable status: 0 invalid/error, 1 supported original-size/native pixels,
// 2 native resample or pinned-sRGB JPEG transform (geometry exact, pixel differences),
// 3 unsupported source color/framing, 4 resize requires explicit native policy.
// No output bytes or metadata are published on 0/3/4. Codec bytes are not
// guaranteed identical to Skia, even status1; RGB premultiplied/raw or
// decoded pixels verified on bounded synthetic supported fixture classes.
extern "C" __declspec(dllexport) uint32_t dotty_native_image_pixels(const uint8_t* data,size_t n,
 uint8_t* output,size_t cap,uint32_t* width,uint32_t* height,size_t* length) noexcept{
 if(!width||!height||!length)return 0;*length=0;
 try{
  auto a=info(data,n);if(!a.policy)return 3;
  const auto size=uint64_t(a.w)*a.h*4;if(cap!=size||!output)return 0;
  auto got=pixels_impl(data,n,a.w,a.h,1,output,cap,a.profile);if(got!=size)return 0;
  *width=a.w;*height=a.h;*length=size_t(got);return a.profile&&data[0]==255?2:1;
 }catch(...){return 0;}
}
// preview=1: PNG only, full image, old width cap1280; no file/clipboard I/O.
// preview=0: existing full/square/wide crop and optional 256/640/1280 edge.
// permit_resample is a trusted host policy (not arbitrary page input); caller
// can require exact-family geometry and decline nonidentical interpolation.
extern "C" __declspec(dllexport) uint32_t dotty_native_image_convert(const uint8_t* data,size_t n,
 uint32_t mode,uint32_t edge,uint32_t format,uint32_t preview,uint32_t permit_resample,
 uint8_t* output,size_t cap,uint32_t* width,uint32_t* height,size_t* length) noexcept{
 if(!width||!height||!length)return 0;*length=0;
 try{
  if(!output||!cap||cap>OutputMax||mode>2||format>1||preview>1||permit_resample>1||
     (edge!=0&&edge!=256&&edge!=640&&edge!=1280))return 0;
  auto a=info(data,n);if(!a.policy)return 3;
  if(preview&&(data[0]!=137||mode!=0||format!=0||edge!=0))return 0;
  auto v=dotty_image_crop(a.w,a.h,int32_t(mode));if(!v||blood_last_trap_code()!=0)return 0;
  uint32_t x=uint32_t(v>>48),y=uint32_t((v>>32)&65535),cw=uint32_t((v>>16)&65535),ch=uint32_t(v&65535),ow=cw,oh=ch;
  if(preview&&cw>1280){ow=1280;oh=std::max(1u,round_positive(double(ch)*1280/cw));}
  else if(!preview&&edge&&std::max(cw,ch)>edge){
   const auto scale=double(edge)/std::max(cw,ch);
   ow=std::max(1u,round_positive(cw*scale));oh=std::max(1u,round_positive(ch*scale));
  }
  bool resized=ow!=cw||oh!=ch;
  const bool approximate=resized||(a.profile&&data[0]==255);
  if(approximate&&!permit_resample)return 4;
  // All resampling runs on premultiplied BGRA, not straight alpha.
  // Explicit native-quality permission also covers verified sRGB JPEG transform.
  const uint32_t premul=(a.policy==2||resized)?2:0;
  auto length_native=convert_impl(data,n,a.w,a.h,x,y,cw,ch,ow,oh,format,premul,4,output,cap,a.profile);
  if(!length_native)return 0;
  *width=ow;*height=oh;*length=size_t(length_native);return approximate?2:1;
 }catch(...){return 0;}
}
