#include "shell.cpp"
#include "local-ui-script.h"
#include <deque>
namespace dotty_local {
using namespace dotty_controller;
using namespace dotty_shell;
constexpr wchar_t LocalOrigin[]=L"https://dotty-ui.invalid/avatar.html";
constexpr uint32_t WireVersion=1;
enum class LocalOp {state,panel,send,choice,save,official,brain_state,brain_save,brain_share,project_folder,local_check,cancel_local,coding_send,vision,voices,voice,voice_settings,dictate,sample_voice,auto_read,read_aloud,reply_image,close_native,unsupported_attachment,connect_official,drag,resize_avatar,resize_panel,draft_status};
enum class Permit {none,send,choice,history,save,project,vision,reply_capture,dictate,call};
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
 void discard(){queue_.clear();permit_=Permit::none;expires_=0;}
 void invalidate(){controller_=0;owner_.clear();generation_=0;last_=0;queue_.clear();permit_=Permit::none;expires_=0;}
 bool matches(LocalSource const& s)const{return exact_local(s,controller_);}
 uint32_t generation()const{return generation_;}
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
   auto op=field(o,L"op",20);LocalOp type;
   if(op==L"state")type=LocalOp::state;else if(op==L"panel")type=LocalOp::panel;
   else if(op==L"send")type=LocalOp::send;else if(op==L"choice")type=LocalOp::choice;
   else if(op==L"save")type=LocalOp::save;else if(op==L"official")type=LocalOp::official;
   else if(op==L"brain-state")type=LocalOp::brain_state;else if(op==L"brain-save")type=LocalOp::brain_save;else if(op==L"brain-share")type=LocalOp::brain_share;
   else if(op==L"project-folder")type=LocalOp::project_folder;else if(op==L"local-check")type=LocalOp::local_check;else if(op==L"cancel-local")type=LocalOp::cancel_local;
   else if(op==L"coding-send")type=LocalOp::coding_send;else if(op==L"vision")type=LocalOp::vision;else if(op==L"voices")type=LocalOp::voices;
   else if(op==L"voice")type=LocalOp::voice;else if(op==L"voice-settings")type=LocalOp::voice_settings;else if(op==L"dictate")type=LocalOp::dictate;
   else if(op==L"sample-voice")type=LocalOp::sample_voice;else if(op==L"auto-read")type=LocalOp::auto_read;else if(op==L"read-aloud")type=LocalOp::read_aloud;else if(op==L"reply_image")type=LocalOp::reply_image;else if(op==L"close-native")type=LocalOp::close_native;else if(op==L"unsupported-file")type=LocalOp::unsupported_attachment;else if(op==L"connect-official")type=LocalOp::connect_official;else if(op==L"drag")type=LocalOp::drag;else if(op==L"resize-avatar")type=LocalOp::resize_avatar;else if(op==L"resize-panel")type=LocalOp::resize_panel;else if(op==L"draft-status")type=LocalOp::draft_status;else return false;
   auto args=o.GetNamedObject(L"args");
   switch(type){
    case LocalOp::state:case LocalOp::official:case LocalOp::close_native:case LocalOp::unsupported_attachment:case LocalOp::connect_official:case LocalOp::brain_state:case LocalOp::project_folder:case LocalOp::cancel_local:
    case LocalOp::vision:case LocalOp::voices:case LocalOp::voice:case LocalOp::voice_settings:case LocalOp::dictate:case LocalOp::auto_read:case LocalOp::read_aloud:
     if(args.Size()!=0)return false;break;
    case LocalOp::drag:case LocalOp::resize_avatar:case LocalOp::resize_panel:{
     if(args.Size()!=2)return false;for(auto name:{L"x",L"y"}){const auto n=args.GetNamedNumber(name);if(!std::isfinite(n)||n<-1000||n>1000||std::floor(n)!=n)return false;}break;
    }
    case LocalOp::draft_status:if(args.Size()!=1||args.GetNamedValue(L"present").ValueType()!=JsonValueType::Boolean)return false;break;
    case LocalOp::reply_image:if(args.Size()!=1||args.GetNamedValue(L"capture").ValueType()!=JsonValueType::Boolean)return false;break;
    case LocalOp::brain_save:case LocalOp::brain_share:if(args.Size()!=1)return false;field(args,L"text",8000,false);break;
    case LocalOp::local_check:{if(args.Size()!=1)return false;auto action=field(args,L"action",16);if(action!=L"check"&&action!=L"patch"&&action!=L"undo")return false;break;}
    case LocalOp::coding_send:{if(args.Size()!=2)return false;auto mode=field(args,L"mode",16);if(mode!=L"coding"&&mode!=L"coding-work")return false;field(args,L"text",8000);break;}
    case LocalOp::sample_voice:{if(args.Size()!=3)return false;auto engine=field(args,L"engine",16),language=field(args,L"language",2);field(args,L"voice",160,false);
     if((engine!=L"auto"&&engine!=L"nano"&&engine!=L"windows"&&engine!=L"official")||(language!=L"en"&&language!=L"de"))return false;break;}
    case LocalOp::panel:{
     if(args.Size()!=1)return false;auto name=field(args,L"name",16);
     if(name!=L"none"&&name!=L"chat"&&name!=L"reply"&&name!=L"peek"&&name!=L"history"&&name!=L"settings"&&name!=L"brain"&&name!=L"coding")return false;break;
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
 JsonObject state_;wstring last_id_,last_text_,last_image_;
 uint32_t sequence_=1,remote_generation_=0;bool synthetic_project_=false;
 bool image_visible()const{
  return !last_image_.empty()&&(panel()==L"reply"||panel()==L"peek")&&
   state_.GetNamedObject(L"preferences").GetNamedBoolean(L"showText",false)&&sequence_!=0xffffffff;
 }
 void refresh_image(){state_.Insert(L"replyImageAvailable",JsonValue::CreateBooleanValue(image_visible()));}

 public:
 explicit PanelState(wstring_view seed):state_(JsonObject::Parse(hstring(seed))){}
 JsonObject snapshot()const{return state_;}
 wstring panel()const{return field(state_,L"panel",16);}
 wstring locale()const{return field(state_.GetNamedObject(L"preferences"),L"language",2);}
 wstring localized(wstring_view en,wstring_view de)const{return locale()==L"de"?wstring(de):wstring(en);}
 JsonObject brain(JsonObject const& presets)const{
  JsonObject o;auto table=presets.GetNamedObject(locale());
  if(table.Size()>16)throw std::runtime_error("preset bounds");
  for(auto item:table){auto p=item.Value().GetObject();if(p.Size()!=2)throw 1;field(p,L"name",160);field(p,L"text",8000);}
  o.Insert(L"presets",table);o.Insert(L"text",JsonValue::CreateStringValue(L""));
  o.Insert(L"theme",state_.GetNamedObject(L"preferences").GetNamedValue(L"theme"));return o;
 }
 wstring fixture_project(){
  synthetic_project_=true;auto label=localized(L"Fixture project (read-only; no filesystem)",L"Testprojekt (nur Lesen; kein Dateizugriff)");
  state_.Insert(L"folder",JsonValue::CreateStringValue(label));return label;
 }
 bool fixture_project_selected()const{return synthetic_project_;}
 void set_panel(wstring_view p){state_.Insert(L"panel",JsonValue::CreateStringValue(hstring(p)));refresh_image();}
 uint32_t reply_sequence()const{return sequence_;}
 uint32_t remote_generation()const{return remote_generation_;}
 wstring current_image()const{return image_visible()?last_image_:L"";}

 void synchronize(Coordinator const& c){
  auto const& s=c.last_status();bool connected=s&&s->connected;
  state_.Insert(L"connected",JsonValue::CreateBooleanValue(connected));state_.Insert(L"ready",JsonValue::CreateBooleanValue(connected&&s->ready));
  state_.Insert(L"draftPresent",JsonValue::CreateBooleanValue(connected&&(s->draft||s->attachments)));
  state_.Insert(L"busy",JsonValue::CreateBooleanValue(connected&&s->busy));state_.Insert(L"calling",JsonValue::CreateBooleanValue(connected&&s->call==Call::active));
  state_.Insert(L"exactRoute",JsonValue::CreateBooleanValue(connected));
  // Local fixture deliberately remains visibly isolated; no user account route
  // is passed into UI state. Only bounded typed message/card facts.
  wstring id=connected?s->assistant_id:L"",text=connected?s->assistant_text:L"";
  const auto gen=c.snapshot().generation;
  const wstring image=connected&&s->latest&&s->image_id==id?s->image_id:L"";
  if(last_id_!=id||last_text_!=text||last_image_!=image||remote_generation_!=gen){
   last_id_=id;last_text_=text;last_image_=image;remote_generation_=gen;
   if(sequence_!=0xffffffff)sequence_++;
  }
  refresh_image();

  state_.Insert(L"replySequence",JsonValue::CreateNumberValue(sequence_));state_.Insert(L"reply",JsonValue::CreateStringValue(text));
  if(connected&&s->card)state_.Insert(L"languageCard",JsonObject::Parse(hstring(s->card->json())));else state_.Insert(L"languageCard",JsonValue::CreateNullValue());
 }
 void set_history(History const& history){
  JsonArray rows;for(auto const& item:history.messages){JsonObject x;x.Insert(L"role",JsonValue::CreateStringValue(item.role==Role::user?L"user":L"assistant"));
   x.Insert(L"text",JsonValue::CreateStringValue(to_hstring(item.text)));rows.Append(x);}
  state_.Insert(L"history",rows);state_.Insert(L"historyStatus",JsonValue::CreateStringValue(L""));
 }
 // Native preview calls this only with source-validated, normalized cosmetic
 // fields from the dedicated settings adapter, never directly from IPC.
 void set_preview_cosmetics(JsonObject const& values){auto next=JsonObject::Parse(state_.GetNamedObject(L"preferences").Stringify());for(auto kv:values)next.Insert(kv.Key(),kv.Value());
  for(auto k:{L"micApproved",L"rememberMic",L"autoReadAloud",L"sound",L"clippySound",L"attachScreenshot"})next.Insert(k,JsonValue::CreateBooleanValue(false));
  state_.Insert(L"preferences",next);refresh_image();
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
   state_.Insert(L"preferences",next);if(synthetic_project_)fixture_project();refresh_image();return true;
  }catch(...){return false;}
 }
};
}
