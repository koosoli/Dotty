#include "shell.cpp"
#include "local-ui-script.h"
#include <deque>
namespace dotty_local {
using namespace dotty_controller;
using namespace dotty_shell;
constexpr wchar_t LocalOrigin[]=L"https://dotty-ui.invalid/avatar.html";
constexpr uint32_t WireVersion=1;
enum class LocalOp {state,panel,send,choice,save,official};
enum class Permit {none,send,choice,history,save};
struct LocalRequest{uint32_t id;LocalOp op;JsonObject args;};
struct LocalSource{uint64_t controller;wstring actual_url,event_url;bool top_frame;};
bool exact_local(LocalSource const& s,uint64_t owner_controller){return owner_controller&&s.controller==owner_controller&&s.top_frame&&s.actual_url==LocalOrigin&&s.event_url==LocalOrigin;}
std::optional<wstring> bootstrap(wstring_view owner,uint32_t generation){
 if(!nonce_ok(owner)||!generation)return {};
 return render_slots(local_ui_bootstrap,{{L"'DOTTY_LOCAL_OWNER_PLACEHOLDER'",quote(owner)},{L"1234567890",std::to_wstring(generation)}});
}
class LocalBoundary{
 uint64_t controller_=0;wstring owner_;uint32_t generation_=0,last_=0;
 std::deque<LocalRequest> queue_;Permit permit_=Permit::none;uint64_t expires_=0;
 public:
 bool bind(uint64_t controller,wstring owner,uint32_t generation){
  if(controller==0||controller_!=0||!nonce_ok(owner)||!generation)return false;
  controller_=controller;owner_=std::move(owner);generation_=generation;last_=0;queue_.clear();permit_=Permit::none;return true;
 }
 void invalidate(){controller_=0;owner_.clear();generation_=0;last_=0;queue_.clear();permit_=Permit::none;expires_=0;}
 bool matches(LocalSource const& s)const{return exact_local(s,controller_);}
 // Permit comes from trusted owning app UI event, NEVER from WebMessage.
 // Synthetic fixture harness explicitly arms one at a time; production must
 // replace this with verified local user-input routing before live operations.
 bool arm(LocalSource const& s,Permit p,uint64_t now,bool owner_gesture){
  if(!matches(s)||p==Permit::none||!owner_gesture||permit_!=Permit::none)return false;
  permit_=p;expires_=now<=std::numeric_limits<uint64_t>::max()-2000?now+2000:std::numeric_limits<uint64_t>::max();return true;
 }
 bool take(LocalSource const& s,Permit p,uint64_t now){
  if(!matches(s)||p==Permit::none||permit_!=p)return false;
  bool valid=now<expires_;permit_=Permit::none;expires_=0;return valid;
 }
 bool receive(LocalSource const& source,wstring_view raw){
  if(!matches(source)||raw.empty()||raw.size()>32768||queue_.size()>=16)return false;
  try{
   auto o=JsonObject::Parse(hstring(raw));if(o.Size()!=6||bounded_integer(o,L"v",1)!=1||
     field(o,L"owner",96)!=owner_||bounded_integer(o,L"generation",0xffffffff)!=generation_)return false;
   auto id=bounded_integer(o,L"id",0xffffffff);if(id==0||id<=last_)return false;
   auto op=field(o,L"op",16);LocalOp type;
   if(op==L"state")type=LocalOp::state;else if(op==L"panel")type=LocalOp::panel;
   else if(op==L"send")type=LocalOp::send;else if(op==L"choice")type=LocalOp::choice;
   else if(op==L"save")type=LocalOp::save;else if(op==L"official")type=LocalOp::official;else return false;
   auto args=o.GetNamedObject(L"args");
   switch(type){
    case LocalOp::state:case LocalOp::official:if(args.Size()!=0)return false;break;
    case LocalOp::panel:{
     if(args.Size()!=1)return false;auto name=field(args,L"name",16);
     if(name!=L"none"&&name!=L"chat"&&name!=L"reply"&&name!=L"peek"&&name!=L"history"&&name!=L"settings")return false;break;
    }
    case LocalOp::send:if(args.Size()!=2||field(args,L"mode",8)!=L"chat"||field(args,L"text",8000).find_first_not_of(L" \r\n\t")==wstring::npos)return false;break;
    case LocalOp::choice:if(args.Size()!=2||!no_controls(field(args,L"id",512))||!no_controls(field(args,L"label",160)))return false;break;
    case LocalOp::save:if(args.Size()!=1||args.GetNamedObject(L"prefs").Size()>64)return false;break;
   }
   last_=id;queue_.push_back({id,type,args});return true;
  }catch(...){return false;}
 }
 std::optional<LocalRequest> pop(LocalSource const& s){
  if(!matches(s)||queue_.empty())return {};
  auto r=queue_.front();queue_.pop_front();return r;
 }
 size_t queued()const{return queue_.size();}
 wstring response(LocalRequest const& r,IJsonValue const& result)const{
  JsonObject o;o.Insert(L"v",JsonValue::CreateNumberValue(WireVersion));o.Insert(L"owner",JsonValue::CreateStringValue(owner_));
  o.Insert(L"generation",JsonValue::CreateNumberValue(generation_));o.Insert(L"id",JsonValue::CreateNumberValue(r.id));
  o.Insert(L"kind",JsonValue::CreateStringValue(L"reply"));o.Insert(L"result",result);return wstring(o.Stringify());
 }
 wstring state_message(JsonObject const& state)const{
  JsonObject o;o.Insert(L"v",JsonValue::CreateNumberValue(WireVersion));o.Insert(L"owner",JsonValue::CreateStringValue(owner_));
  o.Insert(L"generation",JsonValue::CreateNumberValue(generation_));o.Insert(L"kind",JsonValue::CreateStringValue(L"state"));
  o.Insert(L"data",state);return wstring(o.Stringify());
 }
};
IJsonValue result(bool ok,wstring_view message,bool submitted=false){
 JsonObject o;o.Insert(L"ok",JsonValue::CreateBooleanValue(ok));o.Insert(L"submitted",JsonValue::CreateBooleanValue(submitted));
 o.Insert(L"message",JsonValue::CreateStringValue(hstring(message)));return o;
}
class PanelState{
 JsonObject state_;wstring last_id_,last_text_;
 uint32_t sequence_=1;
 public:
 explicit PanelState(wstring_view seed):state_(JsonObject::Parse(hstring(seed))){}
 JsonObject snapshot()const{return state_;}
 wstring panel()const{return field(state_,L"panel",16);}
 void set_panel(wstring_view p){state_.Insert(L"panel",JsonValue::CreateStringValue(hstring(p)));}
 void synchronize(Coordinator const& c){
  auto const& s=c.last_status();bool connected=s&&s->connected;
  state_.Insert(L"connected",JsonValue::CreateBooleanValue(connected));state_.Insert(L"ready",JsonValue::CreateBooleanValue(connected&&s->ready));
  state_.Insert(L"draftPresent",JsonValue::CreateBooleanValue(connected&&(s->draft||s->attachments)));
  state_.Insert(L"busy",JsonValue::CreateBooleanValue(connected&&s->busy));state_.Insert(L"calling",JsonValue::CreateBooleanValue(connected&&s->call==Call::active));
  state_.Insert(L"exactRoute",JsonValue::CreateBooleanValue(connected));
  // Local fixture deliberately remains visibly isolated; no user account route
  // is passed into UI state. Only bounded typed message/card facts.
  wstring id=connected?s->assistant_id:L"",text=connected?s->assistant_text:L"";
  if(last_id_!=id||last_text_!=text){last_id_=id;last_text_=text;if(sequence_!=0xffffffff)sequence_++;}
  state_.Insert(L"replySequence",JsonValue::CreateNumberValue(sequence_));state_.Insert(L"reply",JsonValue::CreateStringValue(text));
  if(connected&&s->card)state_.Insert(L"languageCard",JsonObject::Parse(hstring(s->card->json())));else state_.Insert(L"languageCard",JsonValue::CreateNullValue());
 }
 void set_history(History const& history){
  JsonArray rows;for(auto const& item:history.messages){JsonObject x;x.Insert(L"role",JsonValue::CreateStringValue(item.role==Role::user?L"user":L"assistant"));
   x.Insert(L"text",JsonValue::CreateStringValue(to_hstring(item.text)));rows.Append(x);}
  state_.Insert(L"history",rows);state_.Insert(L"historyStatus",JsonValue::CreateStringValue(L""));
 }
 bool save_cosmetic(JsonObject const& input){
  // Exact original form sends all fields. Validate entire object and refuse
  // changes to any non-cosmetic value, including startup, voice permissions,
  // file/route settings and shortcuts. No persistence happens in fixture.
  auto old=state_.GetNamedObject(L"preferences");auto next=JsonObject::Parse(old.Stringify());
  try{
   for(auto item:input){
    wstring key(item.Key());auto value=item.Value();
    if(key==L"theme"||key==L"language"||key==L"uiStyle"||key==L"avatarStyle"){
     if(value.ValueType()!=JsonValueType::String)return false;wstring x(value.GetString());
     bool valid=false;
     if(key==L"theme")for(auto k:{L"lilac",L"ocean",L"mint",L"rose",L"amber",L"slate"})valid|=x==k;
     if(key==L"language")for(auto k:{L"en",L"de"})valid|=x==k;
     if(key==L"uiStyle")for(auto k:{L"pixel",L"soft",L"ink",L"mono",L"terminal"})valid|=x==k;
     if(key==L"avatarStyle")for(auto k:{L"bunny",L"blob",L"robot",L"cat",L"ghost",L"clippy",L"hal"})valid|=x==k;
     if(!valid)return false;next.Insert(key,value);
    }else if(key==L"size"){auto n=bounded_integer(input,L"size",150);if(n<50)return false;next.Insert(key,value);}
    else if(key==L"startup"){if(value.Stringify()!=state_.GetNamedValue(L"startup").Stringify())return false;}
    else if(!old.HasKey(key)||value.Stringify()!=old.GetNamedValue(key).Stringify())return false;
   }
   state_.Insert(L"preferences",next);return true;
  }catch(...){return false;}
 }
};
}
