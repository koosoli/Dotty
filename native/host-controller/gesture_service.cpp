#include "gesture_service.hpp"
#include <algorithm>
#include <cmath>
namespace dotty_gesture {
static int scaled(int dip,unsigned dpi){return static_cast<int>(std::floor(double(dip)*dpi/96.0+.5));}
Size Model::panelSize(std::wstring_view p,unsigned size,unsigned dpi) noexcept{
 auto a=dotty::footprint(size);if(p==L"none")return dotty::dpiPixels(a,dpi);
 int w=0,h=0;
 if(p==L"chat"){w=385;h=350;}else if(p==L"reply"){w=410;h=545;}else if(p==L"peek"){w=310;h=325;}
 else if(p==L"brain"){w=420;h=550;}else if(p==L"coding"){w=430;h=510;}else if(p==L"history"){w=420;h=610;}
 else if(p==L"settings"){w=440;h=625;}else return {};
 return dotty::dpiPixels({(std::max)(w,a.w),(std::max)(a.h,h-106+a.h)},dpi);
}
bool Model::drag(int dx,int dy,Monitor target) noexcept{
 const auto s=panelSize(L"none",size,target.dpi);if(s.w<=0||s.h<=0)return false;
 dx=std::clamp(dx,-1000,1000);dy=std::clamp(dy,-1000,1000);
 // Source dragBounds moves bottom-right; use physical coordinates and selected
 // synthetic cursor monitor rather than querying real desktop/cursor.
 const auto px=scaled(dx,dpi),py=scaled(dy,dpi);
 const auto proposed=dotty::anchoredBounds({bounds.right+px-s.w,bounds.bottom+py-s.h},s,s,target.work);
 if(proposed.right<=proposed.left||proposed.bottom<=proposed.top)return false;
 invalidated=(dpi!=target.dpi);dpi=target.dpi;bounds=proposed;return true;
}
bool Model::resize(int dx,int dy,Monitor m) noexcept{
 if(m.dpi!=dpi)return false;
 const auto next=dotty_avatar_resize(size,dx,dy);if(next==size){invalidated=false;return true;}
 auto rect=dotty::resizeAtTopRight(bounds,panelSize(L"none",next,dpi),m.work);
 if(rect.right<=rect.left||rect.bottom<=rect.top)return false;
 size=next;bounds=rect;invalidated=true;return true;
}
bool Model::layout(std::wstring_view p,Monitor m) noexcept{
 if(m.dpi!=dpi)return false;
 // Source avatarBounds uses persistent collapsed anchor while panel is open.
 // Clamping an expanded panel at a monitor edge must not move that anchor.
 const bool opening=p!=L"none";
 const Rect anchor=panelOpen?savedCollapsed:bounds;
 const Size old{anchor.right-anchor.left,anchor.bottom-anchor.top};
 const Size target=panelSize(p,size,dpi);
 if(target.w<=0||target.h<=0)return false;
 const auto next=dotty::anchoredBounds({anchor.left,anchor.top},old,target,m.work);
 if(next.right<=next.left||next.bottom<=next.top)return false;
 if(opening&&!panelOpen)savedCollapsed=anchor;
 panelOpen=opening;bounds=next;invalidated=true;return true;
}
bool Service::currentBinding()const{
 try{
  const auto snapshot=winrt::Windows::Data::Json::JsonObject::Parse(winrt::hstring(gate_.state_message(winrt::Windows::Data::Json::JsonObject{})));
  return dotty_bridge::field(snapshot,L"owner",96)==ownerToken_&&dotty_transport::bounded_integer(snapshot,L"generation",0xffffffff)==generation_;
 }catch(...){return false;}
}
bool Service::valid(HWND candidate,LocalSource const& s,uint32_t generation)const{
 if(!candidate||candidate!=owner_||generation!=generation_||s.controller!=source_.controller||!gate_.matches(s)||!currentBinding()||!IsWindow(candidate))return false;
 DWORD process=0;GetWindowThreadProcessId(candidate,&process);
 return process==GetCurrentProcessId()&&!IsWindowVisible(candidate)&&GetFocus()!=candidate&&GetForegroundWindow()!=candidate&&
   reinterpret_cast<HiddenFixtureHost*>(GetWindowLongPtrW(candidate,GWLP_USERDATA))==host_&&
   (GetWindowLongPtrW(candidate,GWL_EXSTYLE)&WS_EX_NOACTIVATE)!=0;
}
void Service::invalidateMap(){host_->mapReady=false;host_->cancel();host_->origin={model.bounds.left,model.bounds.top};host_->dpi=model.dpi;}
void Service::open(std::wstring_view name,FocusIntent request,Monitor current){
 if(panel_.panel()!=L"none"||!model.layout(name,current))return;
 panel_.set_panel(name);focus=request;++panelEpoch;invalidateMap();
}
bool Service::consume(HWND candidate,LocalSource const& s,uint32_t generation,Monitor selected){
 if(!valid(candidate,s,generation))return false;
 auto intents=std::move(host_->events);host_->events.clear();
 for(auto e:intents){
  if(e.type==Intent::HoverEnter){hoverFallback=true;continue;}
  if(e.type==Intent::HoverLeave){hoverFallback=false;continue;}
  if(panel_.panel()!=L"none")continue; // native collapsed route relinquishes all panel interactions
  switch(e.type){
  case Intent::Chat:open(L"chat",FocusIntent::chat_input,selected);break;
  case Intent::Reply:open(L"reply",FocusIntent::reply_input,selected);break;
  case Intent::Brain:open(L"brain",FocusIntent::none,selected);break;
  case Intent::Coding:open(L"coding",FocusIntent::none,selected);break;
  case Intent::Settings:open(L"settings",FocusIntent::none,selected);break;
  // Privileged actions deferred as explicit typed intent only. No permit arm,
  // external dialog, vision capture, microphone, menu, or shutdown.
  case Intent::Voice:deferred=Deferred::voice;break;
  case Intent::Vision:deferred=Deferred::vision;break;
  case Intent::Menu:deferred=Deferred::menu;break;
  case Intent::Close:deferred=Deferred::close;break;
  case Intent::Drag:
   if(model.drag(e.dx,e.dy,selected)){host_->origin={model.bounds.left,model.bounds.top};if(model.invalidated)invalidateMap();}
   break;
  case Intent::Resize:if(model.resize(e.dx,e.dy,selected)&&model.invalidated)invalidateMap();break;
  default:break;
  }
 }
 return true;
}
bool Service::closeFromLocal(LocalSource const& s,std::wstring_view raw,Monitor current){
 if(!gate_.matches(s)||!currentBinding()||gate_.queued()!=0)return false;
 // A dedicated local-close adapter must not steal another queued operation.
 try{auto p=winrt::Windows::Data::Json::JsonObject::Parse(winrt::hstring(raw));
 if(dotty_bridge::field(p,L"op",20)!=L"panel"||dotty_bridge::field(p.GetNamedObject(L"args"),L"name",16)!=L"none")return false;
 }catch(...){return false;}
 if(!gate_.receive(s,raw))return false;
 const auto request=gate_.pop(s);if(!request||request->op!=dotty_local::LocalOp::panel||
   dotty_bridge::field(request->args,L"name",16)!=L"none"||!model.layout(L"none",current))return false;
 panel_.set_panel(L"none");focus=FocusIntent::none;++panelEpoch;invalidateMap();return true;
}
}
