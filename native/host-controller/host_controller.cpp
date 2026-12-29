#include "host_controller.hpp"
#include <fstream>
#include <iterator>
#include <stdexcept>
namespace dotty_host_fixture {
static std::vector<std::uint8_t> read(const std::string& p){
 std::ifstream f(p,std::ios::binary);if(!f)throw std::runtime_error("fixture asset missing");return {std::istreambuf_iterator<char>(f),{}};
}
Frames::Frames(std::string path){
 std::ifstream in(path);std::size_t n=0;Record r;
 while(in>>r.id>>r.kind>>r.key.avatar>>r.key.theme>>r.key.size>>r.key.dpi>>r.key.phase>>r.key.flags>>r.key.elapsed>>r.dim.w>>r.dim.h>>r.key.source>>n){
  if(n>128||r.id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-")!=std::string::npos)throw std::runtime_error("bad record");
  r.tiles.clear();for(std::size_t i=0;i<n;++i){Tile t;if(!(in>>t.file>>t.x>>t.y>>t.w>>t.h))throw std::runtime_error("missing tile");if(t.file.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-.")!=std::string::npos||t.file.find("..")!=std::string::npos)throw std::runtime_error("bad tile");r.tiles.push_back(t);}
  if(find(r.key))throw std::runtime_error("duplicate key");
  cases_.push_back(r);
 }
 if(cases_.size()!=9)throw std::runtime_error("unexpected fixture count");
}
const Record* Frames::find(Key k)const{for(auto const& c:cases_)if(c.key==k)return &c;return nullptr;}
std::unique_ptr<Frame> Frames::render(Key k)const{
 const Record* c=find(k);if(!c)return {};
 try{
  std::size_t n=0;if(!layoutBytes(c->dim,n))return {};
  auto f=std::make_unique<Frame>();f->prem.resize(n);f->mask.resize(n/4);f->interactive.resize(n);
  const std::string stem="frames/"+c->id;
  auto sourceAlpha=read(stem+".alpha"),dom=read(stem+".dom");
  if(sourceAlpha.size()!=n||dom.size()!=n/4)return {};
  if(c->kind=="static"){
   if(k.phase!=0||k.dpi!=96)return {};
   auto rgba=read(stem+".base");std::vector<std::uint8_t> body(n);
   if(rgba.size()!=n||dotty_avatar_idle_raster(k.avatar,k.theme,k.size,body.data(),n)!=n)return {};
   for(std::size_t j=0;j<n;j+=4){
    if(body[j+3]==0)continue;if(body[j+3]!=255)return {};
    for(unsigned ch=0;ch<4;++ch)rgba[j+ch]=body[j+ch];
   }
   if(!premultiplyRGBA(rgba,f->prem))return {};
  }else if(c->kind=="dynamic"){
   if(dotty_exact_phase_key(true,k.source,k.phase,k.avatar,k.theme,k.size,k.dpi,k.flags,k.elapsed)==0)return {};
   auto scene=read(stem+".scene.pbgra"),hud=read(stem+".hud.pbgra");
   if(scene.size()!=n||hud.size()!=n||dotty_dynamic_compose(scene.data(),n,hud.data(),n,f->prem.data(),n)!=n)return {};
   std::vector<std::uint8_t> occupancy(n/4);
   for(auto const& t:c->tiles){
    if(t.x>=static_cast<unsigned>(c->dim.w)||t.y>=static_cast<unsigned>(c->dim.h)||t.w>static_cast<unsigned>(c->dim.w)-t.x||t.h>static_cast<unsigned>(c->dim.h)-t.y)return {};
    auto bytes=read("frames/"+t.file);
    for(auto y=t.y;y<t.y+t.h;++y)for(auto x=t.x;x<t.x+t.w;++x){auto at=y*c->dim.w+x;if(occupancy[at])return {};occupancy[at]=1;}
    if(dotty_dynamic_tile(c->dim.w,c->dim.h,t.x,t.y,t.w,t.h,bytes.data(),bytes.size(),f->prem.data(),n)!=bytes.size())return {};
   }
  }else return {};
  if(blood_last_trap_code()!=0)return {};
  for(std::size_t j=0;j<n;j+=4)if(f->prem[j+3]!=sourceAlpha[j+3])return {};
  if(dotty_hit_gate(dom.data(),dom.size(),sourceAlpha.data(),n,f->mask.data(),f->mask.size())!=n/4)return {};
  std::vector<std::uint8_t> decorative(n);
  if(!splitPremultiplied(f->prem,f->mask,decorative,f->interactive)||!f->visualDib.create(c->dim)||!f->inputDib.create(c->dim)||
     !f->visualDib.uploadPremultiplied(decorative)||!f->inputDib.uploadPremultiplied(f->interactive))return {};
  return f;
 }catch(...){return {};}
}
void Controller::releaseNative()noexcept{
 input_.mapReady=false;input_.cancel();input_.lastTap=false;input_.hovered=false;input_.events.clear();
 input_.mask.clear();input_.interactive.clear();frame_.reset();
}
void Controller::handoff(Route r)noexcept{releaseNative();route_=r;}
unsigned Controller::owners()const{return unsigned(nativeVisibleIntent()&&frame_!=nullptr)+unsigned(localVisibleIntent());}
bool Controller::select(Key k){
 desired_=k;
 if(panel_.panel()!=L"none"){handoff(Route::LocalPanel);return false;}
 if(!fixture_||svc_.model.size!=k.size||svc_.model.dpi!=k.dpi){handoff(Route::LocalFallback);return false;}
 const auto* c=frames_.find(k);if(!c){handoff(Route::LocalFallback);return false;}
 const auto expected=Size{svc_.model.bounds.right-svc_.model.bounds.left,svc_.model.bounds.bottom-svc_.model.bounds.top};
 if(c->dim.w!=expected.w||c->dim.h!=expected.h){handoff(Route::LocalFallback);return false;}
 auto result=frames_.render(k);if(!result){handoff(Route::LocalFallback);return false;}
 // Transactional swap: clear previous owner and input before committing new
 // route. No actual HWND presentation in this controller.
 releaseNative();frame_=std::move(result);
 input_.dimensions=c->dim;input_.dpi=k.dpi;input_.size=k.size;input_.origin={svc_.model.bounds.left,svc_.model.bounds.top};
 input_.mask=frame_->mask;input_.interactive=frame_->interactive;input_.mapReady=true;
 svc_.model.invalidated=false;svc_.hoverFallback=false;
 route_=k.phase?Route::NativeAnimated:Route::NativeCollapsed;
 return true;
}
bool Controller::input(HWND w,dotty_local::LocalSource const& s,uint32_t generation,Monitor monitor){
 if(!nativeVisibleIntent())return false;
 if(!input_.mapReady){handoff(Route::LocalFallback);return false;}
 if(!svc_.consume(w,s,generation,monitor))return false;
 if(panel_.panel()!=L"none")handoff(Route::LocalPanel);
 else if(svc_.model.invalidated||!input_.mapReady||svc_.hoverFallback)handoff(Route::LocalFallback);
 return true;
}
bool Controller::dismiss(dotty_local::LocalSource const& s,std::wstring_view raw,Monitor current,Key currentKey){
 if(route_!=Route::LocalPanel||!svc_.closeFromLocal(s,raw,current))return false;
 // The persistent collapsed anchor is restored by Service. Current requested
 // phase must still have a verified frame+hit key; stale times never guessed.
 handoff(Route::LocalFallback);(void)select(currentKey);return true;
}
}
