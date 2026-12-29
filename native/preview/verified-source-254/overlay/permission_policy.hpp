#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cwctype>
#include <functional>
#include <string>
#include <string_view>
#include <algorithm>
#include <optional>

extern "C" {
uint32_t mic_init(uint64_t*,size_t,uint64_t,uint64_t,uint32_t,uint32_t);
uint32_t mic_stop(uint64_t*,size_t);
uint32_t mic_remember(uint64_t*,size_t,uint32_t);
uint32_t mic_begin(uint64_t*,size_t,uint64_t,uint64_t,uint64_t,uint64_t,uint32_t,uint32_t);
uint32_t mic_request(uint64_t*,size_t,uint64_t,uint64_t,uint64_t,uint32_t,uint32_t,uint64_t);
uint32_t mic_resolve(uint64_t*,size_t,uint64_t,uint64_t,uint64_t,uint32_t,uint32_t,uint32_t,uint64_t,uint64_t);
uint32_t mic_closed(uint64_t*,size_t,uint64_t,uint64_t,uint64_t,uint32_t,uint32_t,uint64_t);
uint32_t mic_poll(uint64_t*,size_t,uint64_t,uint64_t,uint64_t,uint32_t,uint32_t,uint64_t);
}
namespace dotty_official_permission {
using std::wstring;using std::wstring_view;
enum class Decision {deny,ask,allow};
enum class Kind {microphone,camera,screen,notifications,other};
struct ConsentRecord {
 uint32_t schema=1,purpose=1; // personal Dot call only, never local dictation
 wstring principal,profile; // opaque stable trusted host principal + dedicated profile identity
 bool remember=false,approved=false;
};
using Persist=std::function<bool(ConsentRecord const&)>;
struct Binding {
 uint64_t controller=0,generation=0,scope=0;
 wstring principal,profile,selected_id,route;
};
struct Context {
 uint64_t controller=0,generation=0,scope=0,now=0;
 wstring principal,profile,selected_id,source;
 uint32_t os=5; // gate 0 unknown,1 not determined,2 granted,3 denied,4 restricted
 bool route_verified=false,profile_verified=false,no_saved_permissions=false,frame_coverage=false;
 bool enabled=false; // production standalone preview defaults false
};
struct Event {
 uint64_t controller=0,generation=0,request=0;
 Kind kind=Kind::other;
 wstring uri;
 bool top_frame=false,default_deny_set=false,saves_in_profile_disabled=false;
 // WebView IsUserInitiated deliberately not an authorization source.
};
inline bool id_ok(wstring_view s){
 if(s.size()<8||s.size()>512||s.find_first_not_of(L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._~-")!=wstring_view::npos)return false;
 wstring lower(s);std::transform(lower.begin(),lower.end(),lower.begin(),[](auto c){return towlower(c);});
 for(auto reserved:{L"overview",L"settings",L"discover",L"new",L"create",L"manage",L"welcome",L"onboarding",L"customize",L"activity",L"notifications"})if(lower==reserved)return false;
 return true;
}
inline bool exact_route(wstring_view url,wstring_view id){
 if(!id_ok(id))return false;
 wstring base=L"https://chatgpt.com/dots";
 return url==base+L"/"+wstring(id)||url==base+L"/"+wstring(id)+L"/"||
        url==base+L"?id="+wstring(id)||url==base+L"/?id="+wstring(id);
}
inline bool exact_origin(wstring_view uri,wstring_view bound){
 return uri==L"https://chatgpt.com"||uri==L"https://chatgpt.com/"||
        uri==L"https://chatgpt.com:443"||uri==L"https://chatgpt.com:443/"||uri==bound;
}
inline bool safe_key(wstring_view v){
 return !v.empty()&&v.size()<=256&&v.find_first_not_of(L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._~-")==wstring_view::npos;
}
inline bool valid_binding(Binding const& b){
 return b.controller&&b.generation&&b.scope&&b.scope<=9007199254740991ULL&&safe_key(b.principal)&&safe_key(b.profile)&&exact_route(b.route,b.selected_id);
}
class Policy {
 Binding binding_;std::array<uint64_t,12> s_{};
 bool initialized_=false,storage_fault_=false,invalidated_=false;
 uint64_t last_request_=0;
 std::optional<Event> pending_;
 Persist persist_;std::function<bool()> available_,remember_allowed_;
 bool adapter_available()const{try{return !available_||available_();}catch(...){return false;}}
 bool may_remember()const{try{return !remember_allowed_||remember_allowed_();}catch(...){return false;}}
 bool valid(Context const& c)const{
  return initialized_&&!storage_fault_&&!invalidated_&&adapter_available()&&c.enabled&&c.controller==binding_.controller&&c.generation==binding_.generation&&c.scope==binding_.scope&&
   c.principal==binding_.principal&&c.profile==binding_.profile&&c.selected_id==binding_.selected_id&&c.source==binding_.route&&exact_route(c.source,c.selected_id)&&
   c.route_verified&&c.profile_verified&&c.no_saved_permissions&&c.frame_coverage&&c.os<=2&&c.now<=9007199254740991ULL;
 }
 bool event_valid(Context const& c,Event const& e)const{
  return valid(c)&&e.controller==binding_.controller&&e.generation==binding_.generation&&e.request&&e.request<=9007199254740991ULL&&
   e.kind==Kind::microphone&&e.top_frame&&e.default_deny_set&&e.saves_in_profile_disabled&&exact_origin(e.uri,binding_.route);
 }
 ConsentRecord record(bool remembered)const{return ConsentRecord{1,1,binding_.principal,binding_.profile,remembered,remembered};}
public:
 explicit Policy(Binding binding,std::optional<ConsentRecord> stored={},Persist persist={},std::function<bool()> available={},std::function<bool()> remember_allowed={}):binding_(std::move(binding)),persist_(std::move(persist)),available_(std::move(available)),remember_allowed_(std::move(remember_allowed)){
  if(!valid_binding(binding_))return;
  bool r=false,a=false;
  if(stored&&stored->schema==1&&stored->purpose==1&&stored->principal==binding_.principal&&stored->profile==binding_.profile){r=stored->remember;a=r&&stored->approved;}
  initialized_=mic_init(s_.data(),s_.size(),1,binding_.scope,r,a)==1;
 }
 Policy(Policy const&)=delete;Policy& operator=(Policy const&)=delete;
 uint64_t owner()const{return s_[7];}
 bool matches_binding(Binding const& b)const{return initialized_&&valid_binding(b)&&binding_.controller==b.controller&&binding_.generation==b.generation&&binding_.scope==b.scope&&binding_.principal==b.principal&&binding_.profile==b.profile&&binding_.selected_id==b.selected_id&&binding_.route==b.route;}
 bool poll(Context const& c){if(!owner())return valid(c);if(!valid(c)){stop();return false;}if(mic_poll(s_.data(),s_.size(),binding_.scope,owner(),0,15,c.os,c.now)!=10){pending_.reset();return false;}return true;}
 bool set_remember(bool enabled){if(!initialized_)return false;if(!enabled)return revoke();if(!may_remember())return false;return mic_remember(s_.data(),s_.size(),1)==10;}
 bool remembered()const{return s_[3]==1&&s_[4]==1;}
 bool storage_fault()const{return storage_fault_;}
 bool has_pending()const{return bool(pending_);}
 // Host invokes only from actual local named Connect/Call UI gesture;
 // never derive trusted gesture counter from page content.
 bool arm(Context const& c,uint64_t gesture,bool trusted_ui_gesture){
  if(!valid(c)||!trusted_ui_gesture||gesture>9007199254740991ULL)return false;
  return mic_begin(s_.data(),s_.size(),binding_.scope,gesture,0,c.now,15,c.os)==10;
 }
 Decision request(Context const& c,Event const& e){
  if(!event_valid(c,e)||e.request<=last_request_||pending_)return Decision::deny;
  last_request_=e.request;
  uint32_t result=mic_request(s_.data(),s_.size(),binding_.scope,owner(),e.request,15,c.os,c.now);
  if(result==1){pending_=e;return Decision::ask;}
  return result==2?Decision::allow:Decision::deny;
 }
 Decision resolve(Context const& c,uint64_t request,bool accepted,bool remember,bool trusted_prompt_result){
  if(!pending_||pending_->request!=request)return Decision::deny;
  Event e=std::move(*pending_);pending_.reset();remember=remember&&may_remember();
  if(!trusted_prompt_result||!event_valid(c,e)){
   mic_stop(s_.data(),s_.size());return Decision::deny;
  }
  uint32_t result=mic_resolve(s_.data(),s_.size(),binding_.scope,owner(),request,(accepted?1u:0u)|(remember?2u:0u),15,c.os,c.now,0);
  if(result!=2)return Decision::deny;
  if(remember){
    bool saved=false;try{saved=persist_&&persist_(record(true));}catch(...){}
    if(!saved){storage_fault_=true;mic_remember(s_.data(),s_.size(),0);return Decision::deny;}
  }
  return Decision::allow;
 }
 void stop(){pending_.reset();if(initialized_)mic_stop(s_.data(),s_.size());}
 void invalidate(){invalidated_=true;stop();}
 bool revoke(){
  pending_.reset();if(initialized_)mic_remember(s_.data(),s_.size(),0);
  bool saved=false;try{saved=persist_&&persist_(record(false));}catch(...){}
  if(!saved)storage_fault_=true;
  return saved;
 }
 // Only after browser track/call or exact controller is truly closed/released.
 // This is a trusted host event, never a renderer message.
 bool confirm_closed(uint64_t exact_ticket,bool host_verified_closed,uint64_t now){
  if(!host_verified_closed||!exact_ticket||exact_ticket!=owner())return false;
  return mic_closed(s_.data(),s_.size(),binding_.scope,exact_ticket,0,15,2,now)==10;
 }
};
}
