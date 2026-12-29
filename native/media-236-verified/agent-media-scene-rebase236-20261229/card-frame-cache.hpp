#pragma once
// Include after local controller/adapter aliases and typed-export-host.hpp.
#include "typed-export-host.hpp"
#include "card-frame-script.h"
#include <cmath>
namespace dotty_owned_media {
namespace exp=dotty_export_host;
// Exact host source facts, never WebMessage args. `raw` from current connected
// Coordinator latest assistant text, no demo/hint or hidden reply, valid route.
struct CardKey{exp::View view;uint64_t id;std::wstring assistant_id,raw;bool show_text,exact_selected_route;bool operator==(CardKey const&)const=default;};
inline bool card_key_ok(CardKey const& key){return exp::eligible(key.view)&&key.id&&key.show_text&&key.exact_selected_route&&!key.assistant_id.empty()&&key.assistant_id.size()<=512&&!key.raw.empty()&&key.raw.size()<=12000;}
inline std::optional<exp::Bytes> decode_frame(std::wstring_view value,size_t cap){
 if(value.empty())return exp::Bytes{};if(value.size()%4||value.size()>4*((cap+2)/3))return {};auto digit=[](wchar_t c)->int{if(c>=L'A'&&c<=L'Z')return c-L'A';if(c>=L'a'&&c<=L'z')return c-L'a'+26;if(c>=L'0'&&c<=L'9')return c-L'0'+52;if(c==L'+')return 62;if(c==L'/')return 63;return -1;};
 try{exp::Bytes bytes;bytes.reserve(std::min(cap,value.size()/4*3));for(size_t i=0;i<value.size();i+=4){auto a=digit(value[i]),b=digit(value[i+1]),c=digit(value[i+2]),d=digit(value[i+3]);if(a<0||b<0)return {};bool last=i+4==value.size();if(c<0){if(!last||value[i+2]!=L'='||value[i+3]!=L'='||(b&15))return {};bytes.push_back(uint8_t(a<<2|b>>4));}else if(d<0){if(!last||value[i+3]!=L'='||(c&3))return {};bytes.push_back(uint8_t(a<<2|b>>4));bytes.push_back(uint8_t(b<<4|c>>2));}else{bytes.push_back(uint8_t(a<<2|b>>4));bytes.push_back(uint8_t(b<<4|c>>2));bytes.push_back(uint8_t(c<<6|d));}if(bytes.size()>cap)return {};}return bytes;}catch(...){return {};}
}
inline std::optional<std::wstring> fixed_card_script(CardKey const& key){if(!card_key_ok(key))return {};try{std::wstring script(dotty_card_frame_script);constexpr std::wstring_view marker=L"DOTTY_CARD_RAW_PLACEHOLDER";auto at=script.find(marker);if(at==std::wstring::npos||script.find(marker,at+marker.size())!=std::wstring::npos)return {};script.replace(at,marker.size(),dotty_bridge::quote(key.raw));return script;}catch(...){return {};}}
struct CardScript{uint64_t ticket;CardKey key;std::wstring script;};
class CardFrameCache{
 DWORD thread_=GetCurrentThreadId();std::function<std::optional<CardKey>()> current_;std::optional<CardScript> pending_;std::optional<CardKey> cached_key_;std::optional<exp::Card> card_;uint64_t ticket_=0;
 bool owner()const{return GetCurrentThreadId()==thread_;}
 bool exact(CardKey const& k)const{if(!owner()||!current_||!card_key_ok(k))return false;try{return current_()==std::optional<CardKey>(k);}catch(...){return false;}}
 public:
 explicit CardFrameCache(std::function<std::optional<CardKey>()> current):current_(std::move(current)){}
 void invalidate(){if(owner()){pending_.reset();cached_key_.reset();card_.reset();}}
 // Return only a fixed parser script with one JSON-quoted data placeholder.
 // Caller must execute on exact trusted local top frame and validate the same
 // local controller/actual URL in completion (not remote page or user script).
 std::optional<CardScript> begin(){if(!owner()||!current_||pending_||ticket_==UINT64_MAX)return {};try{auto key=current_();if(!key||!exact(*key)){invalidate();return {};}if(cached_key_&&*key==*cached_key_&&card_)return {};invalidate();auto script=fixed_card_script(*key);if(!script)return {};CardScript request{++ticket_,*key,std::move(*script)};pending_=request;return request;}catch(...){invalidate();return {};}}
 bool complete(uint64_t ticket,CardKey const& key,std::wstring_view result,bool exact_local_completion){
  if(!owner()||!pending_||ticket!=pending_->ticket||key!=pending_->key)return false;pending_.reset();if(!exact_local_completion||!exact(key)||result.empty()||result.size()>140000){invalidate();return false;}
  try{auto o=winrt::Windows::Data::Json::JsonObject::Parse(winrt::hstring(result));if(o.Size()!=6||o.GetNamedNumber(L"v")!=1)return false;double k=o.GetNamedNumber(L"kind");if(!std::isfinite(k)||k<0||k>3||std::floor(k)!=k)return false;auto doc=decode_frame(o.GetNamedString(L"document"),32768),csv=decode_frame(o.GetNamedString(L"csv"),32768),rows=decode_frame(o.GetNamedString(L"rows"),32768),slides=decode_frame(o.GetNamedString(L"slides"),8192);if(!doc||!csv||!rows||!slides)return false;
   auto kind=exp::CardKind(uint32_t(k));switch(kind){case exp::CardKind::plain:if(!doc->empty()||!csv->empty()||!rows->empty()||!slides->empty())return false;break;case exp::CardKind::visual:if(doc->empty()||doc->size()%2||!csv->empty()||!rows->empty()||!slides->empty())return false;break;case exp::CardKind::table:if(doc->empty()||doc->size()%2||csv->empty()||!slides->empty())return false;break;case exp::CardKind::slides:if(!doc->empty()||!csv->empty()||!rows->empty()||slides->empty())return false;break;}
   exp::Bytes raw;raw.reserve(key.raw.size()*2);for(auto c:key.raw){raw.push_back(uint8_t(c));raw.push_back(uint8_t(c>>8));}exp::Card candidate{key.view,key.id,kind,std::move(raw),std::move(*doc),std::move(*csv),std::move(*rows),std::move(*slides)};
   if(!exp::card_digest(candidate)||!exact(key))return false;cached_key_=key;card_=std::move(candidate);return true;
  }catch(...){invalidate();return false;}
 }
 std::optional<exp::Card> get(uint64_t id){if(!owner()||!cached_key_||!card_)return {};if(!exact(*cached_key_)){invalidate();return {};}if(id!=card_->id)return {};return card_;}
};
}
